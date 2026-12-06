#include "online_tile_cache_store.h"

#include "lake_storage.h"
#include "network_clock.h"
#include "offline_map.h"
#include "map_copy.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <SD.h>
#include <esp_heap_caps.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

namespace {

constexpr uint32_t RECORD_MAGIC = 0x314D534FUL; // "OSM1" in little endian.
constexpr uint8_t RECORD_VERSION = 1U;
constexpr uint8_t FLAG_NO_CACHE = 0x01U;
constexpr uint8_t FLAG_MUST_REVALIDATE = 0x02U;
constexpr size_t SD_CHUNK_BYTES = 4096U;

// Fixed-format sidecar record: it survives restarts and binds cache metadata
// to both the requested XYZ key and the exact PNG bytes by CRC.
struct CacheRecord {
    uint32_t magic;
    uint8_t version;
    uint8_t zoom;
    uint8_t flags;
    uint8_t reserved;
    uint32_t x;
    uint32_t y;
    uint32_t pngSize;
    uint32_t pngCrc;
    int64_t storedAtUtc;
    uint32_t freshnessSeconds;
    char etag[128];
    char lastModified[64];
    uint32_t recordCrc;
};

OnlineTileCacheState cacheState = ONLINE_TILE_CACHE_UNAVAILABLE;
OnlineTileCacheRead pendingRead = {};
CacheRecord writeRecord = {};
const uint8_t *writePng = nullptr; // Borrowed from the held HTTP result.
uint32_t writeOffset = 0U;
uint32_t writeCrcState = 0xFFFFFFFFUL;
uint32_t readCrcState = 0xFFFFFFFFUL;
bool writeStored = false;
uint32_t expectedReadCrc = 0U;
uint8_t transactionLake = 0U;
char activePngPath[128] = {};
char activePngTempPath[132] = {};
char activeMetaPath[136] = {};
char activeMetaTempPath[140] = {};

// Extend the cache's reflected CRC-32 state across one bounded byte range.
uint32_t crc32Update(uint32_t crc, const uint8_t *data, size_t length)
{
    // Extend the reflected CRC-32 state over a bounded byte range; streaming
    // reads/writes use this to validate large PNG bodies without a second copy.
    for (size_t i = 0U; i < length; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0U; bit < 8U; ++bit)
            crc = (crc >> 1U) ^ ((crc & 1U) ? 0xEDB88320UL : 0U);
    }
    return crc;
}

// Compute a complete IEEE CRC-32 for one tile body or compact cache record.
uint32_t crc32(const uint8_t *data, size_t length)
{
    // Compute a complete IEEE CRC-32 for small fixed-format sidecar records.
    return crc32Update(0xFFFFFFFFUL, data, length) ^ 0xFFFFFFFFUL;
}

// Checksum every cache metadata field preceding the stored checksum member.
uint32_t recordChecksum(const CacheRecord &record)
{
    // Protect every sidecar field before recordCrc, excluding the checksum word.
    return crc32(reinterpret_cast<const uint8_t *>(&record),
                  offsetof(CacheRecord, recordCrc));
}

// Validate an XYZ key and derive bounded image, metadata and staging paths for it.
bool makePaths(const online_tile_request::TileKey &key)
{
    // Validate the XYZ key and derive bounded image, metadata and staging paths
    // beneath the selected lake's OSM directory.
    if (!online_tile_request::valid(key))
        return false;
    char relative[80] = {};
    const int n = snprintf(relative, sizeof(relative), "/osm/%u/%lu/%lu.png",
        static_cast<unsigned>(key.zoom), static_cast<unsigned long>(key.x),
        static_cast<unsigned long>(key.y));
    if (n < 0 || static_cast<size_t>(n) >= sizeof(relative))
        return false;

    const String full = lakeStorage_path(relative);
    // Keep every derived filename within its own destination buffer; the
    // longest suffix is ".meta.tmp" on the metadata temporary path.
    if (!full.length() || full.length() >= sizeof(activePngPath) ||
        full.length() + 10U > sizeof(activeMetaTempPath))
        return false;
    snprintf(activePngPath, sizeof(activePngPath), "%s", full.c_str());
    snprintf(activePngTempPath, sizeof(activePngTempPath), "%s.tmp", activePngPath);
    snprintf(activeMetaPath, sizeof(activeMetaPath), "%s.meta", activePngPath);
    snprintf(activeMetaTempPath, sizeof(activeMetaTempPath), "%s.tmp", activeMetaPath);
    return true;
}

// Prevent SD cache work from competing with map reads or an active map-pack copy.
bool noLongFileOwner()
{
    // Avoid competing with SD consumers whose file handles are held across
    // application-loop updates, even though each cache operation is short.
    // Both readers are cooperative and run on the application loop. Their
    // open handles span updates, so the cache waits until they have closed.
    return !offlineMap_tileReadActive() && !mapCopy_active();
}

// Check free-card capacity for the staged/final write while preserving the cache reserve.
bool enoughCardSpaceFor(uint32_t pngBytes)
{
    // Reserve ten percent of the SD card and account for temporary plus final
    // copies before starting a replace transaction.
    const uint64_t total = SD.totalBytes();
    const uint64_t used = SD.usedBytes();
    if (total == 0U || used >= total)
        return false;
    // Keep at least ten percent of the SD card free for normal map/profile use.
    // Include both the staged replacement and final metadata/image in this check.
    const uint64_t reserve = total / 10U;
    const uint64_t required = static_cast<uint64_t>(pngBytes) * 2U +
        sizeof(CacheRecord) * 2U;
    return used <= total - reserve && required <= (total - reserve) - used;
}

// Verify cache record identity, freshness fields and checksum against the requested tile key.
bool recordValid(const CacheRecord &record, const online_tile_request::TileKey &key)
{
    // Reject malformed, mismatched, unsupported or checksum-invalid metadata
    // before it can direct an SD read or conditional network request.
    return record.magic == RECORD_MAGIC && record.version == RECORD_VERSION &&
        record.zoom == key.zoom && record.x == key.x && record.y == key.y &&
        record.pngSize > 0U && record.pngSize <= ONLINE_TILE_MAX_PNG_BYTES &&
        record.storedAtUtc > 0 && record.freshnessSeconds <=
            online_tile_cache::MAX_WRAP_SAFE_FRESHNESS_MS / 1000U &&
        (record.flags & static_cast<uint8_t>(~(FLAG_NO_CACHE | FLAG_MUST_REVALIDATE))) == 0U &&
        record.recordCrc == recordChecksum(record) &&
        strnlen(record.etag, sizeof(record.etag)) < sizeof(record.etag) &&
        strnlen(record.lastModified, sizeof(record.lastModified)) < sizeof(record.lastModified);
}

// Read exactly one fixed-size sidecar record and close the SD handle before returning.
bool readRecord(const char *path, CacheRecord &record)
{
    // Load exactly one sidecar record and close its handle before returning.
    File file = SD.open(path, FILE_READ);
    if (!file || file.size() != sizeof(record)) {
        if (file) file.close();
        return false;
    }
    const bool ok = file.read(reinterpret_cast<uint8_t *>(&record), sizeof(record)) == sizeof(record);
    file.close();
    return ok;
}

// Write a metadata sidecar and reread it so short or corrupted writes are rejected.
bool writeRecordFile(const char *path, CacheRecord &record)
{
    // Write and reread one sidecar record so a short/corrupt metadata write is
    // detected before the temporary record is promoted to the active filename.
    record.recordCrc = recordChecksum(record);
    if (SD.exists(path) && !SD.remove(path))
        return false;
    File file = SD.open(path, FILE_WRITE);
    if (!file)
        return false;
    const size_t written = file.write(reinterpret_cast<const uint8_t *>(&record), sizeof(record));
    file.flush();
    file.close();
    CacheRecord verify = {};
    return written == sizeof(record) && readRecord(path, verify) &&
        verify.recordCrc == record.recordCrc;
}

// Release partial cached-tile memory and publish a failed read transaction state.
void failRead()
{
    // Free a partially filled PSRAM tile and publish one failed read state.
    if (pendingRead.pngData)
        heap_caps_free(pendingRead.pngData);
    pendingRead = {};
    cacheState = ONLINE_TILE_CACHE_FAILED;
}

// Release the borrowed HTTP response and publish the completed cache-write outcome.
void finishWrite(bool stored)
{
    // Release the borrowed HTTP pointer and publish the final write result.
    writePng = nullptr;
    writeStored = stored;
    cacheState = ONLINE_TILE_CACHE_WRITE_READY;
}

// Build a checksummed sidecar record only from a validated successful HTTP tile response.
bool buildRecord(const OnlineTileClientResult &response, CacheRecord &record)
{
    // Convert a validated HTTP 200 response into persistent metadata only when
    // its headers permit caching and a trustworthy UTC clock is available.
    if (response.error != ONLINE_TILE_ERROR_NONE || response.httpStatus != HTTP_CODE_OK ||
        !response.pngData || response.pngSize == 0U ||
        response.pngSize > ONLINE_TILE_MAX_PNG_BYTES || response.responseHeadersTruncated ||
        !online_tile_request::hasTilePngDimensions(response.pngData, response.pngSize) ||
        !network_clock::valid())
        return false;

    online_tile_cache::ResponseDirectives directives = {};
    online_tile_cache::parseResponseDirectives(
        response.cacheControl, response.expires, response.serverDate, response.age, directives);
    if (!online_tile_cache::mayPersist(directives))
        return false;

    const uint32_t freshnessMs = online_tile_cache::freshnessMs(directives);
    const uint32_t freshnessSeconds = freshnessMs / 1000U;
    const time_t now = time(nullptr);
    if (now < network_clock::MIN_VALID_UNIX_SECONDS)
        return false;

    record = {};
    record.magic = RECORD_MAGIC;
    record.version = RECORD_VERSION;
    record.zoom = response.request.key.zoom;
    record.flags = (directives.noCache ? FLAG_NO_CACHE : 0U) |
        (directives.mustRevalidate ? FLAG_MUST_REVALIDATE : 0U);
    record.x = response.request.key.x;
    record.y = response.request.key.y;
    record.pngSize = response.pngSize;
    record.pngCrc = 0U; // Calculated incrementally as bounded SD chunks are written.
    record.storedAtUtc = static_cast<int64_t>(now);
    record.freshnessSeconds = freshnessSeconds;
    snprintf(record.etag, sizeof(record.etag), "%s", response.responseEtag);
    snprintf(record.lastModified, sizeof(record.lastModified), "%s", response.responseLastModified);
    return true;
}

} // namespace

// Initialize cache state only when the caller and lake-storage subsystem both confirm SD readiness.
bool onlineTileCache_begin(bool sdReady)
{
    // Enable the cache only after both the caller and lake-storage layer confirm
    // the SD card is ready; otherwise keep all cache operations unavailable.
    cacheState = sdReady && lakeStorage_ready()
        ? ONLINE_TILE_CACHE_IDLE : ONLINE_TILE_CACHE_UNAVAILABLE;
    return cacheState == ONLINE_TILE_CACHE_IDLE;
}

// Return the current cooperative cache transaction state for scheduler/UI decisions.
OnlineTileCacheState onlineTileCache_state()
{
    // Expose the cache transaction stage to the renderer's cooperative scheduler.
    return cacheState;
}

// Validate a cache entry, allocate one PSRAM output buffer and schedule its bounded SD read.
bool onlineTileCache_startRead(const online_tile_request::TileKey &key)
{
    // Validate metadata and allocate one PSRAM response buffer, then schedule a
    // chunked body read for a single cached tile.
    if (cacheState != ONLINE_TILE_CACHE_IDLE || !lakeStorage_ready() || !noLongFileOwner() ||
        !makePaths(key))
        return false;

    CacheRecord record = {};
    if (!readRecord(activeMetaPath, record) || !recordValid(record, key))
        return false;
    File image = SD.open(activePngPath, FILE_READ);
    const bool imageValid = image && image.size() == record.pngSize;
    if (image) image.close();
    if (!imageValid)
        return false;

    pendingRead = {};
    pendingRead.key = key;
    pendingRead.pngSize = record.pngSize;
    pendingRead.pngData = static_cast<uint8_t *>(heap_caps_malloc(
        record.pngSize, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!pendingRead.pngData) {
        pendingRead = {};
        return false;
    }
    snprintf(pendingRead.etag, sizeof(pendingRead.etag), "%s", record.etag);
    snprintf(pendingRead.lastModified, sizeof(pendingRead.lastModified), "%s", record.lastModified);

    pendingRead.policy.present = true;
    pendingRead.policy.noCache = (record.flags & FLAG_NO_CACHE) != 0U;
    pendingRead.policy.mustRevalidate = (record.flags & FLAG_MUST_REVALIDATE) != 0U;
    pendingRead.policy.hasEntityTag = record.etag[0] != '\0';
    pendingRead.policy.hasLastModified = record.lastModified[0] != '\0';
    expectedReadCrc = record.pngCrc;
    readCrcState = 0xFFFFFFFFUL;
    transactionLake = lakeStorage_active();

    uint32_t remainingSeconds = 0U;
    const int64_t now = static_cast<int64_t>(time(nullptr));
    if (network_clock::valid() && now >= record.storedAtUtc && record.freshnessSeconds > 0U) {
        const uint64_t ageSeconds = static_cast<uint64_t>(now - record.storedAtUtc);
        if (ageSeconds < record.freshnessSeconds)
            remainingSeconds = record.freshnessSeconds - static_cast<uint32_t>(ageSeconds);
    }
    const uint64_t remainingMs = static_cast<uint64_t>(remainingSeconds) * 1000U;
    const uint32_t safeRemainingMs = remainingMs > online_tile_cache::MAX_WRAP_SAFE_FRESHNESS_MS
        ? online_tile_cache::MAX_WRAP_SAFE_FRESHNESS_MS : static_cast<uint32_t>(remainingMs);
    pendingRead.policy.freshUntilMs = millis() + safeRemainingMs;
    pendingRead.action = online_tile_cache::lookupAction(pendingRead.policy, millis());
    writeOffset = 0U;
    writeCrcState = 0xFFFFFFFFUL;
    cacheState = ONLINE_TILE_CACHE_READING;
    return true;
}

// Clear a failed read/write transaction so callers may retry or fall back to online fetch.
void onlineTileCache_clearFailure()
{
    // Return a failed cache transaction to idle so the caller may fetch online.
    if (cacheState != ONLINE_TILE_CACHE_FAILED)
        return;
    cacheState = ONLINE_TILE_CACHE_IDLE;
}

// Transfer a completed cached PNG and its slot token to the caller exactly once.
bool onlineTileCache_takeRead(OnlineTileCacheRead &read)
{
    // Transfer a completed cached body and its slot token to the caller; the
    // cache remains locked until the owner releases the buffer.
    if (cacheState != ONLINE_TILE_CACHE_READ_READY || read.pngData || read.ownsCacheSlot)
        return false;
    read = pendingRead;
    read.ownsCacheSlot = true;
    pendingRead = {};
    cacheState = ONLINE_TILE_CACHE_READ_HELD;
    return true;
}

// Free a caller-owned PNG buffer and release the cache slot held by its read token.
void onlineTileCache_releaseRead(OnlineTileCacheRead &read)
{
    // Free the caller-owned cached PNG and release the held cache slot once.
    const bool heldByCache = read.ownsCacheSlot &&
        cacheState == ONLINE_TILE_CACHE_READ_HELD;
    if (read.pngData)
        heap_caps_free(read.pngData);
    read = {};
    if (heldByCache)
        cacheState = ONLINE_TILE_CACHE_IDLE;
}

// Remove all image/metadata/temp files for an invalid entry when no long-lived SD owner exists.
bool onlineTileCache_invalidate(const online_tile_request::TileKey &key)
{
    // Remove image, metadata and temporary files for a corrupt entry only when
    // the cache is idle and other loop-owned SD readers have closed their files.
    // A held read or another SD owner must finish before touching this entry.
    if (cacheState != ONLINE_TILE_CACHE_IDLE || !lakeStorage_ready() ||
        !noLongFileOwner() || !makePaths(key))
        return false;

    const char *paths[] = {
        activeMetaPath, activePngPath, activeMetaTempPath, activePngTempPath
    };
    for (const char *path : paths) {
        if (SD.exists(path) && !SD.remove(path))
            return false;
    }
    return true;
}

// Validate response, policy, storage and capacity before scheduling an atomic cache write.
bool onlineTileCache_startWrite(const OnlineTileClientResult &response)
{
    // Validate cache policy, space and response ownership before borrowing the
    // HTTP buffer for a bounded, staged SD write.
    if (cacheState != ONLINE_TILE_CACHE_IDLE || !lakeStorage_ready() || !noLongFileOwner())
        return false;

    if (response.error != ONLINE_TILE_ERROR_NONE || response.httpStatus != HTTP_CODE_OK ||
        !response.pngData || response.pngSize == 0U ||
        response.pngSize > ONLINE_TILE_MAX_PNG_BYTES)
        return false;

    if (!makePaths(response.request.key))
        return false;
    if (response.responseHeadersTruncated) {
        // Unknown/truncated directives could include no-store; invalidate any
        // older copy rather than risk reusing it under uncertain instructions.
        if (SD.exists(activeMetaPath) && !SD.remove(activeMetaPath)) return false;
        if (SD.exists(activePngPath) && !SD.remove(activePngPath)) return false;
        finishWrite(false);
        return true;
    }

    online_tile_cache::ResponseDirectives directives = {};
    online_tile_cache::parseResponseDirectives(
        response.cacheControl, response.expires, response.serverDate, response.age, directives);
    if (directives.noStore) {
        if (!makePaths(response.request.key))
            return false;
        // A no-store response invalidates any older persisted copy for this key.
        if (SD.exists(activeMetaPath) && !SD.remove(activeMetaPath)) return false;
        if (SD.exists(activePngPath) && !SD.remove(activePngPath)) return false;
        finishWrite(false);
        return true;
    }

    if (!network_clock::valid())
        return false; // Persisted expiry is UTC-based and requires the GPS-set clock.

    if (!buildRecord(response, writeRecord))
        return false;
    if (!enoughCardSpaceFor(response.pngSize))
        return false;
    String parent = activePngPath;
    const int slash = parent.lastIndexOf('/');
    if (slash <= 0 || !lakeStorage_makeDirectories(parent.substring(0, slash).c_str()))
        return false;

    if (SD.exists(activePngTempPath) && !SD.remove(activePngTempPath))
        return false;
    File temp = SD.open(activePngTempPath, FILE_WRITE); // Truncate/create before chunk writes.
    if (!temp) return false;
    temp.close();

    writePng = response.pngData;
    writeOffset = 0U;
    writeStored = false;
    transactionLake = lakeStorage_active();
    cacheState = ONLINE_TILE_CACHE_WRITING;
    return true;
}

// Consume one completed write result and release the cache transaction for later work.
bool onlineTileCache_writeReady(bool &stored)
{
    // Return the completed write outcome and reopen the cache slot for the next
    // lookup or response transaction.
    if (cacheState != ONLINE_TILE_CACHE_WRITE_READY)
        return false;
    stored = writeStored;
    cacheState = ONLINE_TILE_CACHE_IDLE;
    return true;
}

// Refresh validators/expiry for a matching cached PNG after a valid conditional HTTP 304.
bool onlineTileCache_revalidate304(const OnlineTileClientResult &response)
{
    // Refresh validators and expiry for a matching cached body after HTTP 304;
    // delete the entry when updated policy forbids storage.
    if (cacheState != ONLINE_TILE_CACHE_IDLE || !lakeStorage_ready() || !noLongFileOwner() ||
        response.error != ONLINE_TILE_ERROR_NONE || response.httpStatus != HTTP_CODE_NOT_MODIFIED ||
        !network_clock::valid() ||
        !makePaths(response.request.key))
        return false;

    CacheRecord record = {};
    if (!readRecord(activeMetaPath, record) || !recordValid(record, response.request.key))
        return false;
    File cachedImage = SD.open(activePngPath, FILE_READ);
    const bool bodyStillPresent = cachedImage && cachedImage.size() == record.pngSize;
    if (cachedImage) cachedImage.close();
    if (!bodyStillPresent)
        return false;

    if (response.responseHeadersTruncated) {
        // A truncated 304 could carry no-store; drop the old entry rather than reuse it.
        if (SD.exists(activeMetaPath) && !SD.remove(activeMetaPath)) return false;
        if (SD.exists(activePngPath) && !SD.remove(activePngPath)) return false;
        return true;
    }

    online_tile_cache::ResponseDirectives directives = {};
    const bool hasNewCachePolicy = response.cacheControl[0] || response.expires[0];
    if (hasNewCachePolicy) {
        online_tile_cache::parseResponseDirectives(
            response.cacheControl, response.expires, response.serverDate,
            response.age, directives);
        if (directives.noStore) {
            if (SD.exists(activeMetaPath) && !SD.remove(activeMetaPath)) return false;
            if (SD.exists(activePngPath) && !SD.remove(activePngPath)) return false;
            return true;
        }
        record.flags = (directives.noCache ? FLAG_NO_CACHE : 0U) |
            (directives.mustRevalidate ? FLAG_MUST_REVALIDATE : 0U);
        record.freshnessSeconds = online_tile_cache::freshnessMs(directives) / 1000U;
    }

    const time_t now = time(nullptr);
    if (now < network_clock::MIN_VALID_UNIX_SECONDS)
        return false;
    record.storedAtUtc = static_cast<int64_t>(now);
    if (response.responseEtag[0])
        snprintf(record.etag, sizeof(record.etag), "%s", response.responseEtag);
    if (response.responseLastModified[0])
        snprintf(record.lastModified, sizeof(record.lastModified), "%s",
                 response.responseLastModified);

    if (!writeRecordFile(activeMetaTempPath, record))
        return false;
    if (SD.exists(activeMetaPath) && !SD.remove(activeMetaPath)) {
        SD.remove(activeMetaTempPath);
        return false;
    }
    if (!SD.rename(activeMetaTempPath, activeMetaPath)) {
        if (SD.exists(activeMetaTempPath)) SD.remove(activeMetaTempPath);
        return false;
    }
    return true;
}

// Advance one bounded SD operation and verify full-body CRC before publishing cache success.
void onlineTileCache_service()
{
    // Advance one bounded 4 KiB SD operation and verify the full PNG CRC before
    // publishing a read or replacing persistent cache files.
    if (cacheState != ONLINE_TILE_CACHE_READING && cacheState != ONLINE_TILE_CACHE_WRITING)
        return;
    if (!lakeStorage_ready()) {
        if (cacheState == ONLINE_TILE_CACHE_READING) failRead();
        else finishWrite(false);
        return;
    }
    if (lakeStorage_active() != transactionLake) {
        if (cacheState == ONLINE_TILE_CACHE_READING) failRead();
        else {
            if (SD.exists(activePngTempPath)) SD.remove(activePngTempPath);
            finishWrite(false);
        }
        return;
    }
    if (!noLongFileOwner())
        return;

    if (cacheState == ONLINE_TILE_CACHE_READING) {
        const size_t remaining = pendingRead.pngSize - writeOffset;
        const size_t count = remaining < SD_CHUNK_BYTES ? remaining : SD_CHUNK_BYTES;
        if (!makePaths(pendingRead.key)) { failRead(); return; }
        File file = SD.open(activePngPath, FILE_READ);
        if (!file || !file.seek(writeOffset) || file.read(pendingRead.pngData + writeOffset, count) != count) {
            if (file) file.close();
            failRead();
            return;
        }
        file.close();
        readCrcState = crc32Update(readCrcState, pendingRead.pngData + writeOffset, count);
        writeOffset += static_cast<uint32_t>(count);
        if (writeOffset == pendingRead.pngSize) {
            if ((readCrcState ^ 0xFFFFFFFFUL) != expectedReadCrc) {
                failRead();
                return;
            }
            // Guard against stale or mismatched cache metadata before handing
            // the PNG buffer to a future viewport decoder.
            if (!online_tile_request::hasTilePngDimensions(
                    pendingRead.pngData, pendingRead.pngSize)) {
                failRead();
                return;
            }
            cacheState = ONLINE_TILE_CACHE_READ_READY;
        }
        return;
    }

    const uint32_t remaining = writeRecord.pngSize - writeOffset;
    const size_t count = remaining < SD_CHUNK_BYTES ? remaining : SD_CHUNK_BYTES;
    File file = SD.open(activePngTempPath, "r+");
    if (!file || !file.seek(writeOffset) || file.write(writePng + writeOffset, count) != count) {
        if (file) file.close();
        if (SD.exists(activePngTempPath)) SD.remove(activePngTempPath);
        finishWrite(false);
        return;
    }
    file.flush();
    file.close();
    writeCrcState = crc32Update(writeCrcState, writePng + writeOffset, count);
    writeOffset += static_cast<uint32_t>(count);
    if (writeOffset != writeRecord.pngSize)
        return;
    writeRecord.pngCrc = writeCrcState ^ 0xFFFFFFFFUL;

    File verify = SD.open(activePngTempPath, FILE_READ);
    const bool sizeValid = verify && verify.size() == writeRecord.pngSize;
    if (verify) verify.close();
    if (!sizeValid) {
        SD.remove(activePngTempPath);
        finishWrite(false);
        return;
    }

    if (SD.exists(activeMetaPath) && !SD.remove(activeMetaPath)) {
        SD.remove(activePngTempPath);
        finishWrite(false);
        return;
    }
    if (SD.exists(activePngPath) && !SD.remove(activePngPath)) {
        SD.remove(activePngTempPath);
        finishWrite(false);
        return;
    }
    if (!SD.rename(activePngTempPath, activePngPath) ||
        !writeRecordFile(activeMetaTempPath, writeRecord) ||
        !SD.rename(activeMetaTempPath, activeMetaPath)) {
        if (SD.exists(activeMetaTempPath)) SD.remove(activeMetaTempPath);
        finishWrite(false);
        return;
    }
    finishWrite(true);
}

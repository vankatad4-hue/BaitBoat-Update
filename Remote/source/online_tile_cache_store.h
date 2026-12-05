#ifndef ONLINE_TILE_CACHE_STORE_H
#define ONLINE_TILE_CACHE_STORE_H

#include "online_tile_cache_policy.h"
#include "online_tile_client.h"

enum OnlineTileCacheState : uint8_t {
    ONLINE_TILE_CACHE_UNAVAILABLE = 0,
    ONLINE_TILE_CACHE_IDLE,
    ONLINE_TILE_CACHE_READING,
    ONLINE_TILE_CACHE_READ_READY,
    ONLINE_TILE_CACHE_READ_HELD,
    ONLINE_TILE_CACHE_WRITING,
    ONLINE_TILE_CACHE_WRITE_READY,
    ONLINE_TILE_CACHE_FAILED
};

struct OnlineTileCacheRead {
    online_tile_request::TileKey key = {};
    online_tile_cache::CachedTile policy = {};
    online_tile_cache::LookupAction action = online_tile_cache::LookupAction::FETCH;
    uint32_t pngSize = 0;
    uint8_t *pngData = nullptr; // Caller owns this PSRAM buffer after takeRead().
    bool ownsCacheSlot = false;
    char etag[128] = {};
    char lastModified[64] = {};
};

// Enable the persistent OSM cache after lakeStorage_begin() has mounted SD.
bool onlineTileCache_begin(bool sdReady);
// Read the current cooperative cache transaction state.
OnlineTileCacheState onlineTileCache_state();

// Start an asynchronous, chunked read of one cached tile. The metadata is
// validated first; PNG bytes are then read in bounded service() steps.
bool onlineTileCache_startRead(const online_tile_request::TileKey &key);
// Transfer a completed cache body into caller ownership; pair each successful
// take with releaseRead() before starting another cache operation.
bool onlineTileCache_takeRead(OnlineTileCacheRead &read);
void onlineTileCache_releaseRead(OnlineTileCacheRead &read);
// Clear the failed transaction state so online fetching can continue.
void onlineTileCache_clearFailure();
// Remove a corrupt persisted entry after its held read has been released.
bool onlineTileCache_invalidate(const online_tile_request::TileKey &key);

// Start a chunked persistent write for one successful HTTP 200 response. Keep
// the client result alive until writeReady() and release it afterwards.
bool onlineTileCache_startWrite(const OnlineTileClientResult &response);
bool onlineTileCache_writeReady(bool &stored);
// Apply a successful conditional 304 to existing metadata without replacing
// its PNG. A no-store update deletes the cached image and sidecar.
bool onlineTileCache_revalidate304(const OnlineTileClientResult &response);

// Perform at most one 4 KiB SD operation. Calls must come from the main loop;
// open files are closed before returning so other loop-owned SD users can run.
void onlineTileCache_service();

#endif

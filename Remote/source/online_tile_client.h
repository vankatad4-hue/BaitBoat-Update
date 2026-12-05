#ifndef ONLINE_TILE_CLIENT_H
#define ONLINE_TILE_CLIENT_H

#include "online_tile_request.h"
#include <stddef.h>
#include <stdint.h>

// Result of the single background HTTPS request. The worker never touches SD
// or LVGL; the caller owns pngData after takeResult() succeeds.
enum OnlineTileClientState : uint8_t {
    ONLINE_TILE_STOPPED = 0,
    ONLINE_TILE_IDLE,
    ONLINE_TILE_QUEUED,
    ONLINE_TILE_FETCHING,
    ONLINE_TILE_COMPLETE,
    ONLINE_TILE_FAILED,
    ONLINE_TILE_RESULT_HELD
};

enum OnlineTileClientError : uint8_t {
    ONLINE_TILE_ERROR_NONE = 0,
    ONLINE_TILE_ERROR_NOT_CONNECTED,
    ONLINE_TILE_ERROR_CLOCK_NOT_SET,
    ONLINE_TILE_ERROR_TLS_OR_HTTP_BEGIN,
    ONLINE_TILE_ERROR_HTTP_STATUS,
    ONLINE_TILE_ERROR_CONTENT_TYPE,
    ONLINE_TILE_ERROR_CONTENT_LENGTH,
    ONLINE_TILE_ERROR_PNG_SIGNATURE,
    ONLINE_TILE_ERROR_PNG_DIMENSIONS,
    ONLINE_TILE_ERROR_TOO_LARGE,
    ONLINE_TILE_ERROR_BODY_INCOMPLETE,
    ONLINE_TILE_ERROR_NO_MEMORY,
    ONLINE_TILE_ERROR_TIMEOUT
};

struct OnlineTileClientRequest {
    online_tile_request::TileKey key;
    char etag[128] = {};
    char lastModified[64] = {};
};

struct OnlineTileClientResult {
    OnlineTileClientRequest request = {};
    OnlineTileClientError error = ONLINE_TILE_ERROR_NONE;
    int httpStatus = 0;
    uint32_t elapsedMs = 0;
    uint32_t pngSize = 0;
    uint8_t *pngData = nullptr; // PSRAM allocation, freed by releaseResult().
    bool ownsClientSlot = false; // Internal ownership token set by takeResult().
    bool responseHeadersTruncated = false;
    char contentType[40] = {};
    char cacheControl[192] = {};
    char expires[64] = {};
    char serverDate[64] = {};
    char age[16] = {};
    char responseEtag[128] = {};
    char responseLastModified[64] = {};
};

// Start the low-priority HTTPS worker. Repeated calls are harmless; false means
// FreeRTOS could not create it, so online tiles remain unavailable.
bool onlineTileClient_begin();
// Snapshot the current worker lifecycle state for the renderer's scheduler.
OnlineTileClientState onlineTileClient_state();

// Enqueue one XYZ request. The client holds one request/result at a time and
// the renderer submits only tiles intersecting its viewport; there is no
// area-download or bulk-prefetch API here. Offline packs use separate licensed
// desktop import tools. Validators support cache revalidation; redirects are
// disabled and requests use the fixed OSM host and identifying User-Agent.
bool onlineTileClient_submit(const OnlineTileClientRequest &request);

// Transfer one result to the caller. The client remains unavailable until
// releaseResult(), which keeps the single tile buffer memory bound enforceable.
bool onlineTileClient_takeResult(OnlineTileClientResult &result);
// Release the result buffer and slot acquired by takeResult(); call once for
// every successful take before submitting the next tile.
void onlineTileClient_releaseResult(OnlineTileClientResult &result);

// Maximum compressed image body buffered in PSRAM for a single tile request.
static constexpr size_t ONLINE_TILE_MAX_PNG_BYTES = 256U * 1024U;

#endif

#pragma once

#include "online_tile_request.h"
#include <stddef.h>
#include <stdint.h>

enum OnlineTileDecodeState : uint8_t {
    ONLINE_TILE_DECODE_STOPPED = 0,
    ONLINE_TILE_DECODE_IDLE,
    ONLINE_TILE_DECODE_QUEUED,
    ONLINE_TILE_DECODE_RUNNING,
    ONLINE_TILE_DECODE_COMPLETE,
    ONLINE_TILE_DECODE_FAILED,
    ONLINE_TILE_DECODE_RESULT_HELD
};

struct OnlineTileDecodeResult {
    online_tile_request::TileKey key = {};
    uint16_t *pixels = nullptr; // Caller owns this PSRAM buffer after takeResult().
    bool ownsResultSlot = false;
};

// The decoder worker borrows compressed PNG bytes until it publishes a result.
// Keep the source buffer alive until takeResult() reports completion.
bool onlineTileDecode_begin();
// Snapshot the current worker lifecycle state.
OnlineTileDecodeState onlineTileDecode_state();
// Queue one PNG tile. The caller must keep pngData alive until takeResult() succeeds.
bool onlineTileDecode_submit(const online_tile_request::TileKey &key,
                             const uint8_t *pngData, size_t pngSize);
// Transfer a completed decode to caller ownership; release it before the next job.
bool onlineTileDecode_takeResult(OnlineTileDecodeResult &result);
void onlineTileDecode_releaseResult(OnlineTileDecodeResult &result);



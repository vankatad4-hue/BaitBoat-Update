#pragma once

#include "map_source.h"

namespace map_auto_tile_fallback {

// AUTO may show a local XYZ tile while a missing online tile is fetched.
// Explicit ONLINE/OFFLINE choices keep their selected source authoritative.
inline bool shouldLoadOfflineFallback(MapSourceMode mode,
                                      bool onlinePathSelected,
                                      bool onlinePixelsReady,
                                      bool offlineTileCovered,
                                      bool fallbackAlreadyAttempted) {
    return mode == MAP_SOURCE_AUTO && onlinePathSelected &&
           !onlinePixelsReady && offlineTileCovered &&
           !fallbackAlreadyAttempted;
}

} // namespace map_auto_tile_fallback

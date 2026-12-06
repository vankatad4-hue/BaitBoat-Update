#pragma once

#include "map_source.h"

namespace map_auto_tile_fallback {

// A fresh HTTP-cache revisit is permitted in explicit ONLINE mode even when
// connectivity is temporarily absent. AUTO chooses the licensed map pack when
// offline, and OFFLINE never displays tiles from the OSM HTTP cache.
inline bool mayDisplayOnlinePixels(MapSourceMode mode, bool onlineAvailable,
                                   bool freshCacheHit) {
    if (mode == MAP_SOURCE_OFFLINE) return false;
    if (onlineAvailable) return true;
    return mode == MAP_SOURCE_ONLINE && freshCacheHit;
}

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

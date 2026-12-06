#pragma once

#include "map_source.h"

namespace map_auto_tile_fallback {

// OSM HTTP-cache pixels may be shown only while the selected source has a
// currently usable online path; AUTO falls back to licensed SD tiles offline.
inline bool mayDisplayOnlinePixels(MapSourceMode mode, bool onlineAvailable) {
    return mode != MAP_SOURCE_OFFLINE && onlineAvailable;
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

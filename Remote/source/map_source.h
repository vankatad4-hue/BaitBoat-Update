#ifndef MAP_SOURCE_H
#define MAP_SOURCE_H

#include <Arduino.h>

// User preference for map source; online imagery is not integrated yet.
enum MapSourceMode : uint8_t {
    MAP_SOURCE_AUTO = 0,
    MAP_SOURCE_ONLINE = 1,
    MAP_SOURCE_OFFLINE = 2
};

void mapSource_begin();
MapSourceMode mapSource_getMode();
void mapSource_setMode(MapSourceMode mode);
MapSourceMode mapSource_nextMode();
const char *mapSource_modeLabel(MapSourceMode mode);
// True only when the HTTPS/PNG path and validated hotspot clock/reachability
// are ready for a live online tile request.
bool mapSource_onlineAvailable();
// Explain why online map requests cannot currently start, including hotspot,
// GPS UTC and reachability state. This is display-only.
const char *mapSource_onlineUnavailableReason();

#endif


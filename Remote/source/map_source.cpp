#include "map_source.h"
#include "internet_probe.h"
#include "network_clock.h"
#include "online_tile_client.h"
#include "online_tile_decode.h"
#include <Preferences.h>
#include <WiFi.h>

static MapSourceMode selectedMode = MAP_SOURCE_AUTO;
static bool initialized = false;

void mapSource_begin()
{
    Preferences prefs;
    if (prefs.begin("map-source", true)) {
        uint8_t stored = prefs.getUChar("mode", MAP_SOURCE_AUTO);
        prefs.end();
        selectedMode = (stored <= MAP_SOURCE_OFFLINE) ? (MapSourceMode)stored : MAP_SOURCE_AUTO;
    } else {
        selectedMode = MAP_SOURCE_AUTO;
    }
    initialized = true;
}

MapSourceMode mapSource_getMode()
{
    if (!initialized) mapSource_begin();
    return selectedMode;
}

void mapSource_setMode(MapSourceMode mode)
{
    if (mode > MAP_SOURCE_OFFLINE) mode = MAP_SOURCE_AUTO;
    selectedMode = mode;
    Preferences prefs;
    if (prefs.begin("map-source", false)) {
        prefs.putUChar("mode", (uint8_t)mode);
        prefs.end();
    }
    initialized = true;
}

MapSourceMode mapSource_nextMode()
{
    MapSourceMode next = (MapSourceMode)(((uint8_t)mapSource_getMode() + 1U) % 3U);
    mapSource_setMode(next);
    return next;
}

const char *mapSource_modeLabel(MapSourceMode mode)
{
    switch (mode) {
        case MAP_SOURCE_ONLINE: return "ONLINE";
        case MAP_SOURCE_OFFLINE: return "OFFLINE";
        default: return "AUTO";
    }
}

// Online mode is enabled only when the HTTPS/PNG workers exist and the
// phone-hotspot path has a valid clock and a successful reachability probe.
bool mapSource_onlineAvailable()
{
    return onlineTileClient_state() != ONLINE_TILE_STOPPED &&
        onlineTileDecode_state() != ONLINE_TILE_DECODE_STOPPED &&
        WiFi.status() == WL_CONNECTED && network_clock::valid() &&
        internetProbe_getState() == INTERNET_PROBE_REACHABLE;
}

const char *mapSource_onlineUnavailableReason()
{
    if (WiFi.status() != WL_CONNECTED)
        return "НЯМА ВРЪЗКА С ТЕЛЕФОННИЯ ХОТСПОТ";
    if (!network_clock::valid())
        return "ЧАКА СЕ ВАЛИДНО GPS UTC ВРЕМЕ";

    switch (internetProbe_getState()) {
        case INTERNET_PROBE_UNKNOWN:
            return "ПРОВЕРКА НА ИНТЕРНЕТ ВРЪЗКАТА";
        case INTERNET_PROBE_UNREACHABLE:
            return "ИНТЕРНЕТ ПРОВЕРКАТА НЕ УСПЯ";
        case INTERNET_PROBE_REACHABLE:
        default:
            return "ОНЛАЙН КАРТИТЕ СА НЕДОСТЪПНИ";
    }
}


#include "map_source.h"
#include "internet_probe.h"
#include "network_clock.h"
#include "online_tile_client.h"
#include "online_tile_decode.h"
#include <Preferences.h>
#include <WiFi.h>

static MapSourceMode selectedMode = MAP_SOURCE_AUTO;
static bool initialized = false;

// Load and validate the persisted source choice, defaulting to AUTO on failure.
void mapSource_begin()
{
    // Load the last map mode from Remote NVS, validating the byte before it is
    // used as an enum and defaulting safely to AUTO on missing/corrupt storage.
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

// Return the initialized ONLINE/OFFLINE/AUTO choice, loading NVS on first use.
MapSourceMode mapSource_getMode()
{
    // Lazily initialize storage and return the current ONLINE/OFFLINE/AUTO mode.
    if (!initialized) mapSource_begin();
    return selectedMode;
}

// Validate the requested enum and update RAM even if persistent storage is unavailable.
void mapSource_setMode(MapSourceMode mode)
{
    // Validate and persist a source selection while keeping the RAM choice
    // available if NVS cannot be opened for writing.
    if (mode > MAP_SOURCE_OFFLINE) mode = MAP_SOURCE_AUTO;
    selectedMode = mode;
    Preferences prefs;
    if (prefs.begin("map-source", false)) {
        prefs.putUChar("mode", (uint8_t)mode);
        prefs.end();
    }
    initialized = true;
}

// Advance AUTO → ONLINE → OFFLINE and persist the selected map source.
MapSourceMode mapSource_nextMode()
{
    // Cycle AUTO → ONLINE → OFFLINE and persist the newly selected mode.
    MapSourceMode next = (MapSourceMode)(((uint8_t)mapSource_getMode() + 1U) % 3U);
    mapSource_setMode(next);
    return next;
}

// Return the short operator-facing label for a map-source enum.
const char *mapSource_modeLabel(MapSourceMode mode)
{
    // Map the persisted enum to the short label shown in the Remote UI.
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
    // Gate online tiles on worker readiness, hotspot access, UTC time and a
    // successful reachability probe instead of treating Wi-Fi alone as enough.
    return onlineTileClient_state() != ONLINE_TILE_STOPPED &&
        onlineTileDecode_state() != ONLINE_TILE_DECODE_STOPPED &&
        WiFi.status() == WL_CONNECTED && network_clock::valid() &&
        internetProbe_getState() == INTERNET_PROBE_REACHABLE;
}

// Describe the first unmet network, clock or reachability prerequisite for ONLINE.
const char *mapSource_onlineUnavailableReason()
{
    // Explain the first unmet online prerequisite using the Remote's Bulgarian
    // status vocabulary so the operator can diagnose setup from the screen.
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


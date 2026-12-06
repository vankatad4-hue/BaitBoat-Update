#include "map_auto_tile_fallback.h"
#include <assert.h>

int main() {
    using map_auto_tile_fallback::mayDisplayOnlinePixels;
    using map_auto_tile_fallback::shouldLoadOfflineFallback;
    assert(mayDisplayOnlinePixels(MAP_SOURCE_ONLINE, true, false));
    assert(mayDisplayOnlinePixels(MAP_SOURCE_ONLINE, false, true));
    assert(!mayDisplayOnlinePixels(MAP_SOURCE_ONLINE, false, false));
    assert(mayDisplayOnlinePixels(MAP_SOURCE_AUTO, true, false));
    assert(!mayDisplayOnlinePixels(MAP_SOURCE_AUTO, false, true));
    assert(!mayDisplayOnlinePixels(MAP_SOURCE_OFFLINE, true, true));

    assert(shouldLoadOfflineFallback(MAP_SOURCE_AUTO, true, false, true, false));
    assert(!shouldLoadOfflineFallback(MAP_SOURCE_AUTO, false, false, true, false));
    assert(!shouldLoadOfflineFallback(MAP_SOURCE_AUTO, true, true, true, false));
    assert(!shouldLoadOfflineFallback(MAP_SOURCE_AUTO, true, false, false, false));
    assert(!shouldLoadOfflineFallback(MAP_SOURCE_AUTO, true, false, true, true));
    assert(!shouldLoadOfflineFallback(MAP_SOURCE_ONLINE, true, false, true, false));
    assert(!shouldLoadOfflineFallback(MAP_SOURCE_OFFLINE, true, false, true, false));
    return 0;
}

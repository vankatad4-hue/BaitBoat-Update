#ifndef MAP_RENDERER_H
#define MAP_RENDERER_H
#include <lvgl.h>
#include <stdint.h>
#include "offline_map.h"
struct MapRendererWaypoint { bool valid; float lat,lon; bool bait,hook; };
// Build the renderer's LVGL tile layer and marker/route overlays under viewport.
void mapRenderer_create(lv_obj_t *viewport);
// Update map center, heading, tiles, boat/home/waypoint markers and active route.
void mapRenderer_update(bool gpsValid,float boatLat,float boatLon,bool headingValid,float heading,
                        bool homeValid,float homeLat,float homeLon,
                        const MapRendererWaypoint *waypoints,uint8_t selectedIndex,
                        bool returnHome);
// Change and persist zoom within the renderer's supported minimum/maximum.
void mapRenderer_zoomIn();
void mapRenderer_zoomOut();
// Read the current display zoom level.
uint8_t mapRenderer_getZoom();
// Change imagery style and invalidate tiles that belong to the previous style.
void mapRenderer_setStyle(OfflineMapStyle style);
// Discard cached imagery and refresh tiles after source/storage changes.
void mapRenderer_invalidateTiles();
// Reset to follow-boat mode and restore the persisted zoom profile.
void mapRenderer_resetProfile();
// Re-enable automatic centering on the live boat position.
void mapRenderer_recenter();
#endif

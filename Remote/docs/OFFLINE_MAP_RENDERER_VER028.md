# Offline-map renderer milestone — ver028

## Implemented in source
- Geographic Web-Mercator XYZ tile placement on the Waveshare touchscreen.
- SD-backed RGB565 image tiles, bounded nine-image viewport, tile-key reuse and missing-tile caching.
- Zoom buttons (integer zoom 5–19; initial 15).
- Boat marker centered on fresh GNSS position; Home and all 16 waypoint overlays with BAIT/HOOK tags.
- Direct route line from boat to selected waypoint, or to Home while Return-Home mode is selected.
- Expanded map panel resizes its viewport.
- Waypoint/Home record writes to /missions/waypoints.bin on SD; record CRC32 and read-back verification. NVS mirror/fallback retained, and legacy four-slot NVS record migrates to the 16-slot record.
- Desktop utility converts a lawful MBTiles source into Flytec tile folders: tools/mbtiles_to_flytec.py.

## Map tile format
/maps/manifest.txt starts with FLYTEC_MAP1. Tiles:
/maps/<street|satellite>/<z>/<x>/<y>.rgb565
Each is exactly 256×256 little-endian RGB565 pixels (131072 bytes). Tile numbering is XYZ/Web-Mercator. Converter accepts MBTiles (stored row scheme TMS) and converts rows to XYZ.

## Important limitations / next tests
- This source milestone has not been compiled against the exact LVGL 9.6.0/Waveshare SDK nor tested on hardware.
- Map is north-up; compass heading is shown in the status strip but map rotation/boat-up is not yet implemented.
- No drag-pan, layer selector, map coverage index, tile download, or source attribution display on-screen yet.
- Route is a straight target line, not a route planner or boat-side mission executor.
- No map pack or map imagery is bundled. Generate a card pack from a lawful MBTiles source and copy its maps folder to the SD card.
- Renderer reads SD tiles synchronously; on-device latency, memory pressure, tile-edge behavior, zoom changes, missing-tile fallback and long-duration GPS updates must be bench tested.
- Waypoint storage is SD-primary when a card is mounted; NVS fallback is used only when SD is absent. If SD is present but writes fail, UI reports failure rather than falsely confirming persistence.

## SD mission file
/missions/waypoints.bin: fixed-size record for 16 slots, independent Home, selected slot and flags, with CRC. The writer uses a temporary file, validates read-back, then renames to the destination; NVS remains a backup/migration source. A FAT power-loss test is still required.


## Online/offline source architecture (accepted 2026-11-20)
- Google Maps may be displayed online through an authorized Maps Platform API, with required attribution and usage controls; Google tiles must not be persisted or downloaded for offline use.
- SD offline map packs must come from sources licensed for offline storage and conversion. A 1 km × 1 km area-download manager is planned; tile coverage expands to XYZ tile boundaries at each selected zoom.
- Online/offline auto fallback and map source controls are not implemented in this milestone. See `docs/ONLINE_OFFLINE_MAP_POLICY_VER029.md` for requirements.


## ver029 map-source and pack metadata update
- Remote source has AUTO / ONLINE / OFFLINE selection persisted in NVS; online renderer is unavailable and falls back to SD/no-map state.
- Offline packs are now rejected unless manifest has `pack_complete=true`, non-empty attribution, licence URL and zoom-level list.
- Validated attribution is rendered as a small overlay in the offline viewport.
- Desktop tools: `tools/map_area_planner.py` for square-area tile/storage plan; `tools/mbtiles_area_export.py` for MBTiles area subset; `tools/mbtiles_to_flytec.py` for full archive conversion. All require explicit offline rights and attribution; none downloads imagery.
- Google online integration design is in `docs/GOOGLE_MAP_TILES_ONLINE_INTEGRATION_VER029.md`; no online requests or Google content storage are implemented.


## Current renderer status (2026-11-29)

The later source now includes boat-up rotation from fresh heading telemetry,
rotated Home/waypoint/route projection, a 4×4 cooperative tile viewport, and
in-map messages for unavailable online imagery, a missing pack, waiting for a
GPS/Home center, viewport gaps in installed tile coverage and failed SD tile
reads. Coverage lookup uses the validated index without opening tile files.
Google online rendering, physical Waveshare validation and real map-pack
operation remain outstanding.

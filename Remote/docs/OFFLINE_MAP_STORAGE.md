# Offline map storage — first implementation stage

## Hardware interface

The Waveshare ESP32-S3-Touch-LCD-4.3 standard board routes TF-card SPI to GPIO11 (MOSI), GPIO12 (SCK), GPIO13 (MISO), and routes physical SD chip-select to CH422G EXIO4 (active low). The firmware reuses the CH422G instance created by `Board::init()` / `Board::begin()`; it does not create a second expander or a second I2C driver.

The Arduino ESP32 SD library still expects a GPIO chip-select argument even though the real card CS is on the expander. The current adapter therefore uses GPIO6 as an unused dummy CS argument, disables hardware CS, and keeps the physical card selected through EXIO4. GPIO6 is not assigned to the board's listed LCD, touch, TF SPI, RS485/CAN or USB signals. This arrangement follows the Waveshare SD example pattern and the documented ESP32 SD-library workaround. Confirm on the actual board before treating the mount as hardware-verified.

The mount is optional: display and touch continue if no card is inserted or mounting fails. Serial output reports the storage result.

## Map pack format currently supported

The map loader is deliberately simple and deterministic in this stage. It expects:

```text
/maps/manifest.txt
/maps/street/<zoom>/<tile-x>/<tile-y>.rgb565
/maps/satellite/<zoom>/<tile-x>/<tile-y>.rgb565
```

`manifest.txt` must begin with the exact 11-byte signature `FLYTEC_MAP1` and contain `pack_complete=true`, non-empty `attribution=`, `licence_url=`, and `zoom_levels=` fields. Firmware rejects incomplete or metadata-free packs. Each tile is an uncompressed 256 × 256 RGB565 image, exactly 131,072 bytes, with no header. Tiles use standard Web-Mercator XYZ. Missing or malformed tiles are rejected; the renderer shows a neutral missing-tile background rather than inventing land or water.

`offline_map.cpp` validates the map pack and loads individual tiles into PSRAM. The caller owns each returned buffer and must call `offlineMap_freeTile()` after LVGL no longer references it. The Remote renderer draws a 4×4 geographic viewport with boat-up rotation, waypoints, Home, route and attribution overlays. It checks the validated coverage index before opening tile files and reports a clear state when imagery is unavailable or coverage is missing.

## Current UI status

The map panel reports the selected source, GPS fix and map/coverage status separately. It distinguishes locations outside indexed coverage from SD tile-open/read failures. When no usable tile is visible it keeps a neutral background and overlays instead of implying that missing areas are water or land. No map imagery is bundled in the firmware ZIP.

## Test sequence

1. Build and run the firmware with the display board and a formatted microSD card inserted.
2. Check Serial Monitor for `SD: TF card ready`.
3. If no map pack exists, the UI should show `MAP: NO TILES ON SD`.
4. Copy a generated licensed map pack with the directory structure above and verify its manifest, index, attribution and coverage on the Remote.
5. On the Waveshare hardware, inspect missing, truncated and valid tile behavior, boat-up alignment, panning, zoom changes and update latency.

Do not use the public OpenStreetMap tile server as a bulk download source. Use a lawful offline data source and retain required attribution/licensing in the map pack.


## ver029 offline pack validation
- The full MBTiles converter requires explicit attribution and licence URL and writes `pack_complete=true`.
- The area exporter writes `pack_complete=false` when planned tiles are missing; firmware refuses such a pack.
- Firmware requires non-empty attribution, licence URL and zoom list, and displays attribution in the map viewport. Attribution overlay still requires target build/hardware validation.
- Older packs without these fields are intentionally rejected until regenerated with the updated tool.


## Desktop tool examples (offline-only)

Create a 1 km area plan and storage estimate (does not fetch tiles):

```sh
python3 Remote/tools/map_area_planner.py --lat 43.0 --lon 25.0 --zooms 14,15,16,17 --source "Licensed MBTiles source" --attribution "Source attribution" --licence-url "https://example.org/licence" --output map-plan.json
```

Extract only the area from an existing licensed MBTiles archive:

```sh
python3 Remote/tools/mbtiles_area_export.py lake.mbtiles ./sd-map --style satellite --lat 43.0 --lon 25.0 --side-m 1000 --zooms 14,15,16,17 --provider "Source name" --attribution "Attribution text" --licence-url "https://example.org/licence"
```

The exporter needs Pillow. Inspect `./sd-map/maps/area_plan.json` and the manifest; do not copy an incomplete pack (missing tile count must be zero) to the remote. Confirm the source licence allows offline storage and use before running.

The full-archive converter accepts the same required style, attribution and licence fields and produces `coverage_index.csv` plus the manifest fields required by the firmware importer:

```sh
python3 Remote/tools/mbtiles_to_flytec.py lake.mbtiles ./sd-map --style satellite --attribution "Attribution text" --licence-url "https://example.org/licence"
```

Both exporters are capped at 6,000 tiles to match the Remote firmware index and import buffers. They remove the existing `manifest.txt` completion marker before modifying tile data and write a fresh manifest last. The full-archive converter sorts its coverage index in firmware XYZ order. The local map-tool CI covers both export paths; physical SD import and rendering still need the Remote board.


## Coverage index ver029.1
The MBTiles area exporter now writes `/maps/coverage_index.csv` (`z,x,y,present`) including missing planned tile entries. The remote requires a valid index at boot and checks indexed coverage before tile reads. Firmware index limit is 6000 rows. Map Manager shows coverage counts and selected area coverage. This is not a downloader or staged-pack installer; no import transfer progress exists yet.


## Coverage index + import path
- Exported pack includes `maps/coverage_index.csv` with `z,x,y,present` rows, including missing planned tiles. Incomplete packs are rejected for installation.
- On-device index is loaded into PSRAM (maximum 6000 rows), sorted XYZ keys are validated, and binary search gates tile reads.
- Staged installation source path on SD: `/map-import/`; destination: `/maps/`. Import uses 4KiB writes and installs index/manifest last. The manifest is removed before overwriting the active pack, so an interrupted import is fail-closed.
- Manager shows GPS/manual centre, fixed 1km area, zoom 14–19, storage estimate, index stats, coverage and import progress. No network downloader is included.

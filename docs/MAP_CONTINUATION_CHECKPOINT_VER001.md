# Map integration checkpoint — 2026-12-01

## Current branch and implementation state

- Branch: `platformio-unified-r30h20`; starting revision for this increment was `16c0be0237865700b003dfcad12b8667232de0b0`.
- Offline OSM-derived RGB565 map packs render from SD with boat-up orientation and GPS, Home, waypoint and route overlays. Desktop QGIS/PBF pack creation is documented; a real fishing-area pack still needs to be loaded and checked on the Remote.
- Online OSM standard raster integration is now connected in source: viewport-only XYZ scheduling, one HTTPS tile request/result at a time, built-in CA validation, redirects disabled, bounded body/timeouts, PNG signature/IHDR checks, persistent chunked SD cache, CRC validation, ETag/Last-Modified revalidation, and `Cache-Control`/`Expires` policy handling.
- New `Remote/source/online_tile_decode.{h,cpp}` uses PNGdec 1.1.7 for 256×256 row callbacks into a PSRAM RGB565 buffer. The low-priority worker performs no LVGL or SD operations; the renderer attaches finished buffers on the LVGL thread. Online attribution is shown while online tile imagery is visible.
- Startup creates the HTTPS and decode workers. `mapSource_onlineAvailable()` now gates AUTO-to-online selection on worker availability, Wi-Fi association, authenticated GPS UTC and successful reachability probe. Explicit ONLINE can still display valid cached tiles while network requests are unavailable.
- Current increment is **not yet build-verified**. This environment has no usable PlatformIO or C++ compiler. Exact-head GitHub Actions must pass before this renderer is called build-accepted. No physical Wi-Fi, SD, decoder, memory-pressure, tile-policy or display test has been performed.

## Online implementation limits and acceptance still required

- Only OSM standard 256×256 PNG raster tiles are supported. Standard OSM tiles do not provide alternate nautical styling; a future style/provider change must retain its own terms, attribution, URL and cache policy review.
- Verify PNGdec integration and worker memory/stack use in the Remote PlatformIO build. Then test real PNG samples, cache hit/miss, 200/304, expired/no-cache/no-store, interrupted transfer, SD removal/full, viewport pan/zoom and source switching on the physical Remote.
- Confirm the phone hotspot allows TLS to the tile endpoint and the GPS-set UTC clock is valid. The 204 probe only demonstrates reachability to its own endpoint.
- Do not bulk-download tiles. Requests come only from the current visible 4×4 viewport. Keep OSM attribution visible whenever online tiles are displayed and follow the [OSM tile usage policy](https://operations.osmfoundation.org/policies/tiles/).
- The offline converter/SD renderer remains the dependable fallback. User's fishing area and physical SD acceptance are still outstanding.

## Hardware design work linked to map progress

- The original Remote design image is a concept only; its 480×272 display callout differs from the selected Waveshare 800×480 board.
- `Remote/New_Handheld_Remote/MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md` records the display retention issue, antenna/joystick collision and candidate relocation, collar spacing, 310 mm shell width versus common 220 mm printer beds, and remaining part measurements. OpenSCAD is unavailable here, so no geometry was rendered or fit-validated.
- `docs/BOAT_REMOTE_MODULE_CARRIER_PCB_REQUIREMENTS_R1.md` records two low-voltage module carriers. Motor and solenoid driver/power stages remain explicitly excluded; unsigned sonar pins remain DNP pending review.
- Latest user layout direction is a left 1×4 Menu/Calibration/Home/STOP and right 2×4 Hopper L/R, Hook L/R, Lights, Slow/Fast, OK, Back. The battery is one removable one-piece 1S4P pack in a single bay. STOP is immediate; Back is UI/release cancel. Touch stays enabled; left-stick menu navigation with neutral-stick handback is a required software task and is not yet implemented. Lights and speed command functions remain unassigned pending safe Boat-side interfaces.
- Updated the Remote carrier connector plan for four left button signals, seven right-bank expander signals plus separate OK, both two-axis joysticks via ADS1115, and the one-piece battery input. No motor or solenoid driver is included.

## Next steps

1. Sync this exact source and documentation increment to `platformio-unified-r30h20` and check its Boat/Remote build, Remote host checks, inventory and package workflows.
2. Resolve any target compile findings; do not describe online maps as validated until exact-commit CI passes.
3. On the board, verify display responsiveness and peak free PSRAM while online imagery is displayed; exercise cache and connection failure paths.
4. Choose online-map behavior for `AUTO` when a network tile is missing: currently AUTO selects online only while connectivity is available, otherwise it falls back to the offline pack.
5. Before manufacturing, measure the exact screen/glass, controls, antennas, radios, one-piece battery and printer bed, then render CAD and run collision/fit checks. The current front layout is left 1×4 and right 2×4.


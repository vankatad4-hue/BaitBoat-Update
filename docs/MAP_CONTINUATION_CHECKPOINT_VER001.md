# Map integration checkpoint — 2026-12-01

> Latest verification: menu navigation and AUTO per-tile map fallback source commit `7826e6179af4d43288574d0ba15574112668d1bb` is synced to `platformio-unified-r30h20` and documented below. Exact-head Remote host [run 47278858620](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47278858620), Boat + Remote no-flash PlatformIO [run 47278858663](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47278858663), source inventory [run 47278858603](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47278858603), ZIP packaging [run 47278858528](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47278858528), and local Remote target build all passed. No firmware was flashed. Earlier map-module verification remains detailed below.

## Current branch and implementation state

- Branch: `platformio-unified-r30h20`; online map implementation baseline `a2e88197d0cec4d85db8d8362e9b262015ce479d`; current menu/map source commit `7826e6179af4d43288574d0ba15574112668d1bb`; continuation docs commit `9bfffd76`.
- Offline OSM-derived RGB565 map packs render from SD with boat-up orientation and GPS, Home, waypoint and route overlays. Desktop QGIS/PBF pack creation is documented; a real fishing-area pack still needs to be loaded and checked on the Remote.
- Online OSM standard raster integration is now connected in source: viewport-only XYZ scheduling, one HTTPS tile request/result at a time, built-in CA validation, redirects disabled, bounded body/timeouts, PNG signature/IHDR checks, persistent chunked SD cache, CRC validation, ETag/Last-Modified revalidation, and `Cache-Control`/`Expires` policy handling.
- New `Remote/source/online_tile_decode.{h,cpp}` uses PNGdec 1.1.7 for 256×256 row callbacks into a PSRAM RGB565 buffer. The low-priority worker performs no LVGL or SD operations; the renderer attaches finished buffers on the LVGL thread. Online attribution is shown while online tile imagery is visible.
- Startup creates the HTTPS and decode workers. `mapSource_onlineAvailable()` now gates AUTO-to-online selection on worker availability, Wi-Fi association, authenticated GPS UTC and successful reachability probe. Explicit ONLINE can still display valid cached tiles while network requests are unavailable.
- Exact-commit CI passed for the Remote PlatformIO target, Boat PlatformIO target, Remote portable host suite, conservative source inventory, ZIP packaging and standalone R30H-90 dual-core bench. The first build attempt exposed an invalid PlatformIO registry dependency name; the dependency now pins the official PNGdec 1.1.7 release commit (`64f9f3bc11cc1acb49f5bce823baae6ece910ba6`) from the upstream Git repository. This is build acceptance only. No physical Wi-Fi, SD, decoder, memory-pressure, tile-policy or display test has been performed.

## Online implementation limits and acceptance still required

- Only OSM standard 256×256 PNG raster tiles are supported. Standard OSM tiles do not provide alternate nautical styling; a future style/provider change must retain its own terms, attribution, URL and cache policy review.
- Test real PNG samples, cache hit/miss, 200/304, expired/no-cache/no-store, interrupted transfer, SD removal/full, viewport pan/zoom and source switching on the physical Remote; confirm worker stack/PSRAM headroom under full UI load.
- Confirm the phone hotspot allows TLS to the tile endpoint and the GPS-set UTC clock is valid. The 204 probe only demonstrates reachability to its own endpoint.
- Do not bulk-download tiles. Requests come only from the current visible 4×4 viewport. Keep OSM attribution visible whenever online tiles are displayed and follow the [OSM tile usage policy](https://operations.osmfoundation.org/policies/tiles/).
- The offline converter/SD renderer remains the dependable fallback. User's fishing area and physical SD acceptance are still outstanding.

## Hardware design work linked to map progress

- The original Remote design image is a concept only; its 480×272 display callout differs from the selected Waveshare 800×480 board. New front and isometric concept previews live under `Remote/New_Handheld_Remote/CONCEPT/RENDER_R6_4/`; they are not generated from or validated against a 3D CAD mesh.
- `Remote/New_Handheld_Remote/MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md` records the display retention issue, antenna/joystick collision and candidate relocation, collar spacing, 310 mm shell width versus common 220 mm printer beds, and remaining part measurements. OpenSCAD is unavailable here, so no geometry was rendered or fit-validated.
- `docs/BOAT_REMOTE_MODULE_CARRIER_PCB_REQUIREMENTS_R1.md` records two low-voltage module carriers. Motor and solenoid driver/power stages remain explicitly excluded; unsigned sonar pins remain DNP pending review.
- Latest user layout direction is a left 1×4 Menu/Calibration/Home/STOP and right 2×4 Hopper L/R, Hook L/R, Lights, Slow/Fast, OK, Back. The battery is one removable one-piece 1S4P pack in a single bay. STOP is immediate; Back is UI/release cancel. Touch stays enabled. Left-stick menu focus movement, physical OK activation, left/right LVGL key delivery, command suppression while menus are open, and neutral-stick handback before propulsion re-arms are implemented and host/target-build checked. Hardware focus visibility and joystick handback ergonomics still need physical testing. Lights remains inactive; owner-suggested candidate is the Sonar coprocessor GPIO4 with a separate driver and reviewed UART interface. Slow/Fast now has a local stick-profile development candidate (see the master specification and main continuation checkpoint); it does not add a Boat command.
- AUTO map mode now falls back to a covered SD tile while a per-tile online request runs or retries. Online pixels replace the fallback only after decoding succeeds; explicit ONLINE/OFFLINE selections remain authoritative. Mixed-source attribution includes both online and offline pack attribution. Host policy coverage and target compile results are recorded in the continuation checkpoint.
- Updated the Remote carrier connector plan for four left button signals, seven right-bank expander signals plus separate OK, both two-axis joysticks via ADS1115, and the one-piece battery input. No motor or solenoid driver is included.

## Remaining acceptance and design tasks

1. On the board, verify display responsiveness and peak free PSRAM while online imagery is displayed; exercise cache and connection failure paths.
2. Choose online-map behavior for `AUTO` when a network tile is missing: currently AUTO selects online only while connectivity is available, otherwise it falls back to the offline pack.
3. Before manufacturing, measure the exact screen/glass, controls, antennas, radios, one-piece battery and printer bed; then render CAD and run collision/fit checks. The current front layout is left 1×4 and right 2×4.

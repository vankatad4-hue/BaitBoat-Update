# GPS location and offline map integration

> **Historical planning baseline:** This plan predates the current Boat GNSS/compass telemetry path and the Remote's OSM ONLINE/AUTO/OFFLINE renderer. Its Google-provider and “radio placeholder” statements are not current implementation status. See [Remote master status](PROJECT_MASTER_STATUS.md) and the [map continuation checkpoint](../../docs/MAP_CONTINUATION_CHECKPOINT_VER001.md). Physical GPS, compass, map, radio and safety acceptance remain separate gates.

## Hardware/data path

The GPS receiver is installed on the boat, not the handheld remote. The selected boat controller/GNSS board is the Heltec Wireless Tracker V1.2 (ESP32-S3FN8 + UC6580 GNSS). GNSS UART routing, protocol, update rate, power-enable behavior and antenna configuration must be confirmed against the exact V1.2 schematic and tested board; do not carry over HGLRC-specific UBX settings. Heading/motion data comes from the selected GY-91-style MPU-9250 + BMP280 module over I2C initially. Verify the exact breakout pinout, voltage and address before wiring.

Boat-side firmware responsibilities (not yet implemented in this remote archive):

1. Parse UBX NAV-PVT and validate fix type, coordinates, satellite count and horizontal accuracy.
2. Read MPU-9250 accelerometer, gyroscope and magnetometer; calibrate the magnetometer, correct mounting orientation and validate magnetic interference with motors and solenoids operating.
3. Build a radio telemetry message containing latitude/longitude, fix type, satellite count, horizontal accuracy, heading, speed and a sequence/timestamp.
4. Transmit it over the selected radio link with integrity checking.

Remote responsibilities implemented in the current source:

- `BoatTelemetry` now carries GPS fix type, satellite count and estimated horizontal accuracy.
- `telemetryUpdate()` timestamps the local receipt of a telemetry update.
- `telemetryApplyToBoatState()` accepts a position only when the receiver reports a 3D fix, coordinates are in range and telemetry is no older than 2 seconds.
- The main screen displays latitude, longitude, satellites, estimated accuracy and heading. The boat marker remains hidden without a fresh valid fix.

The selected nRF24L01+ PA/LNA radio transport remains a placeholder. Therefore, no live coordinates can reach this UI until the packet decoder calls `telemetryUpdate()` with a validated packet.

## Offline map decision

Use licensed offline map data on microSD in the Waveshare remote as the operational fallback. Google Maps Platform is the selected online imagery design, but its authorized client is not implemented. The Remote source selector supports AUTO, ONLINE and OFFLINE; its button displays `AUTO/SD` while AUTO resolves to SD because online imagery reports unavailable.

The current remote display adapter now attempts to mount the Waveshare SD interface using GPIO11/12/13 and the board-owned CH422G EXIO4 card select. The GPIO6 dummy-CS arrangement is documented in `OFFLINE_MAP_STORAGE.md` and still requires physical-board verification.

The Remote now has an Arduino-native SD/PSRAM tile loader and LVGL renderer. Installed RGB565 tiles are projected geographically, rotated with valid boat heading, and drawn with boat, Home, waypoint and route overlays. The validated coverage index gates tile reads. The 4×4 viewport cache reads one 4 KiB chunk or opens one file per renderer update.

## Map behaviour and next work

- Boat-up orientation (the selected interface preference): keep the boat marker centred and rotate the map using a calibrated compass heading.
- Street/standard and satellite map styles, with a user-selectable layer.
- Zoom in/out and recenter-on-boat controls.
- Saved waypoints and home marker; waypoint coordinates must be stored independently from the map tiles.
- Map tile cache in PSRAM; SD reads are cooperative and bounded per renderer update.
- Missing tiles must show a clear no-map-data state and must never be mistaken for land/water geometry.
- The renderer reports unavailable online imagery, missing offline packs, waiting for GPS/Home, viewports outside installed tile coverage, and failed SD tile reads even when the coverage index lists the tile.
- Next: authorized online Google Map Tiles API requests, secure credential provisioning, connectivity/session handling, transient decoding/rendering and attribution. Physical Waveshare testing of tile alignment, coverage messaging, SD behavior and touch panning is also outstanding.

## Safety and validation

GPS position alone is not proof of a safe route or a valid heading. Autopilot and return-home must require fresh GNSS data, valid compass heading, a valid home point, acceptable position accuracy, and boat-side watchdog/failsafe checks. If GPS becomes stale or invalid, the remote must visibly report it and the boat-side controller must independently decide its safe response.

## Map renderer implementation stage (2026-11-16)

The current working archive includes `map_projection.h/.cpp`, a hardware-independent Web-Mercator projection module. It converts WGS84 latitude/longitude to slippy-map world pixels and back, and rotates viewport offsets using compass heading.

Map tiles are supplied separately from firmware and must retain their licensed source attribution. Neither this software nor the map-pack tools download imagery from public tile servers.


For the complete project decisions and current readiness boundary, see [`PROJECT_MASTER_STATUS.md`](PROJECT_MASTER_STATUS.md).

## Boat-up offline renderer continuation (2026-11-28)

The Remote renderer now rotates installed RGB565 offline tiles around the
boat using fresh heading telemetry. Home, waypoint and route overlays use the
same rotated projection; map dragging is transformed back into world
coordinates. If heading is invalid or outside 0–359.999 degrees, the renderer
falls back to north-up. This is software implementation only: compass
calibration, tile-edge alignment, SD load time and rendering performance still
need review on the Waveshare board. Online Google Maps rendering remains
separate and unavailable until its credential, TLS, decoder and attribution
path is implemented. Map tiles are not downloaded from Google or public OSM
servers.

The boat-up change is synced at source commit `35ac5fc6`. Its Remote
PlatformIO no-flash build passed in [run #46165649894](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46165649894),
Remote host checks passed in [run #46165649926](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46165649926),
source inventory passed in [run #46165649845](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46165649845),
and packaging passed in [run #46165649836](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46165649836).
These verify compile/software contracts only; heading calibration, SD tile
alignment and runtime rendering still need the physical Waveshare remote.

## Offline coverage feedback (2026-11-29)

The map viewport now labels the main no-data states directly: unavailable online
imagery, a missing offline pack, waiting for a GPS/home center, and a viewport
outside the installed tile coverage. Coverage feedback uses the validated pack
index and does not open files or trigger network requests. Tile rendering and
coverage status still require validation on the Waveshare display with an
installed pack that includes both covered and uncovered locations.

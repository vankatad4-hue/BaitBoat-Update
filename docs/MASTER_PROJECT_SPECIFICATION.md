# FLYTEC V080 — MASTER_PROJECT_SPECIFICATION

**Revision:** 1.5 — 2026-12-18 (active carrier scope reconciled with sonar freeze, physical acceptance pending)

**Owner-approved purpose:** permanent definition of what we are building.  
**Repository:** https://github.com/vankatad4-hue/BaitBoat-Update  
**Development branch:** `platformio-unified-r30h20`  
**Baseline reviewed:** `f8b55b5c56ec86d1a593d632542362aaa7452e46`.

This document is the stable engineering requirements and design baseline. It is not a release certificate, progress log, or authority to energize hardware. The [continuation checkpoint](CONTINUATION_CHECKPOINT_VER001.md) records where we are, evidence, blockers and next tasks; [revision history](../PROJECT_REVISION_AND_UPDATES.md) records changes. **Confirmed requirements**, **candidate designs**, and **implementation/acceptance evidence** must remain distinct. Where a dated historical document conflicts with the latest authorized decision, reconcile it explicitly rather than silently reverting the design. Canonical code and approved electrical drawings govern exact implementation; unresolved conflicts are blockers, not permission to guess.

## 1. Engineering role and objective

Act as an embedded systems, electronics, RF, C++/FreeRTOS, LVGL, GIS and mechanical engineering team. Reconstruct, complete, optimize and maintain a comprehensive Flytec V080 fishing bait-boat retrofit, not a simplified RC boat. Deliver a modular, repairable, documented, reproducible system with software and hardware acceptance evidence. An AI rebuilding the project should audit this specification and the repository before writing code. Without the repository it can recreate the architecture, but must not claim wire/protocol or source compatibility.

## 2. Source of truth and project structure

Read the following at the active branch before starting work:

- [README](../README.md), [revision history](../PROJECT_REVISION_AND_UPDATES.md), [continuation checkpoint](CONTINUATION_CHECKPOINT_VER001.md).
- [Boat](../Boat/README.md), [Remote](../Remote/README.md), [Sonar checkpoint](../Sonar/CONTINUATION.md), Boat/Remote master status files.
- [Map checkpoint](MAP_CONTINUATION_CHECKPOINT_VER001.md), [core allocation](CORE_ALLOCATION_R30H66.md), [priced BOM](PROJECT_PRICED_BOM_VER002.md), [PCB design](PCB_DESIGN/).
- `Boat/source/boat_pin_assignments.h`, `Remote/source/remote_pin_assignments.h`, `Sonar/src/sonar_pin_map.h`, `Common/source/`, all PlatformIO configurations and GitHub Actions workflows.
- Exact approved mechanical/electrical revisions and dated test results.

Use Boat/, Remote/, Sonar/, Common/, docs/ and .github/workflows/. Shared codecs and protocol contracts belong in Common/source. Keep history and old releases, but distinguish superseded hardware from current designs.

## 3. Functional requirements

Manual differential-thrust control; TANK and STEERING modes; GPS-guided autonomous navigation; up to 16 named waypoints; Home and RTH; waypoint missions with selectable bait and hook releases; manual override; redundant authenticated radio links; battery monitoring and low-battery recovery; offline and online maps; live scrolling sonar echograms, depth and water temperature; atmospheric temperature/pressure; Bulgarian touchscreen UI; diagnostics and firmware maintenance. Preserve mission safety and recoverability. Aim for 0.5–10 m useful fishing depth, subject to validated sonar performance.

## 4. System architecture

The active hardware design has two radio endpoints. The third processor is reserved for a future upgrade.

- **Boat:** ESP32-S3-DevKitC-1-N32R16V; sensors, navigation, propulsion, releases, battery, safety state and communications.
- **Remote:** Waveshare ESP32-S3-Touch-LCD-4.3 Standard, SKU 25948, 800×480; LVGL, joystick/buttons, maps, waypoint/mission management and telemetry.
- **Sonar:** owner-confirmed 4 MB classic ESP32 DevKit with 38 header pins (19 per row); use the linked Espressif ESP32-DevKitC V4 dimensions as the current mechanical reference. The owner's exact 32E/32UE antenna variant and genuine-vs-clone status remain unverified. Dedicated ultrasonic front end and processing. Bidirectional project UART to Boat. Boat forwards sonar data over the primary radio to Remote; no separate sonar radio.

The [active Boat and Remote logic carriers](PCB_DESIGN/logic_carriers/README.md) exclude sonar. Retain the combined Boat/Sonar concept for future review. See section 21.

## 5. Boat hardware and power

| Function | Baseline / selection |
|---|---|
| MCU | ESP32-S3-DevKitC-1-N32R16V |
| Primary radio | nRF24L01+ PA/LNA |
| Backup | E22 LoRa-family radio (current source); exact module and regulatory configuration to verify |
| Motors | Two 550 brushed motors, independent forward/reverse; no rudder |
| Motor driver | Cytron MDD20A |
| GNSS/compass | HGLRC M100 PRO B101, QMC5883L |
| IMU/weather | GY-91 MPU9250 + BMP280 |
| GPIO expansion | MCP23017 |
| Battery monitor | INA231 |
| Release driver | EKM014 4-channel module |
| Hoppers | Two FW0630-009 12 V solenoids |
| Hooks | Two FW0630-001 12 V solenoids |
| Battery | 3S4P Li-ion 18650, 11.1 V nominal, ~10 Ah using 2500 mAh cells; 20 A BMS candidate |
| Regulators | TSR 2-2450 5 V; D24V10F3 3.3 V candidate/module baseline |

Validate load/inrush, stall currents, regulator headroom, fuses, protection, thermal margins, grounding, connector/wire ratings and exact parts against current BOM and electrical documents. Do not infer safety from nominal ratings. No SD card on Boat. Preserve independent motor/release modules outside carrier PCBs.

## 6. Boat GPIO baseline (unsigned design)

Canonical source: [Boat GPIO map](../Boat/source/boat_pin_assignments.h). Current candidate ESP32-side signal names:

| Signal | GPIO |
|---|---:|
| GNSS_TX / GNSS_RX | 4 / 5 |
| I2C SCL / SDA | 7 / 8 |
| nRF CSN / CE | 9 / 10 |
| nRF MOSI / SCK / MISO | 11 / 12 / 13 |
| E22 NRST / AUX / M0 / M1 | 6 / 14 / 15 / 16 |
| E22 TX / RX | 17 / 18 |
| Sonar UART RX / TX | 21 / 47 |
| MDD PWM1 / PWM2 | 39 / 40 |

nRF IRQ and physical GNSS PPS not assigned. GPIO1/2/41/42 are reserved, not available spares. MCP23017 0x27: GPB0/1 motor directions, GPA0/1 left/right hoppers, GPA2/3 left/right hooks. INA231 0x40, QMC5883L 0x0D, MPU9250 0x68, BMP280 0x76. Confirm connector perspectives, electrical levels, straps, power-up states and pin continuity before connecting. The Sonar GPIO21/47 UART interface is still unsigned.

## 7. Boat firmware requirements

Independent signed motor speeds, forward/reverse and differential turning, bounded ramping, GPS fix/position/course/speed/UTC, compass and IMU processing, battery/current and weather telemetry, independent hopper/hook actuation with one solenoid at a time and bounded pulses, release feedback where actually available, autonomous navigation, mission acknowledgement and completion policy, STOP/watchdog/RTH, sonar UART reception, diagnostic and OTA maintenance interfaces.

Default waypoint arrival radius 3 m, configurable. Mission navigates to a selected waypoint, runs explicitly requested release actions once and performs configured completion behavior. Manual override may temporarily suspend/resume mission or switch to manual, as configured; require safe transitions. Automatic horizontal figure-eight compass calibration with Start/Abort, persistent parameters, and no vertical rotation requirement. Distinguish intentional authorized calibration maneuver on water from joystick calibration, which must never actuate Boat. Do not assert physical release success from a software acknowledgement.

## 8. Operational safety and recovery

Owner's chosen policy is **software-only STOP/RTH**, no dedicated independent hardware failsafe controller or separate hardware-failsafe test program. Normal BMS/fuses/electrical protection and fail-safe power-up states are still required. This is not a claim that software alone guarantees physical safety.

- STOP has priority over all motion/release/sonar traffic, invalidates queued and already-dequeued stale movement, uses correlated ACK plus subsequent STOP status, retries on busy/loss and requires explicit authorized rearm.
- Both links lost for >10 s: abort mission and RTH when valid Home, fix, heading and navigation conditions permit; otherwise follow the defined safe inhibited state.
- Low Boat battery: operator warning, mission abort and RTH when safe. Green/amber/red Remote battery indication; use reviewed thresholds and hysteresis from current implementation, not invented values.
- Reject malformed, stale, unauthorized, duplicate/replayed commands and invalid control inputs. Invalid joystick values never move motors. Require neutral controls on steering-mode changes and menu/calibration handback.
- One solenoid at a time, bounded activation and cooldown. Never enable unreviewed output paths. Keep actuators disconnected until authorized commissioning. Verify actual safe motor and release behavior physically; tests/ACKs do not certify actuators.

## 9. Radio protocol

nRF24L01+ PA/LNA on both endpoints as primary; current E22 LoRa-family implementation as redundant critical control link. Exact radio SKUs, regional band/power and antenna installation require review. Bidirectional command/telemetry, authenticated sessions, sequence/replay checks, correlated ACKs, freshness, retry, session rollover/recovery and link diagnostics. Preserve existing authenticated 32-byte frame and compact 8-byte payload contracts where applicable. Use canonical Common/source headers and tests for exact format, auth keys/configuration and command IDs; never invent compatible frames or expose secrets. Backup transports critical control, STOP/RTH and restricted steering; do not flood it with sonar profiles. Measure reliability and latency on physical radios.

## 10. Dual-core ownership

| Target | Intended Core 0 | Intended Core 1 |
|---|---|---|
| Boat | Radio I/O, sessions, validation, ACK/telemetry | Navigation, sensors, sonar UART, motors, releases, safety |
| Remote | Radio I/O, STOP/ACK, telemetry receive | LVGL, touch, joystick/buttons, command generation, SD/maps |

Use bounded FreeRTOS queues, immutable snapshots, single ownership, STOP epoch protection and non-blocking handoff. No concurrent unsynchronized SPI/I2C/SD; LVGL stays on its authorized thread. Worker initialization must fail closed; no task destruction with active resources. Production radio ownership remains legacy-only until commissioned exclusive ownership transfer; bench worker builds/host lifecycle tests are not physical migration. Verify core IDs, RF isolation, cold start, timing and RF tails, queue load, STOP latency, watchdog and stack/heap on both boards before activation. See [core allocation](CORE_ALLOCATION_R30H66.md).

## 11. Remote hardware

Waveshare ESP32-S3-Touch-LCD-4.3 Standard SKU 25948, 800×480 capacitive display; nRF24L01+ PA/LNA and E22 backup; two dual-axis analogue joysticks; ADS1115; MCP23017 expanders; SC18IS606 nRF SPI bridge; SC16IS750 E22 UART bridge; board TF/microSD; removable one-piece 1S4P 18650 pack (~10 Ah with 2500 mAh cells); USB-C charge/update; TPS63070 3.3 V radio buck-boost candidate; passive piezo alert candidate (no approved pin). Battery protection, charging topology, current budget and regulator selection require electrical review; do not parallel independent chargers.

Preserve Waveshare board-owned RGB panel, touch, TF, USB, CH422G, RS485 and console resources. Native I2C SDA8/SCL9; TF MOSI11/SCK12/MISO13, board-controlled CS. Canonical [Remote GPIO map](../Remote/source/remote_pin_assignments.h) overrides generic ESP32 diagrams.

| I2C device | Address |
|---|---|
| Button MCP23017 | 0x20 |
| Radio IO MCP23017 | 0x21 |
| ADS1115 axes | 0x4A (ADDR tied to SDA; physical strap not verified) |
| SC16IS750 E22 | 0x48 |
| SC18IS606 nRF | 0x28 |

No direct Remote sonar GPIO. Reserve board resources and unpopulated expander bits.

## 12. Remote mechanical and physical controls

Central 4.3-inch touchscreen, two joysticks, ergonomic grips, central power above display, USB-C access, rear external antenna arrangement, no shoulder/rear control keys. One removable 1S4P pack in a single bay. Latest 12-key panel supersedes earlier 16-key design:

| Left 1×4 | Right 2×4 |
|---|---|
| Menu | Hopper L / Hopper R |
| Calibration | Hook L / Hook R |
| Home/RTH | Lights / Slow-Fast |
| STOP | OK / Back |

STOP immediate, OK confirm, Back UI/release cancel. Eleven buttons on MCP 0x20, OK on MCP 0x21 GPA4; use exact scanner crosswalk, not physical row index as command ID. Lights remains an explicit no-op in production. Owner-suggested architecture: use the independent Sonar ESP32 to control the Boat lights through the existing authenticated Remote→Boat link and Boat→Sonar UART, with candidate GPIO4 and a separate default-off load driver. Candidate switch for two compatible voltage-rated lamps together: DFRobot DFR0457, with separate current limiting for bare LEDs and supply selected only after measuring lamp requirements. Not a constant-current driver; not approved for assembly. No extra Boat GPIO or MCP register is assigned. Use primary-only authenticated CMD_LIGHTS_SET=12 action and ACK type 12, explicit desired ON/OFF with zero motor fields, separate CRC16 10-byte UART request/result, and correlated outcome. Candidate control admission requires confirmed manual operation, healthy primary link and no STOP/failsafe. Unknown state is first recovered via explicit OFF; UI distinguishes disabled, pending, last command ACK and unknown, never actual illumination. Cancel outstanding confirmation on STOP, link/session loss or mission transition; cancellation does not prove a lamp has switched off. All runtime gates remain disabled until reviewed. Preserve STOP priority; keep the AFE independently off when only lights are needed, and keep the coprocessor awake while lights are on (proposed policy). Deep sleep only when both services are off; wake must not enable the AFE merely to turn lights on. Electrical and protocol review required before activation. Slow/Fast uses a local Remote stick-output profile candidate: existing full range at boot; provisional Slow scales signed motor requests by 50% after mixing for both operator-driven paths, not autonomous missions/RTH. Change only with fresh neutral input, confirmed primary manual status and inactive motor reports; reject rather than defer unsafe presses, re-arm through neutral and display the selected manual profile. No new radio command or physical speed guarantee. The ratio and hardware behavior still require owner review/acceptance. Left-stick menu focus must suppress propulsion, support physical OK and neutral handback; touch remains available. Produce front/rear/isometric/internal CAD, measure actual modules, board mounting, grip clearances, antenna keepouts, battery bay, print-bed and assembly tolerances before manufacturing. Concept renders and nominal fit models are not validated CAD.

## 13. Remote UI

LVGL 9.6.0; Bulgarian labels and BG QWERTY virtual keyboard. Main header GPS, link, Boat/Remote battery, operating mode; split map/sonar approximately 50/50 with full-screen modes; mission/RTH state, position/orientation, depth and water temperature. Startup readiness summary with missing/optional states (current design ~2.6 s). Green/amber/red battery indication and warnings.

Settings: Wi-Fi/hotspot, brightness, joystick calibration (four axes min/max/center/dead-zone and live neutral), TANK/STEERING, manual override behavior, navigation, maps and lake manager, sonar palettes/cadence/ping visibility, alerts, diagnostics and firmware maintenance. Four echogram palettes, shallow/deep warnings and range-only footprint; distinguish display preferences from applied hardware gain, noise, sensitivity or ping rate. Missing/stale data is unavailable, not fabricated. Audible alert remains gated until electrical assignment.

## 14. GPS navigation and maps

Boat-centered/boat-up map, optional pan/zoom/recenter, Home, up to 16 named waypoints, routes/mission overlay, distance/bearing, arrival radius and up to eight stored fishing areas/lakes. GPS time synchronized to both controllers from consistent authenticated Boat UTC; use validity checks.

**Offline:** Remote SD RGB565 tiles, coverage index/manifest, provider metadata, bounds, zoom, attribution, creation time, completeness validation. Map Manager staged import, progress, cancellation, failure recovery, lake isolation, missing/corrupt rejection. Desktop area planning (default 1×1 km, configurable), storage estimate, zoom selection: licensed OSM regional PBF → QGIS raster MBTiles → coverage-checked Flytec RGB565 export → staged SD import. No bulk download from public OSM tile servers.

**Online:** OSM standard raster active implementation; Google Maps is a future authorized alternative only. Phone hotspot/reconnect, HTTPS with CA validation and GPS UTC, identifying User-Agent, viewport-only fixed host requests, bounded size/timeouts, PNG dimension validation, PNGdec 1.1.7 PSRAM RGB565 decode, persistent SD cache with CRC, validators/304, Cache-Control/expiry/no-store, cooperative 4 KiB operations and 10% free-space reserve. Cache only validated imagery. AUTO supports per-tile offline fallback during online download/retry and mixed-source attribution; explicit ONLINE/OFFLINE modes. Keep SD and LVGL single-owner; background workers do not touch them. Honor provider policy (including no prefetch/bulk and rate behavior); verify network, cache, source switching, map orientation and memory under real load. Firmware-side offline area download/resume is not established by desktop tools. See [map checkpoint](MAP_CONTINUATION_CHECKPOINT_VER001.md).

## 15. Sonar hardware

**Deferred.** The following hardware and software requirements are retained for the future upgrade. No sonar parts or wiring belong on the active carriers.

Latest candidate is integrated custom TUSS4470 front end with dedicated classic ESP32 on the combined Boat/Sonar carrier; use TI reference circuitry. Separate Open Echo Shield 002 is superseded, retained only for reference/provenance; do not procure it for current design. Lucky D+T wired 718LIC candidate, nominal 200 kHz / 45°, water temperature capability; target 0.5–10 m. Exact probe/monitor, transmit requirements, pulse/ringing, receive levels, angle, shallow-water capability and temperature interface must be verified. Do not claim genuine CHIRP without hardware and measurements; this is a nominal single-frequency candidate. Include transmit drive, AFE/receive conditioning, protected ADC, transducer interface, temperature provision, default-off supply control, UART and sleep/wake. High-energy transmit circuitry must not feed ESP32 directly.

## 16. Sonar pin baseline (all unsigned)

Canonical [Sonar GPIO map](../Sonar/src/sonar_pin_map.h):

| Signal | GPIO |
|---|---:|
| IO1 / IO2 | 25 / 26 |
| OUT3 / OUT4 | 27 / 32 |
| TUSS CS / SPI SCK / MISO / MOSI | 21 / 18 / 19 / 23 |
| VOUT ADC | 34 |
| Temperature ADC placeholder | 35 |
| UART TX / RX | 22 / 17 |
| AFE power enable | 16 |
| RTC wake | 33 |
| Lights driver enable (candidate; unsigned) | 4 |

Sonar22 TX → Boat21 RX; Boat47 TX → Sonar17 RX and candidate GPIO33 wake fanout. Candidate deep-sleep wake 20 ms active-low pulse, 500 ms boot settle, then framed UART command. Verify actual electrical voltage domains, level translation, power/boot behavior and exact DevKit footprint; combined design notes identify a 1.8↔3.3 V interface review requirement. These are not wiring authorization. Keep unsigned nets DNP/disabled until reviewed.

## 17. Sonar firmware and processing

TUSS SPI/register setup, burst generation/synchronization, continuous/DMA ADC, baseline subtraction, amplitude scaling, noise rejection, calibrated timing-to-distance, depth detection, envelope profile, temperature, UART and acknowledged sleep/wake. Current software contract: 5,224 ADC samples per complete capture, 128 peak-preserving amplitude bins, explicit baseline/scale and detector timing/sound-speed calibration, depth detection independent of envelope publication. Reject incomplete data, invalid calibration and reserved zero profile IDs. UART 115200-8N1 with CRC-16 project frames, DBT depth and signed centi-degree Celsius water temperature. The existing gated publisher can send a valid profile without a valid bottom detection. Acquisition/publisher runtime remains disarmed pending measurements; demonstration replay must be explicitly synthetic.

## 18. Sonar radio transport

128 bins, five bins/fragment, 26 fragments/profile, authenticated heartbeat-based receipt matching profile/chunk, 350 ms retry, four total transmissions per fragment, 15 s profile expiry; primary only, subordinate to STOP/control. Verify exact shared codec and receipt fields in Common/source; these values are current baseline not optimized physical performance. Measure airtime, loss recovery, refresh and STOP latency; optimize without compromising safety. Aim for responsive genuine echograms, not just depth packets.

## 19. Sonar visualization

Scrolling intensity echogram, bottom reflection, actual fish echoes where detectable, depth scale, depth, water temperature, full/split display, four palettes, optional echo-candidate alert and circular range/footprint view. Current history 64 profile columns. Fish arches must emerge from real echoes over time, not synthesized depth or arbitrary classification. Single beam cannot resolve azimuth: display range rings and Boat heading, never invented fish bearing. Footprint diameter D=2×depth×tan(beam_angle/2); nominal 45° yields ~0.83, 2.49, 4.14, 8.28 m at 1,3,5,10 m depth respectively. Real beam width remains to be verified.

## 20. Water temperature

Owner wants Lucky D+T water temperature as a digital thermometer value in the existing Sonar→Boat→Remote path. The probe/compatible monitor's source interface is not established: no verified analog sensor type, conductor, voltage, digital pinout, RS-232/RS-485, NMEA or other protocol. Digital centi-degree transport does not establish a digital transducer output. GPIO35 calibrated ADC scaffold is inactive, not a selected sensor driver. Obtain exact probe/monitor documentation or electrically safe measured trace. If analog, identify type, excitation/conditioning and multi-point thermometer calibration; if digital, implement only the documented interface and matching electrical transceiver. Reject invalid/stale data; separate water from atmospheric temperature. See [digital temperature evidence](LUCKY_DT_DIGITAL_TEMPERATURE_R1.md).

## 21. PCB and electrical requirements

Use the [Boat and Remote logic-carrier drafts](PCB_DESIGN/logic_carriers/README.md), their [wiring schedule](PCB_DESIGN/logic_carriers/HARNESS.csv) and [power review](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md). The Boat outline is provisionally 77 × 79 mm. The Remote carrier is 100 × 75 mm behind the display. Verify hull and lid clearance, purchased module revisions, connector orientations, power paths and RF clearances before approving footprints. Both MDD20A and EKM014 power stages remain external. Keep motor and solenoid current off the carriers.

The [combined shield R1](PCB_DESIGN/FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md) and [original carrier requirements](BOAT_REMOTE_MODULE_CARRIER_PCB_REQUIREMENTS_R1.md) remain available for the deferred 38-pin sonar upgrade. Resolve conflicting 14 mm and 30 mm height notes before revisiting that layout.

Provide unique keyed connectors, pin-1/mating views, signal directions and voltage domains, regulated power, fusing/decoupling/grounding, RF/analogue separation, safe default states, debug/test points, mounting and thermal analysis, BOM, schematic/CAD, PCB files, ERC/DRC, assembly and 3D clearance. The nominal fit trial and simulation are not electrical or mechanical acceptance. No fabrication/energizing until signoff.

## 22. Firmware development environment and architecture

VS Code + PlatformIO primary, ESP32 Arduino framework, C++17 where compatible, FreeRTOS, LVGL 9.6.0, SDL2 desktop simulation where applicable, Python map tools, Git/GitHub Actions. Arduino IDE reference only. Separate platformio.ini targets for Boat, Remote and Sonar; common codecs in Common/source; testable HAL/services/pure helpers and bounded state machines. Avoid per-milestone source file proliferation; consolidate only with regression and dependency review. Use exact pinned dependencies, board configurations and compile gates. No unauthorized upload or release.

## 23. Test and acceptance requirements

CI: Boat/Remote target compilation, Sonar host and six disarmed target profiles, portable endpoint tests, authentication/codec/ACK, STOP/session/queue stress, core lifecycle and bench/mock targets, navigation/RTH/battery, joystick and menu arbitration, map coverage/manifest/import cancellation, online cache/fallback policy, Python map planner/exporter, source consistency and packaging. Verify individual executed steps at exact revisions; report older results as older. Physical acceptance: module/pin/voltage audit, current-limited power-up, radio isolation/tail/latency and STOP, sensor calibration, sonar acquisition and actual echogram, SD/cache/online/offline display, joystick neutrality, safe actuator tests and on-water missions. Separate IMPLEMENTED, COMPILED, HOST_TESTED, SIMULATED, PHYSICAL_PASS, BLOCKED and NOT_RUN. No flashing or actuation outside approved gates.

## 24. Baseline status and acceptance boundary

This section is an initial boundary, not a living progress log: use the continuation checkpoint and CI for current status. At the 2026-12-04 reviewed baseline, target/host workflows were passing; Python offline-map suite last known pass 2026-11-29. Online/offline hybrid rendering, joystick menu control, echo framing/retry and synthetic sonar data path are implemented; live sonar, temperature interface, electrical signoff, production radio-worker migration, real maps/SD and physical commissioning remain unaccepted. Exact results and new progress belong in the checkpoint, not repeated here.

Official releases Boat VER014 and Remote VER028 remain frozen; canonical markers Boat/releases/VERSION and Remote/releases/VERSION. No version advance until acceptance criteria are met.

## 25. Required deliverables

Complete three firmware targets; shared protocol contracts; PlatformIO workspace; Bulgarian UI; GPS navigation and mapping tools; electrical pin maps, wiring/power schematics and reviewed PCB sources/manufacturing files; mechanical enclosure CAD and fit/assembly drawings; exact BOM with dated procurement links/prices; host/target tests and CI; diagnostic and commissioning procedures; user manual; revision history, master specification and continuation checkpoint. Prefer reputable Bulgarian electronics shops and Farnell; AliExpress acceptable for suitable parts; avoid OLX/eMAG and unverified/counterfeit sources. Historical quotes and candidates are not purchase approval.

## 26. Permanent maintenance and development rules

**This is the permanent specification: what we are building.** The checkpoint is the chronological record of where we are. Read both at the start of every development session. Check current branch HEAD and CI; implement the smallest coherent improvement, review all three controllers, run relevant tests, record exact commits/CI links and update documentation.

- Change this specification only for new/changed requirements or accepted architecture/hardware decisions, or explicit correction of an inaccurate baseline. Date and explain the change; keep candidates labelled as such.
- Update the continuation checkpoint for implementation progress, results, blockers, next steps and acceptance evidence. Preserve chronological entries; do not replace or truncate history.
- If a change affects both requirements and progress, update both together; record superseded choices in revision history. Keep links from README and checkpoint.
- Do not silently substitute hardware, change safety policy, UI language, protocol, layout or acceptance gates. Ask the owner when a material new choice is required.
- Do not claim physical work, builds, measurements, or releases without evidence. Read-only monitoring must not modify code or docs, package releases or flash devices.
- Before a repository write, inspect the latest branch and preserve concurrent changes. Verify the resulting branch and file contents after commit.

## 27. Definition of completion

Deliver a reproducible, reliable, modular fishing bait boat with GPS missions, redundant communications, independent bait/hook release, software STOP/RTH, Bulgarian handheld touchscreen, online/offline mapping, genuine live sonar echograms, water and atmospheric measurements, and documented/tested firmware for three controllers. Engineering completion includes physical electrical, RF, mechanical and water acceptance, not merely compilation. Another engineer or AI must be able to recreate the system using this specification plus the repository, exact BOM, protocols, wiring, CAD and commissioning instructions.

**Maintenance links:** [continuation checkpoint](CONTINUATION_CHECKPOINT_VER001.md) · [map checkpoint](MAP_CONTINUATION_CHECKPOINT_VER001.md) · [Sonar checkpoint](../Sonar/CONTINUATION.md) · [revision history](../PROJECT_REVISION_AND_UPDATES.md).

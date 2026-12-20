Warning: truncated output (original token count: 50146)
Total output lines: 962

Warning: truncated output (original token count: 50401)
Total output lines: 969

Warning: truncated output (original token count: 50131)
Total output lines: 958

Warning: truncated output (original token count: 106007)
Total output lines: 1807

# Flytec V080 retrofit — chronological continuation checkpoint

Repository: https://github.com/vankatad4-hue/BaitBoat-Update
Active branch: `platformio-unified-r30h20` (parent `hardware-ready-dual-radio-r1`).

## Standing project decisions

Boat ESP32-S3-DevKitC-1-N32R16V, differential brushed motors, MDD20A, EKM014, M100 PRO GNSS/compass, GY-91, INA231, MCP23017. Remote Waveshare ESP32-S3 Touch LCD 4.3, Bulgarian LVGL UI, two joysticks, physical buttons, offline SD maps, 16 waypoints. VS Code + PlatformIO primary, Arduino reference secondary. nRF24L01+ PA/LNA primary, authenticated LoRa backup. Owner-selected software-only failsafe, STOP priority, dual-link loss >10 s RTH, low battery mission abort/RTH. Sonar uses a dedicated classic ESP32 DevKit (owner-confirmed 4 MB / 38 header pins) with a candidate TUSS4470 front end on the combined Boat + Sonar carrier concept; exact DevKit variant and electrical design remain unverified. Production Legacy-only; experimental workers/upload locked. Boat VER014 / Remote VER028 frozen.

**Convention:** oldest-first history, newest continuation at the bottom. Preserve historical wording and evidence, including superseded decisions. Within a date, order by milestone and original follow-up sequence where timestamps are unavailable. Historical "current" or "next" statements are not active instructions. Append future updates at the bottom only.

## Historical development log

Read this file first. It supersedes the earlier Heltec/central-carrier/PCB-era continuation text. Current hardware baseline is R20, superseded by R27 INA231 battery sensing and R29 one-common-3S-load-bus wiring; battery/radio failsafe authority remains R79.

## Current state

- Boat software: local 3S battery monitor, low-battery outbound hold, validated Home diversion, critical STOP and stale-ADC STOP.
- Remote software: Boat battery voltage/estimated-percent indicator, green/yellow/red colors, Bulgarian recharge/RTH/critical STOP warnings and stale/red telemetry mission-preparation block.
- Candidate Boat GPIO/header map and full J1/J3 crosswalk are prepared. **They are not signed** because the ESP32-S3-DevKitC-1-N32R16V board has not been purchased/inspected. Firmware pin-audit flags remain 0 and the selected hardware profile remains uncommissioned.
- The Sonar ESP32's 4 MB flash and 38 header pins are owner-confirmed; exact 32E/32UE/clone revision and antenna geometry remain unknown. Sonar development is frozen. The combined concept is preserved for a future upgrade. Active Boat and Remote logic-carrier drafts require physical verification.
- Boat and Remote remain design/software targets, not physically commissioned. Keep actual motors and solenoids disconnected until dummy-load acceptance.
- Boat VER014 and Remote VER028 remain current version markers. No release bump or physical acceptance is authorized by CI.

## Active authority documents

1. [Boat Hardware Selection R20](../Boat/docs/BOAT_HARDWARE_SELECTION_R20.md) — current BOM and power rails.
2. [Boat GPIO/header map R20](../Boat/docs/BOAT_GPIO_HEADER_MAP_R20.md) — candidate J1/J3 pins, module wiring and reserved signals.
3. [R20 GPIO resource crosswalk](../Boat/docs/BOAT_R20_GPIO_RESOURCE_CROSSWALK.csv) — all 44 header positions.
4. [Boat R79 low-battery failsafe](../Boat/docs/BOAT_R79_LOW_BATTERY_FAILSAFE.md) — thresholds and mission behavior.
5. [Boat R79 battery/radio-loss dummy-load procedure](../Boat/docs/BOAT_R79_LOW_BATTERY_BENCH_TEST.md).
6. [Boat master status](../Boat/docs/PROJECT_MASTER_STATUS.md) and [Remote master status](../Remote/docs/PROJECT_MASTER_STATUS.md).
7. [Project progress review](PROJECT_PROGRESS_REVIEW_R1.md).
8. [Historical archive index](archive/2026-11-22/README.md).
9. [Current project authority index](PROJECT_AUTHORITY_INDEX.md) — consolidated status and the current source of truth for hardware, software, map, sonar and PCB decisions.

## Selected hardware

### Boat

- ESP32-S3-DevKitC-1-N32R16V.
- HGLRC M100 PRO GNSS with integrated QMC5883L compass.
- GY-91 (MPU-9250 + BMP280).
- nRF24L01+ PA/LNA primary radio; EBYTE E22-900T22S backup radio.
- MCP23017 I/O expander, candidate address 0x27.
- **Ardboard INA231 product 1491**, I²C 0x40 candidate, for protected voltage-only BUS sensing; ADS1115 retired.
- Cytron MDD20A dual motor driver; EKM014 four-channel release driver.
- 3S4P 18650 pack, 11.1V nominal, ~10Ah, 20A BMS.

### Boat power allocation

- DCDC6-16-TO5 5V/2A main rail: ESP32-S3 DevKitC-1, M100 PRO and E22-900T22S VCC. E22 UART/M0/M1/AUX logic is 3.3V TTL; do not power its VCC from the 3.3V D24V10F3 rail if rated RF output power is required.
- TSR 2-2450 5V: EKM014 VL logic only.
- D24V10F3 #1 3.3V: nRF24 PA/LNA.
- D24V10F3 #2 3.3V: GY-91, INA231 and MCP23017.
- **ONE common protected 3S battery bus** feeds both MDD20A VM and EKM014 VH in parallel; wire/fuse/physical safe-STOP acceptance NOT RUN. No separately switched motor or coil power domain.
- Do not parallel regulator outputs. Measure current, ripple and temperature before commissioning.

### Remote

- Waveshare ESP32-S3-Touch-LCD-4.3 Standard, 800×480, LVGL 9.6.
- nRF24L01+ PA/LNA primary and E22 backup radio.
- 1S4P 18650 pack, two joysticks, 16 physical button positions, USB-C.
- SD-backed offline maps and up to 16 waypoints; Bulgarian UI.
- Sonar model remains unselected/deferred.

Current PCB work is a **schematic-stage combined Boat + Sonar carrier concept** plus a separate Remote carrier concept; it is not fabrication-ready and has no electrical schematic/ERC/routed-board validation. See the [project authority index](PROJECT_AUTHORITY_INDEX.md) and [combined shield design](PCB_DESIGN/FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md). Historical Heltec/SX1262 and earlier carrier proposals remain archived or explicitly superseded.

## R79 low-battery policy

The Boat makes the decision locally; neither radio is required.

| Pack voltage | State/action |
|---|---|
| Above 11.4V | Green |
| 10.8–11.4V | Yellow; recharge recommended |
| At or below 10.8V | Red; hold outbound mission movement |
| At or below 10.8V for 3 seconds | Request validated Home diversion for an active mission |
| At or below 10.2V for 1 second | Critical STOP |
| At or below 9.9V | Immediate critical STOP |
| ADC sample stale/invalid for >1 second | Fail-closed STOP |

- Low-battery RTH aborts the outbound target and remaining release sequence.
- If a release pulse is active, deenergize it and wait for a newer physical release-idle/current-zero feedback sample before Home diversion. If the feedback is unavailable or fails, remain STOP.
- RTH requires matching CRC-valid Boat NVS Home, fresh GNSS/heading/geofence, battery above critical and valid local STOP/release interlocks.
- During RTH all four solenoid outputs remain OFF. Critical STOP overrides RTH and stops all outputs.
- If no autonomous mission is active, warn and leave manual return to the operator; do not synthesize a mission.
- Remote indicator: green above 50%, yellow 21–50%, red at 20% or lower/Boat low flag; stale data is grey/unavailable. Critical battery has a separate `КРИТ. БАТ. — STOP` warning. New mission preparation is blocked on stale/red/critical telemetry.
- Status bit 5 indicates low-battery/RTH; bit 7 indicates critical STOP.

Voltage percentage is an estimate from a generic 3S Li-ion curve, not coulomb counting. Calibrate the R27 selected INA231 BUS-only module against a DMM and validate thresholds under load and temperature; R21 ADS1115 divider is historical.

## R78 radio-loss policy retained

- Either authenticated radio fresh: existing link authority rules.
- Both radios stale: immediate STOP of manual motor and all solenoid outputs.
- At 10 seconds from the last accepted authenticated frame: RTH only if active eligible mission, matching CRC-valid Boat NVS Home, valid navigation and local safety gates.
- Detached RTH permits only local Home navigation; all release outputs remain OFF.
- Recovery before threshold can resume the held eligible mission after authentication/neutral qualification. Recovery after RTH begins does not resume the old outbound route.

## R20 candidate GPIO/header map — prepared, sign-off pending

The candidate map is in [BOAT_GPIO_HEADER_MAP_R20.md](../Boat/docs/BOAT_GPIO_HEADER_MAP_R20.md) and the complete J1/J3 crosswalk CSV.

| Function | Candidate |
|---|---|
| M100 PRO UART | GPIO4 TX / GPIO5 RX |
| Shared I²C | GPIO7 SCL / GPIO8 SDA |
| nRF24 SPI | GPIO9 CSN, GPIO10 CE, GPIO11 MOSI, GPIO12 SCK, GPIO13 MISO, GPIO21 IRQ |
| E22 UART/control | GPIO17 TX, GPIO18 RX, GPIO15 M0, GPIO16 M1, GPIO14 AUX, GPIO6 NRST |
| MDD20A PWM | GPIO39 PWM1, GPIO40 PWM2 |
| MDD20A DIR | MCP23017 0x27 GPB0/GPB1 |
| EKM014 IN1–IN4 | MCP23017 0x27 GPA0–GPA3 |

The GPIO map reserves boot straps, USB, UART0, N32R16V memory pins and revision-dependent RGB LED pins. Candidate macros are in `boat_radio_hw_config.h`; `BOAT_NRF_PIN_AUDIT_SIGNED=0`, `BOAT_E22_UART_PIN_AUDIT_SIGNED=0`, and `trackerLocalProfile.pinAuditSigned=false`. Do not enable hardware profiles until the exact board revision and purchased module pinouts are inspected.

### Important unresolved physical safety gate

The current `BoatPhysicalDriverAdapter` refuses to initialize unless the independent STOP/watchdog contacts, motor/coil isolator feedback, independent EKM014 pulse-limiter ready signal and physical coil-current-zero feedback are commissioned. The current R20 BOM does not yet select all hardware that provides those signals. MCP23017 GPIO readback is not coil-current feedback. Do not bypass this gate. Determine whether the original Flytec board's safety contacts/feedback can be reused; otherwise a separate hardware decision is required before actual motor/solenoid outputs can be enabled.

## Next engineering steps

1. Purchase/inspect the exact ESP32-S3-DevKitC-1-N32R16V revision; verify J1/J3 numbering and sign the candidate GPIO map.
2. Verify exact E22-900T22S suffix/pad layout and use a premade carrier; verify M100 PRO connector pin labels and MCP23017 address straps.
3. Perform the [R21 150kΩ/33kΩ ADC/power-sequencing procedure](../Boat/docs/BOAT_R21_BATTERY_ADC_COMMISSIONING.md) and enter real measurements in the [R21 worksheet](../Boat/docs/BOAT_R21_ADC_CALIBRATION_WORKSHEET.csv); leave the sensor profile uncommissioned until all checks pass.
4. Measure the DCDC6 5V, TSR 2-2450 and both D24V10F3 rails under simultaneous ESP32 boot, GNSS acquisition and nRF24/E22 transmission.
5. Measure both 550 motor startup/stall current and each solenoid pulse current; calculate fuses, wires and connectors against the 20A BMS.
6. Resolve physical STOP/watchdog/isolator/pulse-limiter/current-zero feedback. Until then the Boat physical driver remains intentionally uncommissioned.
7. Run R79 battery and R78 radio-loss dummy-load tests, then MDD20A and EKM014 dummy-load tests.
8. Only after all bench gates pass, connect real motors/solenoids and perform controlled water acceptance.
9. Sonar remains deferred until model selection.

## Latest R79 code and CI verification update (2026-11-22)

- The battery monitor now checks **raw** 3S pack voltage for an immediate critical event before smoothing; a 12.6V → 9.8V sudden collapse is covered by a regression test.
- The Boat actuator supervisor now **deenergizes an active hopper/hook release immediately** when a running mission hits low battery, without permanently blocking Home diversion. It verifies a newer physical release-idle/current-zero sample before releasing the RTH gate; after 500ms without confirmation it latches STOP.
- The Remote red warning explicitly instructs `ЗАРЕДИ/СМЕНИ` (recharge/replace), and appends RTH **only after** the Boat reports return-to-home mode. Critical voltage displays a distinct STOP warning.
- Boat portable host tests passed with this interrupted-release fix (GitHub Actions run 45012211843). Remote portable host tests passed with the enhanced warning (run 45012139922). Both target builds require a final result check after their latest edits; neither target compile constitutes physical acceptance.
- The E22-900T22S 5V rail is the **selected typical-voltage design**, not the only voltage the manufacturer permits. Keep the 5V main regulator current/ripple check and 3.3V TTL signal limits.

## Safety boundary

R78/R79 watchdogs are software on the Boat ESP32-S3. ADS1115 is a measurement module, not an independent cutoff. Software cannot protect against MCU lockup, MCU power loss or a failed power transistor. Physical STOP, wiring protection and actual feedback must be validated separately.

No release version increment until target builds, host tests, physical commissioning and acceptance records are complete.

## R21 checkpoint — battery ADC full-charge correction

- The old R20 100kΩ/33kΩ pack divider could produce 3.126V on ADS1115 AIN0 at a healthy full-charge 12.6V pack, while `carrierBatteryMv()` rejects ADC inputs greater than 3.0V. **Do not build the old divider.**
- R21 candidate: **150kΩ top from switched/protected pack sense feed, 33kΩ bottom, 100nF filter**; ratio 5.54545. Nominal AIN0 at 12.6V is 2.272V. Firmware example uses shared `BOAT_BATTERY_DIVIDER_RATIO` and remains `commissioned=false`.
- TI input limit relative to ADC VDD remains mandatory even during power-up/down. Same master switch is not enough to prove safe sequencing. Check for ADC back-powering with a scope before sensor commissioning.
- Software now fails closed **on the first invalid ADC sample**, in addition to aging out a formerly good sample after 1000ms.
- [R21 low-voltage commissioning](../Boat/docs/BOAT_R21_BATTERY_ADC_COMMISSIONING.md) and [blank test record](../Boat/docs/BOAT_R21_ADC_CALIBRATION_WORKSHEET.csv) are ready. R21 Boat host and ESP32-S3 **non-actuating diagnostic** compile passed on commit `bd4199585dbd0ec48b3c745aa8b35612aa78e8f4` (CI #45013257861 and #45013257742). No physical measurements have been performed. Remote host and Waveshare target compilation passed on commit `12c5cfd0b29ab641b0acc184e6160335efc6b0b3`.
- **Next gate:** purchase/inspect actual board revisions, make DMM/scope recordings for voltage and rail sequencing, verify I²C bus address, then proceed to dummy-load-only tests. Physical STOP/watchdog/current-zero feedback remains unresolved. Boat VER014 / Remote VER028 unchanged.

## R22 continuation — isolated ADS1115 bench firmware (2026-11-22)

**Committed:** independent sensor-only [R22 ADS1115 serial bench](../Boat/hardware_test/ADS1115_Battery_Bench/ADS1115_Battery_Bench.ino) with default-off audited GPIO gate; private local config example, read-only raw-to-mV decoder, portable host tests, source isolation verification, and a separate target compile stage. It does **not** import Boat mission/radio/actuator code or authorize motor, solenoid or RTH operation. No physical ADC readings have been performed.

- [R22 sensor-only hardware bring-up](../Boat/docs/BOAT_R22_ADS1115_SENSOR_ONLY_BRINGUP.md)
- [R21 uncommissioned 150kΩ / 33kΩ divider design](../Boat/docs/BOAT_R21_BATTERY_ADC_COMMISSIONING.md)
- [Blank voltage/DMM/oscilloscope record](../Boat/docs/BOAT_R21_ADC_CALIBRATION_WORKSHEET.csv)
- Boat host CI passed on `97b6a54e9562c4c2fd683bb399847d946930a61e`; [run #45021864048](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45021864048).
- Main Boat and separate locked R22 bench ESP32-S3 target compilation passed on `94750bb58ea5bbb9a501a82f4a78d03cd4824138`; [run #45021889338](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45021889338).
- The first host run immediately after adding the new CI check was transiently failing because its checker file had not yet been committed; the later complete R22 host run is passing.

**Next physical gate:** purchase/inspect the exact DevKitC-1-N32R16V revision and ADS1115 carrier; verify 3.3V regulator and pullups, GPIO header, sensor ground, divider 150k/33k, and AIN0 versus VDD through power-up/down with a scope. Record DMM and serial raw ADC codes at 9.0–12.6V into the blank R21 sheet. Only then privately enable I²C bench reads. No motor/solenoid supply connected; independent STOP/watchdog/coil current-zero physical hardware remains uncommissioned. Versions Boat VER014 / Remote VER028 remain unchanged.

## R23 continuation — GPIO assignment, vendor interfaces, harnesses (2026-11-22)

**Current status:** R23 module wiring DESIGN COMPLETE (18 ESP32-S3 GPIO candidates, 64 connection-matrix nets); physical hardware UNPURCHASED/UNCOMMISSIONED; Boat VER014 and Remote VER028 unchanged. **Use [R23 wiring guide](../Boat/docs/BOAT_R23_GPIO_PINOUT_AND_HARNESSES.md) and [R23 64-net CSV](../Boat/docs/BOAT_R23_MODULE_CONNECTION_MATRIX.csv) for proposed module harness wiring; use [R20 hardware selection](../Boat/docs/BOAT_HARDWARE_SELECTION_R20.md) for selected parts and [R21/R22](../Boat/docs/BOAT_R22_ADS1115_SENSOR_ONLY_BRINGUP.md) for isolated ADC bench work.**

- **Espressif J1/J3 documented header positions match:** M100 UART GPIO4 TX/J1-4 and GPIO5 RX/J1-5; shared I²C GPIO7 SCL/J1-7 GPIO8 SDA/J1-12; nRF CSN9, CE10, MOSI11, SCK12, MISO13, IRQ21; E22 NRST6, AUX14, M0 15, M1 16, TX17, RX18; MDD20A PWM1 GPIO39/J3-9 and PWM2 GPIO40/J3-8. MCP23017 GPB0/1→MDD DIR1/2, GPA0–3→EKM014 IN1–IN4. GPIO47/48 are 1.8V and unused; 35–37 reserved memory; 39/40 repurposed JTAG; GPIO1/2/41/42 reserved safety **NO WIRE**.
- **Verified vendor interfaces:** EBYTE E22-900T22S exact 26-pad UART mapping, supply 5V main but 3.3V-control; Cytron MDD20A 3.3V PWM/DIR; Electrokit EKM014 input 3.3V with logic VL 5V and separate solenoid VH≥VL; Waveshare MCP23017 A0/A1/A2 jumpers *open/high* give 0x27.
- **Physical holds:** M100 PRO 5V-powered UART TX and I²C pull-up voltages/SH1.0 pin order, E22 TXD/AUX output high at 5V, actual nRF24 PA 2×4 header, I²C pull-ups, MCP address jumpers, independent STOP/watchdog/pulse limiter/current-zero feedback and protected motor/EKM VH high-current wiring.
- **Power register corrected:** two Pololu D24V10F3 3.3V regulators #1 nRF24 and #2 GY91+ADS1115+MCP23017, E22 on 5V DCDC6-16-TO5, EKM014 VL on 5V TSR 2-2450; Ardboard nRF socket **optional zero quantity** rather than an approved voltage converter.
- **Source/tests:** `Boat/source/boat_r23_gpio_connection_contract.h`, `Boat/tests/boat_r23_gpio_contract_test.cpp` and `Boat/tools/verify_gpio_connections_r23.py`; R23 host workflow was successful on commit `a5654ff009b94277a94cac938323900720adb647`, GitHub Actions [#45032793828](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45032793828). Updated R68/R68A historical test expectations now enforce the current R23 procurement rail roles without asserting old E22/Ardboard power as active. No target output commissioning.
- **Next next action:** physical module purchase/identity and connector photos; sign actual J1/J3 positions; measure isolated 5V-powered M100 TX/SDA/SCL and E22 TXD/AUX; scan I²C modules one-at-a-time; confirm both Pololu and both 5V supplies, ADC sense 150k/33k, and physical shutdown sequencing using a current-limited source; then define approved keyed harness cable cavity maps and separately resolve independent hardware safety. **Do not energize MDD20A motor power or EKM014 VH**.

Sonar remains deferred. All GPIO/RF/safety flags must remain zero/false until physical acceptance evidence exists.

### R23 physical pin/sign-off worksheet

[BOAT_R23_GPIO_AND_LEVEL_SIGNOFF.csv](../Boat/docs/BOAT_R23_GPIO_AND_LEVEL_SIGNOFF.csv) holds the 18 GPIO continuity/logic-level checks plus 14 module/power/safety checks (all **NOT_RUN**). Use it after purchasing parts; do not mark the design as electrically verified before recording actual measurements. Source and CI remain fail-closed.

## R24 continuation — boot/reset and MCP23017 joint disabled audit (2026-11-22)

**Current software deliverable:** [R24 module-only boot/reset safety review](../Boat/docs/BOAT_R24_BOOT_RESET_OUTPUT_SAFETY.md), [read-only combined register checker](https://github.com/vankatad4-hue/BaitBoat-Update/blob/e7eaa3ba7854d10c30ffafc683e2cb594c2528f9/Boat/source/mcp23017_joint_boot_audit_r24.h), [R24 host regression](../Boat/tests/boat_r24_mcp_joint_boot_test.cpp), and a Boat portable-host CI step. The new helper validates both MCP23017 banks: IOCON=0, IODIRA=0xF0, IODIRB=0xFC, selected OLAT and GPIO bits all LOW. It composes existing low-latch-first initializers, with best-effort OFF on failure. It is **not integrated into an output-authorizing HAL** and must never be used as a physical safety gate.

**Vendor evidence:** EKM014 manufacturer documents 120kΩ pull-downs on the four active-high IN pins, helpful for an undriven input but **not independent safety**. Microchip MCP23017 POR returns pins to inputs; after a reset the joint output-enabled diagnostic audit becomes false. Cytron MDD20A includes manual on-board test buttons and has no power-reversal protection. No startup PWM, rail timing or coil-output voltage has been measured.

**Unresolved blocker unchanged:** independently rated physical STOP/watchdog/load isolation/coil-current-zero and bounded one-hot pulse protection are not yet selected, wired or accepted. An I²C/OLAT readback cannot replace them. The complete R23 32-item electrical signoff remains **NOT_RUN**. Keep both 3S high-current paths physically disconnected, existing pin audit flags 0/false, Boat VER014 and Remote VER028 unchanged. R24 CI regression is configured; its outcome must be checked from the workflow run rather than assumed.

**Next engineering gate:** obtain the exact DevKitC-1, Waveshare, EKM014 and MDD20A module revisions; photograph manufacturer silks/connectors, then measure idle EKM IN1–4 and MDD PWM/DIR boot/reset behavior on logic-only current-limited supply. Verify M100/E22 output-high levels and R21 ADS1115 power sequencing. Do not commission actual actuator power without separately validated electrical safety equipment.

## R25 continuation — unpowered ADC and isolated logic-rail acceptance (2026-11-22)

**Committed R25:** [power/logic bench acceptance plan](../Boat/docs/BOAT_R25_POWER_LEVEL_PREFLIGHT.md), [28-gate unsigned electrical evidence CSV](../Boat/docs/BOAT_R25_POWER_LEVEL_EVIDENCE.csv), [fail-closed physical-evidence checker](../Boat/tools/verify_r25_preflight.py), [synthetic host regressions](../Boat/tests/test_r25_preflight.py), and Boat host CI gate. Local equivalent checker and **13** simulated regression scenarios passed before push; the new GitHub CI run result has not been independently confirmed yet.

**Critical new STOP/HOLD:** R21's 150kΩ/33kΩ ADC divider is a valid nominal ratio at *powered* 3.3V, but it does not guarantee ADS1115 AIN0 remains within its **VDD-relative** input limit during power-up/down. At 12.6V pack the unloaded divider node is ~2.272V, whereas an unpowered ADC requires no input > VDD+0.3V. Until a manufacturer-compliant sequencing/protection path has been engineered for the actual breakout, **keep the 3S sense input disconnected**. Do not subject the ADC to known over-limit conditions in a proposed test. A common master switch alone is insufficient proof.

**R25 test coverage:** manufacturer PCB/signal cavity identity, four selected logic supply rails, isolated M100/E22 logic HIGH levels, 3.3V I²C pull-ups, ADC power-up/down AIN0−VDD timing, two MDD PWM startup pins, four EKM014 startup inputs, motor/solenoid supply isolation and unresolved independent STOP/watchdog/coil-zero/pulse-limit hardware. The evidence table remains **all 28 NOT_RUN** and the R23 physical sheet **all 32 NOT_RUN**. GitHub CI is designed to PASS only when the repository does **not** claim physical sign-off; successful CI is not physical acceptance.

No active regulator, radio, pin, motor or solenoid selection changed. No custom PCB, additional module, high-current connection, signed firmware flag or release version bump. **Boat VER014 / Remote VER028**, sonar deferred. **Next:** physical exact-module purchase/revision identification, safe isolated 5V/3.3V rail measurement, M100/E22 logic-level review, then solve ADS1115 power sequencing and independent safety hardware before any dummy-load acceptance. Real motor/coil leads must remain disconnected.

## R26 continuation — ADS1115 hold and INA226 alternative (2026-11-22)

**Engineering finding:** TI's INA226 Rev C datasheet (§6.3.1) explicitly permits bus voltage to be present when VS supply is off. The dedicated VBUS pin measures 0–36V with 1.25mV/LSB, compared with R21 ADS1115 whose AIN0 is **not** approved for battery-divider voltage during VDD-off. INA226 would be a manufacturer-designed solution to the specific sequencing hazard **if** a reputable factory-built module with validated exposed VBUS and safe I²C pull-ups is selected. Do not confuse the dedicated chip pin with arbitrary preinstalled shunt terminal routing. [R26 manufacturer-backed candidate review](../Boat/docs/BOAT_R26_INA226_VOLTAGE_ONLY_REVIEW.md) and [15-row unsigned selection worksheet](../Boat/docs/BOAT_R26_CANDIDATE_SIGNOFF.csv).

**Code:** added `Boat/source/ina226_voltage_candidate_r26.h` (host-only INA226 0x02 1.25mV/LSB, FE=0x5449 and FF=0x2260/0x2261 validation, conversion-newness, stale/invalid checks) with `INA226_HARDWARE_SELECTED=false` permanently locking the candidate out of actual Boat usage. Added `Boat/tests/ina226_candidate_voltage_r26_test.cpp` for calculated 3S thresholds and R79 battery policy compatibility, plus a CI step. Local C++11 candidate test also passed with a local copy of the reviewed R79 battery-policy header; GitHub Actions verification against the exact branch remains pending. No production sensor port, GPIO or actuator driver was modified.

**Hardware choice is NOT changed:** ADS1115 0x48 with R21 150kΩ/33kΩ remains on the selected R20 list, but the pack-sense lead must stay disconnected until its sequencing problem is resolved or the owner explicitly approves an exact INA226 preassembled replacement. INA226 nominal address 0x40 is a candidate needing A0/A1 inspection, not a signed bus address. TI specifies that INA226 SCL may not exceed VS+0.3V; VS-off I²C sequencing still requires real verification. Never route 20A BMS current through the shunt on an off-the-shelf INA226 module.

**Sourcing leads only:** TI INA226EVM appears in Comet/RS Bulgaria's catalog, with zero Comet local stock observed; HESTORE INA226-M exists as an EU listing, but the module's VBUS/shunt trace and delivery have not been approved. Neither is a purchase authorization. 15 R26 candidate physical signoffs, 28 R25 and 32 R23 physical measurements remain **NOT_RUN**. Independent DC STOP/watchdog/coil-zero/one-hot pulse limiter remains unresolved. No new hardware, custom PCB, signed GPIO, actual I²C/ADC measurement, motor/solenoid energizing, release or sonar integration. **Boat VER014 / Remote VER028 unchanged.**

**Next:** review/approve exact assembled INA226 board or a manufacturer-compliant ADS1115 sense-isolation solution, verify module pin/supply topology, then low-current bench evidence. Resolve independent physical power/STOP feedback before any MDD20A/EKM014 high-current commissioning.

## R27 continuation — Ardboard INA231 voltage-only module confirmed (2026-11-22)

**OWNER-AUTHORIZED SELECTED MODULE:** Ardboard Bulgaria [INA231 I²C monitoring module product **1491**](https://www.ardboard.com/index.php?route=product/product&product_id=578), listing €5.50 VAT included and 9 available at review. **Selected for Boat battery voltage-only sensing** instead of ADS1115 R20/R21 and INA226 R26. **No purchase, electrical inspection or physical commissioning performed.** Manufacturer TI INA231 Rev D permits bus voltage independent of VS while off (0–28V), 3.3V logic supply within 2.7–5.5V and 1.25mV/LSB at BUS register 0x02. Exact board identity, BUS connection and address 0x40 remain physical acceptance gates. See [R27 selected module/wiring plan](../Boat/docs/BOAT_R27_INA231_SELECTED_VOLTAGE_ONLY.md) and [R27 all-NOT_RUN 21-point worksheet](../Boat/docs/BOAT_R27_INA231_ACCEPTANCE.csv).

**Critical constraint:** Ardboard module contains **0.1Ω R100 shunt**. NEVER put full 20A battery, MDD20A or EKM014 current through it (40W at 20A; ±81.92mV ADC shunt range is only ±0.819A). Connect only protected low-current voltage-sense lead to separate BUS pad once manufacturer module/trace is physically checked, sensor-ground and Pololu D24V10F3 #2 3.3V, SDA GPIO8/SCL GPIO7, I²C 0x40 only if address straps physically verify. Do not infer header pad order from stock images. ALE not an independent safety cutoff. No additional PCB selected.

**Source update:** `Boat/source/ina231_voltage_contract_r27.h` and `Boat/tests/ina231_voltage_contract_r27_test.cpp` implement pure 1.25mV decoder, explicit config 0x4126 BUS-only continuous, synthetic R79 threshold tests and permanent `INA231_PHYSICAL_COMMISSIONED=false` gate. Unlike INA226, TI's INA231 Rev D documented register map **does not establish FE/FF manufacturer/die ID**, so these are NOT used as an authenticity test. `TrackerSensorPort::pollAdc` now fails closed and does not operate the legacy ADS1115 while INA231 is selected. The physical INA231 I²C backend is **not integrated or commissioned**; until real hardware acceptance Boat battery telemetry remains invalid/unavailable, which intentionally forbids real propulsion. R68/R68A tests and procurement sensor-rail labels updated to INA231; Boat CI regression added, exact GitHub Actions outcome not yet verified. **Boat VER014 / Remote VER028 unchanged**; no live motors/solenoids, no physical tests or sonar integration.

**NEXT:** physically obtain Ardboard #1491; photograph PCB and confirm VBUS/shunt separation, safe 3.3V I²C pullups/voltage, exact address, protected low-current sense wiring and DMM against 9.0–12.6V; implement the isolated INA231 acquisition HAL only after safety review and provide independent STOP/watchdog/coil-current-zero/pulse-limit hardware before any actuator authorization.

### R27 replacement wiring matrix and consistency follow-up

Added [10-net R27 INA231 battery harness override](../Boat/docs/BOAT_R27_INA231_HARNESS_OVERRIDE.csv) to supersede historic R23 `H03_ADS` without rewriting the original 64-net audit evidence; all 10 candidate connections are unwired or explicitly NC. The [R27 static check](../Boat/tools/verify_r27_battery_selection.py) is included in Boat CI, asserting purchase selection, old ADS fail-closed polling, shunt exclusion, 3.3V/I²C candidate pins and 21 NOT_RUN physical acceptance records. CI outcome is not independently confirmed. No active motor/solenoid wiring has changed.

## R28 continuation — INA231 triggered acquisition integrated but electrically locked (2026-11-22)

**Scope:** Continued software integration with the already-selected premade Boat modules, focusing on INA231 voltage acquisition and simulated fault testing without touching motor/coil power. Added [R28 logic-only integration and fault report](../Boat/docs/BOAT_R28_INA231_LOGIC_SIMULATION.md), `Boat/source/ina231_acquisition_r28.h`, `Boat/source/ina231_arduino_wire_r28.h`, `Boat/tests/ina231_acquisition_faults_r28_test.cpp`, `Boat/tests/ina231_wire_r28_test.cpp`, `Boat/tests/r28_stubs/Wire.h`, and static lock verifier `Boat/tools/verify_r28_prototype_gate.py`. Both portable C++11 test executables compiled and passed **locally** using a local copy of reviewed headers, with `-Wall -Wextra -Wpedantic -Werror`. GitHub Boat workflow has a new test step, but the exact-source Actions result must still be independently checked before claiming a green CI run.

**Design improvement versus R27:** INA231 bus-only *triggered* mode `0x4122` (MODE=010) is used for each new sample, rather than merely reading the R27 continuous-mode `0x4126` register. R28 waits at least 2ms and checks mask register 0x06 CVRF bit 3, overflow bit 2, new BUS register 0x02, big-endian 1.25mV/LSB, range 9000–13000 mV and a hard 40ms conversion timeout. A cached register cannot refresh the time stamp; failed I²C, config mismatch, overrange and old samples fail closed. The existing R79 battery monitor is used in host simulation to confirm immediate critical STOP behavior at 9.9V, without claiming live sensors or actuators.

**Integration:** `TrackerSensorPort` now includes INA231 acquisition source and TwoWire adapter, and can propagate real sample voltage/age only after all three independent checks: global `INA231_PHYSICAL_COMMISSIONED`, local `pinAuditSigned`, and both `ina231BoardAndWiringSigned` and `ina231DmmCalibrationSigned`. All are explicitly **false** in the current project. The R27 old ADS1115 code remains inactive; Boat battery telemetry is **invalid/unavailable**, and the Boat physical output driver still requires separately commissioned independent hardware cutoff/feedback. No hardware selected/purchased/energized or release flags set.

**Verification boundary:** R27 INA231 21, R25 power 28 and R23 GPIO 32 physical acceptance checks all remain `NOT_RUN`; the R100 shunt cannot be placed in the 20A load path, and actual INA231 BUS/I²C pinout needs board inspection. Remote displays missing Boat battery as unavailable, never a guessed percentage. **Versions frozen: Boat VER014, Remote VER028.** Sonar deferred; independent rated STOP/watchdog/current-zero/one-hot-coil pulse limiter still required before actuator power.

**Next:** verify target compilation of the updated Boat sensor port and the GitHub workflow's R28 job; correct any build issues, then extend non-actuating radio+sensor+stop scenario tests and detailed physical bench steps. Actual motor, solenoid, telemetry, RF range and water acceptance remain pending.

## R29 continuation — user-selected common 3S motor/solenoid bus (2026-11-22)

**Explicit owner decision:** one common high-current 3S4P pack/distribution bus for BOTH Cytron MDD20A `VM` and Electrokit EKM014 `VH`; **NO** physically separate motor-vs-solenoid battery, isolation domain, independently switched actuator supply or custom PCB. The EKM014 VL 5V regulator and other 5V/3.3V **logic** regulators stay selected, powered from the same 3S battery. The power-path choice does NOT establish a real cutoff or prevent a driver stuck ON. Updated authority: [R29 shared bus / integrated faults](../Boat/docs/BOAT_R29_SHARED_BUS_FAULT_SIMULATION.md) and [eight unconnected common-bus nets](../Boat/docs/BOAT_R29_SHARED_3S_BUS_CONNECTIONS.csv), superseding only the R23 separately gated motor/coil `VM/VH` power paths. Other 18 GPIO candidates, sensor/radio harness and regulator selection remain.

**R29 software:** added `Boat/source/boat_r29_shared_bus_contract.h` (single 3S pack; `SEPARATE_MOTOR_SOLENOID_POWER=false`, `SHARED_BUS_PHYSICALLY_ACCEPTED=false`, pure software motor-vs-one-coil exclusivity, synthetic 20A BMS current budget screening). `BoatPhysicalDriverAdapter::apply` now rejects combined motor plus coil commands *before* any HAL callback; independent physical hardware remains uncommissioned and no output enabling was added. `Boat/tests/boat_r29_shared_bus_integration_test.cpp` combines actual R78 radio watchdog/timed RTH, R79 battery monitor, BoatActuatorSupervisor and R28 INA231 synthetic I²C sensor, exercising full link loss immediate STOP, backup-only nonmanual, 10-second conditional Home, stale safety data, invalid navigation, low voltage, critical STOP, invalid ADC, invalid merged load, coil/motor exclusivity and permanent hardware gate. Boat Actions CI compiles that test and runs `Boat/tools/verify_r29_shared_bus.py` to assert no shared bus wires actually connected and all 81 R23/R25/R27 physical checks NOT_RUN. **New CI result still requires independent verification**, no physical RF/I²C/actuator pass claimed.

**Current blockers, precisely stated:** all high-current conductor sizes, common input fuse, pack/BMS stall capability, motor and 6A coil pulsing current, ground return topology and startup transients still unmeasured; a 20A BMS is NOT an evaluated safety fuse. Existing physical driver requests distinct independent feedback contacts that are NOT provided by the shared-bus proposal; these remain false/unmet, not fabricated. INA231 remains `INA231_PHYSICAL_COMMISSIONED=false`, so live battery samples and actuator permission remain invalid. Boat VER014 / Remote VER028 frozen; sonar deferred.

**Next:** verify R29 host+target CI, fix build failures, then further non-actuating integration tests. For eventual physical acceptance, a single common DC-rated master disconnection could be evaluated separately if approved, but no new safety part was selected or ordered by R29.

### R29 final cross-module release and BOM consistency

Extended the R29 scenario to cover a manual EKM release pulse, simultaneous second-release denial and both-radio loss **during** a pulse: the software stops/rejects further release and latches STOP. Backup-only radio cannot start a fresh release. Corrected the active purchase register to remove the outdated phrase "VH remains separate 3S pack"; EKM VH and MDD VM are now explicitly fed from a single 3S bus. No real coil, motor, BMS current or independent STOP hardware has been measured. GitHub Actions R29 integrated scenario result remains unverified.

### R29A verified host and ESP32-S3 target results (2026-11-22)

**Observed actual GitHub Actions, not inferred from commits:**
- [Boat host run #45040175603](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45040175603), commit `ae230dd512c8b35195cc6031b6e71e7dffcbce49`: **SUCCESS**. R28 triggered INA231 sensor simulation, R29 integrated 3S shared-bus + radio/battery/mission/actuator sensor fault scenarios, R66 independent-safety review, R68/R68A power tests, R73 integrated compass and R75 regulator suite all passed. This is **host simulation and static audits only**.
- [Boat target compile run #45038989512](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45038989512), last Boat source-relevant commit `b9964105e41a34fa92433c33f2519bb8664677f1`: **SUCCESS**, selected ESP32-S3 DevKitC-1 diagnostic build with no actuating outputs. Firmware 408681/3145728 bytes flash, 21160/327680 global RAM. The historical, locked ADS1115-only bench sketch also compiled 302617 bytes flash / 18432 bytes global RAM. Since `b9964105`, changes relevant to R29 were to **tests, tools and documents**, not Boat source, so the successful target compile covers current executable Boat source.
- Earlier host runs #45039482082 (R29 C++ simulation **PASS**, Python checker FAIL) and #45040073182 (**FAIL**) identified a **checker-schema mistake**: R23 worksheet uses `Test_Status`, not R25/R27 `Status`, and its 14 `MODULE_INTERLOCK` rows intentionally leave `Continuity_Test` blank; the 18 `GPIO_PIN` rows require `NOT_RUN`. Corrected `Boat/tools/verify_r29_shared_bus.py` to accept **only** those documented N/A cells while requiring all R23 power-on, power-off and overall statuses to remain `NOT_RUN`. Fixed by commit `ae230dd5` and verified in successful full host workflow.

**Software verification reached for R29. Physical status unchanged:** R23 32, R25 28 and R27 INA231 21 checks are still entirely `NOT_RUN`; no high-current shared 3S wiring installed, no real sensors/radios tested, no independent physical cutoff/watchdog, no onboard key provisioning or water trial. The current Boat sensor module remains INA231 #1491, not ADS1115, and its physical commissioning is `false`. The one 3S pack powers VM and VH in parallel when eventually accepted, **not separately switched motor/solenoid power domains**. Boat VER014 / Remote VER028 unchanged.

**Next prototype-development priority:** add a non-actuating, source-tested shared-power system scenario that confirms release-rail brownout and battery sampling do not grant propulsion/RTH when sensor freshness or physical safety is invalid. Following that, stage a locked INA231-specific bench sketch only after actual module pin labels and 3.3V levels have been inspected. Do not enable outputs on CI evidence alone.

## R30A — Boat prototype assembly-design handoff and readiness gates (2026-11-22)

**User milestone:** "Complete Boat prototype design, documented and ready for assembly and physical testing." R30A produces a consolidated **engineering handoff** but deliberately does **NOT** claim a complete power-safe/commissioned vehicle while key electrical parts and physical tests remain unresolved.

- New **[R30A Boat assembly handoff](../Boat/docs/BOAT_R30A_PROTOTYPE_ASSEMBLY_HANDOFF.md)** gives current selected hardware, signals, common 3S distribution, regulated logic supplies, staged unpowered/logic-only assembly and clear actuator-energization hold.
- New **[73-row effective assembly netlist](../Boat/docs/BOAT_R30A_EFFECTIVE_ASSEMBLY_NETS.csv)**: **64 UNWIRED_PENDING, 7 NO_WIRE, 2 REFERENCE_ONLY**. Reconciles all **64** historical R23 rows by deleting **7** retired ADS1115/divider wires and **2** superseded VM/VH power feeds, then adds **10** R27 INA231 entries and **8** R29 common-bus entries. R29 INA231 BUS sense and EKM014 VL lines are **reference-only aliases**, not second conductors. Both motors and release solenoids use **one shared 3S4P pack bus**, never independently switched battery feeds.
- New **[24 open acceptance gates](../Boat/docs/BOAT_R30A_READINESS_GATES.csv)**: safety STOP/common DC protection, stuck-driver mitigation, one-hot bounded pulses and current zero, module pin levels, battery/BMS/stall currents, secure RF pairing, physical navigation, full physical application HAL, terminal ratings and waterproofing. **All 24 remain OPEN**, while the previous **32 R23 + 28 R25 + 21 R27 = 81 physical checks** remain NOT_RUN. Nothing physically assembled or measured.
- New **[17-subsystem Boat software integration inventory](../Boat/docs/BOAT_R30A_SOFTWARE_INTEGRATION_MATRIX.csv)** maps every reviewed subsystem to source and exact runtime readiness. **Actual `Flytec_Boat.ino` remains a non-actuating diagnostic**: the full live `BoatPhysicalDriver` is not attached. Source modules and their comments are documented; no misleading assertion that the full production application or source-comment audit is complete.
- New default-locked **[R30A INA231-only Arduino bench diagnostic](../Boat/hardware_test/INA231_Battery_Bench/INA231_Battery_Bench.ino)**, with no radio/actuator interfaces, and added ESP32-S3 target CI stage. `INA231_PHYSICAL_COMMISSIONED=false` plus unsigned local board/pin/DMM flags keep Wire inactive in checked-in firmware. Historic R22 ADS1115 bench remains compiled only as historical compatibility, **not** an active selected battery sensor.
- New `Boat/tools/verify_r30a_assembly_package.py` plus `Boat/tests/test_r30a_assembly_package.py` host CI prevent old ADS, split battery bus, duplicated conductors, R100 shunt-series wiring, altered signoffs, undocumented firmware wiring and missing source references from being labeled assembly authority.
- Updated the Boat README, root README and R23/R20 historical warnings so installers use the effective R30A schedule instead of previous conflicting versions. This is **COTS modules and removable harnesses only**, no custom PCB.
- **Verification:** R30A package host checks in GitHub runs [45042341438](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45042341438) and [45042485790](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45042485790) PASSED; final combined workflow run after latest trigger change must be checked separately. [R30A ESP32-S3 target workflow 45042370480](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45042370480) compiled the INA231-only sketch successfully; final artifact/upload job status must be observed before claiming overall success.
- **Release status:** Boat VER014 / Remote VER028 remain frozen. R30A is ready as a **design review, procurement and unpowered preparation package**, not ready for actuator-power connection, fully operating Boat prototype, dummy-load acceptance or water use. Sonar explicitly deferred.

**Next:** verify final latest-source host and locked-target CI, then close physical component/connector/protection choices using real module receipts and measured evidence. Do not bypass unsigned interlocks to claim completion.

## R30A observed full CI verification — 2026-11-22

- [**Boat host Actions #45042597229**](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45042597229), head `308fafa10a1d506e4ae42179e2c563608a51ae38`: **SUCCESS**. The R29 shared-3S-fault C++17 integration, R30A 73-effective-net/24-gate package validator and its seven hostile-mutation cases, and all downstream Boat host steps completed successfully. The successful R30A package checker confirms **17 software source references**, **64 unwired + 7 NC + 2 aliases**, and **81 physical NOT_RUN** lines; no real wire or safety component was tested.
- [**Boat ESP32-S3 target Actions #45042370480**](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45042370480), head `36b5a8afe7343a744584a62f1e3c2a9441c51c2d`: **SUCCESS**. Compiled diagnostic Boat firmware **408681 bytes program / 21160 bytes global RAM**; historical locked R22 ADS bench **302617 bytes / 18432 bytes**; new **selected locked R30A INA231 bench 302553 bytes / 18440 bytes**. Firmware binaries and build logs uploaded as GitHub Actions artifacts.
- Both runs are **source compilation and document/fault simulation evidence only**. The new INA231-only binary has `INA231_PHYSICAL_COMMISSIONED=false`, does not configure I2C pins in default build, and has no motor/release API. Hardware application still has no `BoatPhysicalDriver` attached.
- This verifies the R30A design handoff package **for unpowered/inspection-only prototype preparation and future supervised logic-only bench**, not for motor/solenoid high-current connection or water use. All 24 R30A physical gates OPEN, old 81 physical checks NOT_RUN. No new regulator, breaker/contactor, BMS or fuse SKU selected and no physical electrical acceptance performed. Boat VER014 / Remote VER028 unchanged.

## R30B — Shared 3S power brownout and local sensor fault closure (2026-11-22)

**Completed in source:** `Boat/source/boat_shared_supply_fault_guard_r30b.h` adds a fail-closed local 3S voltage-freshness/critical evidence check. It is now called directly in `BoatApplicationPort::tick` after R79 battery monitoring, before the radio/mission/actuator decision. Invalid physical electrical health, invalid/implausible INA231 reading, stale/future timestamp or critical pack state sets `sample_.batteryHealthy=false` and triggers the already-existing STOP/disable path. Yellow/red battery alone does not create an RTH mission: the authenticated mission/Home/navigation gates remain authoritative.

**Host tests:** [run 45043402159](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45043402159) **SUCCESS**; C++17 R30B battery/dual-radio/conditional-Home/freeze-gate test and source lock audit passed, together with R29/R30A regressions. Follow-on run [45043490071](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45043490071) also passed after correcting an obsolete ADS1115 comment in the physical driver to INA231. Full [R30B fault test report](../Boat/docs/BOAT_R30B_SHARED_SUPPLY_FAULT_SIMULATION.md).

**ESP32-S3 target compile:** latest target build is tracked separately in GitHub Actions; earlier compile runs for the latest code were cancelled by subsequent source changes. Verify final completed run/conclusion before calling the target update PASS. These are non-actuating Boat diagnostics, not commissioned operating firmware.

**No hardware authority change:** single shared 3S4P battery pack powers MDD20A VM and EKM014 VH in parallel when eventually approved. No second battery, isolated motor/coil rails or new hardware selected. Physical independent STOP, conductor/fuse/BMS measured-current sizing, release pulse feedback and full physical HAL remain unresolved. R30A 24 gates OPEN; R23/R25/R27 81 physical checks NOT_RUN; INA231_PHYSICAL_COMMISSIONED remains false. Boat VER014 / Remote VER028 frozen. Sonar deferred.

**Next:** reconcile single-common-bus STOP/feedback expectations with the existing physical-driver contact gate on paper (do not invent contacts), then continue the target-build audit and testable sensor/radio fault scenarios while awaiting actual modules.

## R30B final verified CI (2026-11-22)

- [Boat ESP32-S3 target #45043490121](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45043490121), source commit `7f5e2e11222c2b859113b5a4b8e610a5cd8ac016`: **SUCCESS**. Full non-actuating `Flytec_Boat.ino` diagnostic, historical locked ADS1115 bench and selected locked R30A INA231 bench all compiled; upload-artifact steps successful. No live motor/solenoid outputs.
- [Boat host #45043597807](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45043597807), documentation commit `eb461d416db71fb2ca1d258553cf4adc7747791d`: **SUCCESS**, including R29 shared-bus fault simulation, R30A 73-net/24-readiness-gate consistency and R30B brownout/stale voltage tests + source-guard assertions.
- No Boat executable source changed after `7f5e2e` before these reviews. Firmware physical commissioning remains **DISABLED**, R30A 24 hardware gates OPEN and R23/R25/R27 physical tests **81 NOT_RUN**. These successes establish reproducible **software/locked-target readiness**, not proof of a safely energizable Boat or a working RF/autopilot/actuator assembly.

## R30C — one shared 3S bus, independent physical feedback contract (2026-11-22)

**No new battery or separately switched actuator supply.** Cytron MDD20A VM and EKM014 VH remain parallel on ONE 3S4P distribution. The current legacy R48/R61 `BoatSafetyContacts`/`BoatPhysicalDriverAdapter` requires **two physical contactor feedback inputs** (`motorContactorFeedbackClosed`, `coilContactorFeedbackClosed`), which the selected shared-bus hardware **does not provide**. Do not duplicate one bit, force logic read-back, or fabricate contacts to pass old tests.

**R30C source:** Added [common bus feedback contract](https://github.com/vankatad4-hue/BaitBoat-Update/blob/e7eaa3ba7854d10c30ffafc683e2cb594c2528f9/Boat/source/boat_common_bus_feedback_r30c.h) and [engineering crosswalk](../Boat/docs/BOAT_R30C_ONE_BUS_SAFETY_FEEDBACK_CONTRACT.md). This prospective, transport-neutral interface models ONE common DC-rated load-disconnect feedback, real hardwired STOP status, independent watchdog, physically verified current-zero for both motor and all coils, and one-hot bounded coil pulse limiter. These are **separate safety functions on the same electrical bus**, not separate actuator batteries. Functions require fresh local evidence, 100ms max output lease, at most 500ms coil pulse, no simultaneously commanded motor/solenoid, and motor current zero before release. The new `COMMON_BUS_HARDWARE_COMMISSIONED=false` flag makes `mayEnergizeActuators(...)` **always deny outputs**, even when host-test synthetic evidence appears complete. Legacy adapter remains uncommissioned and unattached in default `Flytec_Boat.ino`.

**R30C verification:** New [host fault injection test](../Boat/tests/boat_r30c_common_bus_feedback_test.cpp) and [static authority check](../Boat/tools/verify_r30c_common_bus_contract.py) added to `.github/workflows/boat-host-tests.yml`. The test denies actuator energization for missing STOP/watchdog, missing/unsafe common-disconnect evidence, stale contacts, missing battery, missing independent pulse limiter/current-zero, illegal simultaneous motor+release, invalid lease/pulse and clock rollover. Observe a completed CI run before calling R30C verified. The compile-time lock and all physical G01–G24 acceptance gates remain unsatisfied; physical STOP/cutoff hardware, fuse and current ratings **not yet selected or tested**.

**Next engineering work:** qualify a suitable physically independent **single common actuator-bus** STOP/watchdog and monitored state (not two separate rails), update real HAL wiring only after device/revision selection and measured evidence. Current releases Boat VER014 / Remote VER028 frozen; sonar deferred.

## R30C verified CI — source and documentation (2026-11-22)

- [**Boat host Actions #45044409605**](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45044409605), commit `1d7fef011214277941dbfa6804dbc193fde98fe9`: **SUCCESS**. The dedicated R30C C++17 synthetic STOP/watchdog/common-disconnect/current-zero fault suite printed **"R30C common-bus STOP/watchdog/contact/current-zero model PASS; physical output permanently locked"**; accompanying static source/physical-gate check printed **PASS**.
- [**Latest R30C documentation-triggered Boat host Actions #45044485081**](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45044485081), commit `e7d7e1588e89ecc9463ce3f87fd6f638406ee0ea`: **SUCCESS**, including R29, R30A, R30B and R30C portable host checks.
- [**Boat ESP32-S3 target Actions #45044281786**](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45044281786), executable-source commit `c49f83cf8debcf7ce40776aed9e1338e65598d5b`: **SUCCESS**, both non-actuating main Boat diagnostic and default-locked INA231 bench compiled; all artifact uploads completed. Later R30C files updated tests/tools/docs/workflow, not executable Boat source.
- These are **software-only results**, not physical DC cutoff or feedback. `COMMON_BUS_HARDWARE_COMMISSIONED=false`, INA231 physical commissioning false, legacy dual-contactor driver unattached, shared 3S wiring uncommissioned, all 24 R30A physical gates OPEN and 81 older physical checks NOT_RUN. No hardware chosen, no motor/coil load energized or safety claims made; Boat VER014 / Remote VER028 frozen.

## R30D — Read-only single-bus safety feedback transport (2026-11-22)

**Owner's hardware choice unchanged:** exactly ONE 3S4P pack and common 3S high-current distribution for Cytron MDD20A VM and EKM014 VH. No separate motor/solenoid battery/contactor domains, no new modules or PCB.

**Implemented logic-only source:** [`Boat/source/boat_common_bus_readonly_port_r30d.h`](https://github.com/vankatad4-hue/BaitBoat-Update/blob/e7eaa3ba7854d10c30ffafc683e2cb594c2528f9/Boat/source/boat_common_bus_readonly_port_r30d.h) introduces an input-only `ReadOnlySource::read(RawFrame&)` interface for prospective local STOP circuit, independent watchdog, one common DC-disconnect auxiliary, external coil pulse limiter, coil-current-zero, motor-current-zero and INA231 local battery readings. Every observation has its **own original acquisition timestamp and nonzero source ID**; missing/duplicated sources, expired 50ms safety evidence, expired 1000ms battery evidence, I/O failure and raw voltage out of 9000–13000mV are discarded without refreshing cached values. Source-ID checks identify only obvious mapping mistakes and **do not certify independence**.

**No hardware permission:** R30D carries raw observations for diagnosis, but `ACTUAL_READER_COMMISSIONED=false` and R30C's `COMMON_BUS_HARDWARE_COMMISSIONED=false`. Neither external DC rating/power-off test, physical one-hot limiter, independent current-zero nor INA231 calibration is automatically signed by a read. The actual `Flytec_Boat.ino` now includes and static-asserts these **disabled** interfaces during ESP32-S3 compilation, but it constructs no reader, drives no GPIO and attaches no `BoatPhysicalDriver`. Legacy two-contactor adapter remains deliberately uncommissioned and unattached.

**Host regression:** [`Boat/tests/boat_r30d_common_bus_readonly_faults_test.cpp`](../Boat/tests/boat_r30d_common_bus_readonly_faults_test.cpp) simulates seven raw observation channels, the read-only producer, duplicate or unsigned provenance, stale/future timestamps, I2C-like reader failure and cache clearing, STOP/watchdog/disconnect/current-zero/limiter faults, INA231 invalid/overrange/stale data and 32-bit timer rollover. [Static gate](../Boat/tools/verify_r30d_readonly_feedback.py) checks that all authorization fields remain false, one-pack bus unchanged, 24 physical R30A gates OPEN and diagnostic firmware driver unattached. [R30D report](../Boat/docs/BOAT_R30D_READONLY_FEEDBACK_SIMULATION.md).

**Verification:** R30D GitHub host and ESP32-S3 workflow runs were triggered. Confirm their actual completed success/failure independently before declaring this milestone verified. Historic R30C host/target evidence remains valid but is not proof of R30D compile.

**Still OPEN:** physical common DC-rated stop/watchdog/cutoff choice and true contact feedback, separate *functional* current-zero and pulse limiter, high-current fuse/BMS/wire/connector engineering and live INA231 and RF evaluation. No high-current wiring, no motor/solenoid enable, 24 R30A gates still OPEN, 81 historical physical checks NOT_RUN, Boat VER014 / Remote VER028 frozen. CHIRP sonar deferred.

**Next:** observe R30D host and target CI, correct any failures; then develop read-only fault-event telemetry with explicit unverified/STALE status, never an actuator permission or fake motor/coil contact.

## R30D verified results — 2026-11-22

- **ESP32-S3 target CI** [run 45044906755](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45044906755) completed **SUCCESS** on Boat firmware-source commit `b8340cb74ebd78261bca474b9285c7abea1219ca`. It compiled the selected non-actuating diagnostic application including the new R30D read-only header/static commissioning guards, the historical locked ADS1115 bench, and selected locked INA231 bench. No reader constructed or actuator GPIO configured.
- **Boat host CI** [run 45045107306](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45045107306) completed **SUCCESS** on source-auditor correction `829bede975471a529103a41222e44a7da846f422`. The R30D simulated seven-source input test **PASS**, source-level no-write/unsigned gate audit **PASS**, and all existing Boat portable host tests **PASS**.
- Earlier intermediate runs [45044974018](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45044974018) and [45045063567](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45045063567) failed **only** the static Python scanner: it mistook an explanatory comment `// Deliberately no write()` for an actual write API. The C++ fault test itself passed; the scanner now strips `//` comments before inspecting the concrete `ReadOnlySource` method declarations.
- **No physical signoff:** `ACTUAL_READER_COMMISSIONED=false`, `COMMON_BUS_HARDWARE_COMMISSIONED=false`, `INA231_PHYSICAL_COMMISSIONED=false`, and shared-bus physical acceptance remain false. Both real motor and solenoid power paths are unwired and the actual Boat actuator HAL remains unattached. R30A 24 OPEN gates and prior 81 NOT_RUN checks unchanged. No release changes (Boat VER014, Remote VER028).

## R30E — Read-only fault-status and local USB diagnostic telemetry (2026-11-22)

**Completed in Boat source:** Added `Boat/source/boat_r30e_fault_status.h` with stable 14-code `boat_r30e::Fault` reasons, multi-fault bitmask, mandatory `UNVERIFIED|COMMISSIONING_LOCK`, untrusted voltage sentinel `0xFFFF`, monotonic event-change counter and a versioned 8-byte **LOCAL ONLY** diagnostic sidecar (`D5 01 ...`). Covers R30D uninstalled reader, I/O error, unknown/duplicate input IDs, 50ms current/STOP-contact freshness, 1s local voltage freshness, invalid voltage, missing hardwired STOP/watchdog/common cutoff, limiter and current-zero evidence. Even an apparently healthy synthetic observation returns `UNCOMMISSIONED` and **never** actuator permission.

**Real ESP32-S3 diagnostic integration:** `Boat/source/firmware/Flytec_Boat.ino` compiles this source, constructs only an *empty* R30D observer with **NO installed hardware reader**, and reports `R30E,LOCAL_ONLY,NO_READER,...,outputs=LOCKED,frame=...` every 2000ms over USB Serial; local 8-byte envelope hex is visible for later offline analysis. The application still has **NO physical driver attached**. No new pin or module selected. Do not misinterpret the diagnostic status as a measured STOP contact or operational battery voltage.

**Protocol boundary:** R30E `D5` records are **NOT** a new `RadioPayloadKind`, authenticated frame or Remote battery/safety indicator; no radio packets or Remote software were changed. Any later authenticated telemetry needs a separate bilateral protocol design and tests. Physical hardware STOP/readback cannot be supplied by the ESP's own GPIO latch or an imagined dual-contactor circuit.

**Tests:** Added `Boat/tests/boat_r30e_fault_status_test.cpp` with fake R30D inputs and priority/flag combinations, source failures, missing/stale battery, cached-snapshot timeout, serial-envelope bytes, event transition tracking and physical driver disabled. `Boat/tools/verify_r30e_fault_status.py` verifies only local Serial integration, no safety RF subtype, all R27/R29/R30C/R30D commissioning locks false, all 24 R30A physical gates still OPEN. GitHub host and ESP32-S3 diagnostic target workflows triggered; inspect completed runs before recording PASS.

**Hardware invariant:** ONE 3S4P supply for MDD20A VM and EKM014 VH in parallel, **no separately switched motor/coil battery paths**. No DC-rated common safety cutoff, watchdog or motor/coil current-zero sensor installed. All high-current paths unwired, older 81 physical checks NOT_RUN. Boat VER014 / Remote VER028 frozen, sonar deferred.

**Next:** verify GitHub R30E host and target runs; if green, continue authenticated Remote telemetry protocol planning as a *separate* revision without assuming real input hardware exists.

## R30E CI — independently observed PASS (2026-11-22)

- [Boat host run **45047481082**](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45047481082), code/workflow commit `bed9ce336beb6bf32f4ccf84ab6e1f463de90fad`: **SUCCESS**. The new C++17 `boat_r30e_fault_status_test.cpp` passed (all fault-code priorities, local 8-byte envelope, event tracking and permanently locked physical driver). The static `verify_r30e_fault_status.py` audit and all other Boat regression steps passed.
- [Boat ESP32-S3 target run **45047413922**](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45047413922), latest executable-source commit `7f21a574a7bb21c3b8b277022d3915ecff104697`: **SUCCESS**. The non-actuating `Flytec_Boat.ino` including R30E local Serial telemetry compiled; the locked INA231 and historical locked ADS1115 bench sketches compiled; artifact steps completed.
- [Post-documentation Boat host run **45047573473**](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45047573473), documentation commit `d129e71b4c90221671e15c1a0b2d8e0317693308`: **SUCCESS**. Confirms documentation-triggered host suite still passed. No Boat executable source changed after `7f21a574`.
- R30E's actual on-target expected diagnostic line is **`NO_READER / UNVERIFIED / outputs=LOCKED`** because the physical reader was not selected or attached. The tests do **NOT** certify real safety feedback or live Remote telemetry. The D5 diagnostic envelope remains USB local-only and not an authenticated radio command/payload. The 24 physical design gates remain OPEN, 81 older physical checks NOT_RUN; single common 3S VM/VH architecture and Boat VER014 / Remote VER028 unchanged.

## R30F — Optional authenticated Boat → Remote safety-fault telemetry (2026-11-22)

**Owner-selected hardware unchanged:** ONE common 3S4P pack powers MDD20A VM and EKM014 VH in parallel (separate regulated 5V/3V3 *logic* rails only), INA231 voltage-only sensing, nRF24L01+ primary and E22 UART backup, **NO** separate switched motor/coil supplies or custom PCB. No physical safety reader or independent STOP hardware installed.

**Boat and Remote sources updated on `hardware-ready-dual-radio-r1`:** Added identical `radio_safety_diagnostic_v1.h` on both endpoints with strict optional authenticated telemetry **subtype 8** and sub-version 1 in the existing 32-byte HMAC/session RadioFrame; legacy subtypes 1–7 and message types remain unchanged. Exact bytes: `08 01 reason flagsLo flagsHi millivoltsLo millivoltsHi sequence`. Mandatory bits `UNVERIFIED=0x0002` and `COMMISSIONING_LOCK=0x0800`; invalid, forged-commissioned, unobserved-voltage or unsupported-version packets are rejected.

**Actual source integration:** `Boat/source/firmware/Flytec_Boat.ino` sends R30E status as authenticated **primary-nRF-only** `RADIO_MSG_TELEMETRY` when a secure session and primary freshness permit, in addition to the existing local USB D5 diagnostic. The actual Boat R30D input reader remains absent, so the only honest report is `NO_READER / UNVERIFIED / LOCKED`; failure to send without provisioned RF is normal, not simulated success. Remote `boat_radio.cpp` decodes only after HMAC/session/sequence checks and **does not refresh link-control freshness** from diagnostic-only subtype 8. Backup link diagnostic reception is denied. `boat_telemetry.cpp` stores diagnostic fields separately; diagnostic never touches STOP confirmation, normal battery telemetry, ACKs, motor readiness or mission authority. New `BoatState` read-only fields expire after **6000 ms** and require active primary RF link. `boat_ui.cpp` shows Bulgarian separate footer line `ДИАГН.: НЕПОТВ. / ...` without hiding STOP or critical-battery warning.

**Tests:** Mirrored Boat and Remote codec regression vectors and malformed-frame tests; Remote telemetry-isolation test ensures diagnosis cannot clear STOP, refresh status/battery/link timers or grant actuators. `Boat/tools/verify_r30f_diagnostic_protocol.py` verifies cross-endpoint contract parity and 24 unsigned physical gates. [Full R30F protocol and risks](../Boat/docs/BOAT_R30F_DIAGNOSTIC_WIRE_PROTOCOL.md). [Boat host run 45048750474](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45048750474) **PASS**. Remote host and full target build runs are pending observation; do not mark them PASS without checking results.

**Physical release unchanged:** `COMMON_BUS_HARDWARE_COMMISSIONED=false`, `ACTUAL_READER_COMMISSIONED=false`, `INA231_PHYSICAL_COMMISSIONED=false`, no commissioned actuator HAL. All R30A 24 physical gates OPEN, older 81 NOT_RUN, Boat VER014 / Remote VER028 frozen; sonar deferred.

**Next:** verify **both** Remote host and Waveshare target CI; correct compile/test failures. Then review RF cadence/diagnostic visibility under authenticated and dropped primary sessions without introducing STOP overrides. Physical motor/coil power is not approved.

## R30F confirmed verification — 2026-11-22

Actual GitHub Actions results were inspected after each job completed:

- **[Boat host #45048750474](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45048750474): SUCCESS.** R30F strict subtype-8 mirrored wire-vector tests, static Boat/Remote security contract and all other Boat portable host tests passed.
- **[Remote host #45048847021](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45048847021): SUCCESS.** R30F paired codec golden vectors, invalid/forged-commissioned packet rejection and telemetry-isolation test passed, including a test that diagnosis cannot clear an already confirmed STOP. All other Remote portable host tests passed.
- **[Boat ESP32-S3 target #45048442529](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45048442529): SUCCESS.** Diagnostic-only Boat target includes R30F optional authenticated send route, plus locked INA231 and historical locked ADS1115 benchmarks. This is a compilation test, **not** real RF transmission or actuator work.
- **[Remote Waveshare ESP32-S3 4.3-inch target #45048618202](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45048618202): SUCCESS.** Complete Remote LVGL/SD/UI/radio target compiled, **1,460,005 / 3,145,728 program bytes (46%)**, **179,512 / 327,680 global dynamic RAM bytes (54%)**, 148,168 bytes reported available for local variables. This is compile output, not a measured runtime memory budget or physical board acceptance.

Intermediate early R30F CI runs failed because their respective commit snapshots invoked `verify_r30f_diagnostic_protocol.py` before that file and its linked R30F document were committed; both strict C++ wire codecs already passed in those runs. The later complete host runs above are **SUCCESS**. No command type or radio-frame authentication contract was changed.

**Status at R30F:** Boat and Remote software paths, strict codecs, host tests and ESP32-S3 builds are verified. Physically uninstalled and unverified STOP/watchdog, shared DC cutoff, independent one-hot coil limiter/current-zero sensors and actual RF range remain **outstanding**. Both endpoints retain all motor/coil STOP locks; R30A 24 physical gates OPEN and prior 81 physical tests NOT_RUN. Single shared 3S pack, no separately switched motor/coil domains, no new module selection. Boat VER014 / Remote VER028 unchanged.

**Next engineering step:** R30G — review rate limiting and bounded-queue/backpressure behavior of diagnostic packets during manual control and deliberate link loss, then regression-test no control-freshness or priority inversion. Physical radio acceptance and motor power remain blocked.

## R30G — No-starvation optional radio diagnostics (2026-11-22)

**Completed and observed green:** [Boat R30G host Actions #45049989270](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45049989270) **PASS**, including old R29–R30F regressions and new R30G source/host priority tests. [Boat ESP32-S3 target #45049610592](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45049610592) **PASS** on the actual updated Boat firmware. Remote source was not changed, previous full Remote host #45048847021 and target #45048618202 both passed.

**Implemented:** [`boat_r30g_optional_diag_budget.h`](https://github.com/vankatad4-hue/BaitBoat-Update/blob/e7eaa3ba7854d10c30ffafc683e2cb594c2528f9/Boat/source/boat_r30g_optional_diag_budget.h) and integrated into [`BoatDualRadioPort`](../Boat/source/boat_dual_radio_port.cpp). R30F optional subtype-8 diagnostic offers are a single replaceable in-memory eight-byte record, **not an immediate nRF send or unbounded FIFO**; stale after 500ms, minimum 2000ms between accepted transmissions. Radio `update()` now serves nRF/E22 RX, watchdog, 10-second conditional RTH, mission, 100ms nRF heartbeat and 3-second backup heartbeat **before** attempting a diagnostic. Diagnostic is denied with pending nRF TX, queued command, active mission, recent authenticated manual/mission-stick command (250ms holdoff), failsafe, detached Home, unauthenticated/stale primary or no recent successfully-started primary heartbeat. Only a 15–40ms post-heartbeat slot may be used, and a failed diagnostic send is discarded without retry. Busy nRF does not falsely advance the heartbeat schedule, leaving later update ticks to retry higher-priority heartbeat. Authentication epoch change drops all older diagnostic records.

**No control changes:** existing RF command types, HMAC/session/replay guards, primary command freshness, motor joystick lease, STOP ACK, Remote R30F diagnostic decode/UI and low-battery/dual-link RTH policy remain authoritative. R30G neither selects modules nor enables actuators. Full implementation/risk notes: [R30G document](../Boat/docs/BOAT_R30G_RADIO_DIAGNOSTIC_PRIORITY.md).

**Physical and release limits:** this is software arbitration, **not a measured hard realtime guarantee**. No hardware STOP, watchdog/contact, current-zero/pulse limiter, real nRF/E22 pairing or common high-current load test. One shared 3S4P pack feeds MDD20A VM and EKM014 VH in parallel (not two switched supplies), physical approval still 24 OPEN and prior 81 NOT_RUN, INA231 and common-bus commissioning false. Boat VER014 / Remote VER028 frozen, sonar model unselected.

**Next R30H priority:** preserve the selected hardware architecture and develop explicit real-RF bench verification procedures and a software trace for pending control, attempted heartbeat, dropped optional diagnostic and 10-second radio-loss transition; physical metrics cannot be claimed until paired modules and actual logic analyzer instrumentation are available.


## R30H — реални RF тестове: готов протокол, измервания все още NOT_RUN (2026-11-22)

**Етапът е подготвен и committed в `hardware-ready-dual-radio-r1`; физическите изпитвания още НЕ са проведени.** Текущият Boat firmware продължава да е неактуиращ diagnostic target и няма commissioned physical driver. Никакъв release bump (Boat VER014 / Remote VER028), няма позволени моторни/соленоидни load тестове или water trials.

R30H артефакти:

1. [Процедура за реалните nRF24L01+ PA/LNA и E22-900T22S](../Boat/docs/BOAT_R30H_RF_LATENCY_BENCH_PROCEDURE.md) — non-actuating RF first, STOP end-to-end/proc timing, controlled one-/two-link loss, conditional 10 s RTH, pre-/post-RTH restoration, staged dummy-load only after independent physical safety gates.
2. [22 сценария, всички NOT_RUN](../Boat/docs/BOAT_R30H_RF_TEST_MATRIX.csv) — 30 независими повторения за latency сценарии, негативни interlock проверки и изисквани evidence artifacts.
3. [Празен CSV event timeline](../Boat/docs/BOAT_R30H_RF_EVENTS_TEMPLATE.csv), и [Python read-only analyzer](../Boat/tools/analyze_r30h_rf_events.py) с host-only regressions [test_r30h_event_analyzer.py](../Boat/tests/test_r30h_event_analyzer.py), вграден в Boat host workflow. Празен timeline = NOT_RUN, а не PASS. Реални multi-device E2E времена изискват общ analyzer clock или доказана синхронизация.

**Кодово потвърдена особеност:** primary freshness 250ms, backup freshness 6000ms; nRF heartbeat 100ms, E22 heartbeat 3000ms. `both stale` означава immediate software STOP от момента на staleness, **НЕ** от момента на физическо RF прекъсване; при последен E22 heartbeat е възможен прозорец до 6s. 10s RTH се брои от **последен приет автентикиран frame**, само с активна eligible mission, matching CRC-valid Home и валидни локални safety/navigation условия. Backup-only не разрешава manual моторни команди или release. STOP по E22 може да бъде забавен от 3s pacing — конкретните worst-case измервания и приемливите физически граници са отворени. R30G optional diagnostics не може да refresh-ва основната връзка.

**R30H статус:** процедура/матрица/host evidence checker **PREPARED**; физически radio identity/level/interoperability, RF loss times, STOP output latency, actual 10s RTH motion, независими STOP/current-zero и common-3S hardware **NOT_RUN / BLOCKED**. R30A 24 OPEN gates; R23/R25/R27 81 NOT_RUN. Документацията и analyzer CI са софтуерни, не физически протокол от проведен тест.

**Следващо продължение:** R30H-1 inspect bought module revisions + legal antenna/logic rails; R30H-2 provision secure pairing and collect measured RF-only authenticated timestamps, keeping MDD20A VM and EKM014 VH disconnected; R30H-3 compare actual STOP/dual-link freshness timings and revise unacceptable 6s/3s safety exposures; R30H-4 independent physical signoff before dummy-load tests; R30H-5 accept/reject signed latency budget. Sonar still deferred.


### R30H host verification status (2026-11-22)

- [Boat host Actions #45050691271](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45050691271) completed **SUCCESS** after the initial R30H test+workflow integration, including the new R30H event checker step.
- Subsequent R30H analyzer change makes unmodeled matrix scenarios explicitly **MANUAL_REVIEW_REQUIRED**; an additional regression tests this fail-closed behavior. On [Boat host Actions #45050834071](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45050834071), the **R30H test step passed and the entire Boat host workflow completed SUCCESS** (confirmed after completion). This is not actual RF measurement or signed STOP/RTH acceptance.
- Current authoritative references remain [R30H bench procedure](../Boat/docs/BOAT_R30H_RF_LATENCY_BENCH_PROCEDURE.md), [matrix 22 NOT_RUN](../Boat/docs/BOAT_R30H_RF_TEST_MATRIX.csv), [event template](../Boat/docs/BOAT_R30H_RF_EVENTS_TEMPLATE.csv), [analyzer](../Boat/tools/analyze_r30h_rf_events.py). The R79 legacy ADS1115/separate-VM-VH power worksheet must not be used for physical wiring; active choices are R27 INA231 BUS-only and R29 one common 3S load bus.


## R30H-1 continuation — Remote SC16IS750 fix, RF-only gating and unsigned physical worksheets (2026-11-22)

**ACTIVE NEXT PHASE: R30H-2; not physical acceptance.** Checked the existing Boat/Remote E22 profile and discovered the Remote SC16IS750 FIFO defect: `TXLVL` at register 0x08 encodes **free** FIFO slots; the former `64 - TXLVL` logic could prevent TX when empty, and `flush()` could terminate on a full FIFO. Corrected `Remote/source/sc16is750_bridge.cpp`, extracted `sc16is750_fifo_budget_r30h.h` and added 64-byte FIFO edge/invalid tests. NXP TXLVL: https://www.alldatasheet.jp/html-pdf/347835/NXP/SC16IS750/1978/32/SC16IS750.html .

- [R30H-1 bring-up and source-fix report](../Boat/docs/BOAT_R30H_1_RADIO_BRINGUP_AND_BRIDGE_FIX.md) — exact PCB revisions, Waveshare SensorAD/RS485 shared-pin hazards, real E22 model suffix and register readback, UART clock and actual RF airtime, antennas and frequency plan.
- [R30H-1 **22 physical signoffs, all NOT_RUN**](../Boat/docs/BOAT_R30H_1_RF_MODULE_SIGNOFF.csv) — record actual measurements/photos and separate engineering approval; [R30H **22 RF/STOP/RTH trials, all NOT_RUN**](../Boat/docs/BOAT_R30H_RF_TEST_MATRIX.csv) unchanged.
- [Source-level preflight](../Boat/tools/verify_r30h_radio_preflight.py) with hostile-mutation regressions ([R30H test](../Boat/tests/test_r30h_radio_preflight.py)), integrated into **Boat and Remote host CI**. [Remote FIFO regression test](../Remote/tests/sc16is750_fifo_budget_r30h_test.cpp) compiles as C++11 in Remote CI. **[Boat host #45051432923](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45051432923): SUCCESS; [Remote host #45051429416](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45051429416): SUCCESS**. Updated E22-header CI also passed: [Boat host #45051466076](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45051466076) and [Remote host #45051469104](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45051469104). At last inspection current Boat/Remote ESP32 target recompiles were pending, so target compile acceptance needs a separate completed result.
- **New explicit radio locks all ZERO:** `REMOTE_NRF_PIN_AUDIT_SIGNED`, `REMOTE_E22_BRIDGE_AUDIT_SIGNED`, `REMOTE_E22_RF_INTEROPERABILITY_VERIFIED`, `REMOTE_E22_RF_AIRTIME_AUDIT_SIGNED` and `BOAT_E22_RF_AIRTIME_AUDIT_SIGNED`. Existing Boat nRF/E22 audits remain zero. No automatic RF transmission from uninspected Waveshare pins/E22 RF carriers and no physical safety output enable.
- **Air-time and regulatory gate remains OPEN.** The E22 hardcoded `0x67,0xC3,0x12` profile appears to specify 9600 UART/62.5kbps RF, 32-byte subpacket and channel 18 (868.125MHz) for the legacy E22 datasheet. Actual purchased suffix/firmware compatibility and regional legal 868MHz/EIRP/duty cycle must be confirmed. The code's 25ms airtime and 1%-per-hour budget are **PROVISIONAL, not measured**. A 3s backup heartbeat plus STOP pacing cannot be declared safe/available based on this estimate.
- **No scope changes:** Boat ESP32-S3-DevKitC-1, Remote Waveshare 4.3 Standard, nRF PA/LNA primary, E22 UART backup, one shared Boat 3S4P VM/VH bus, INA231 BUS-only sensor and sonar-deferred architecture retained. High-current MDD20A VM/EKM014 VH, real motors, all 4 release coils remain OFF/disconnected. Independent hardware STOP, current-zero, one-hot limiter and R30A physical gates remain uncommissioned. Official **Boat VER014 / Remote VER028** unchanged.

**Next step R30H-2:** physical SKU photos and manufacturer pin/cable audit, measure SC16IS750 TXLVL empty=64 and real 32-byte UART TX, 5V E22/3.3V IO, nRF 3.3V peak, E22 RF carrier readback and *measured* airtime/regulatory duty; only after those signoffs enable guarded **RF-only** authenticated pairing and record synchronized STOP/dual-link timestamps with actuator power disconnected. A code compile is NOT live-RF/STOP/RTH acceptance.


### R30H-1 updated build and snapshot evidence

- **Boat host [#45051466076](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45051466076): SUCCESS** and **Remote host [#45051469104](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45051469104): SUCCESS**, including R30H-1 static gates and SC16IS750 64-byte TXLVL regression.
- **Boat ESP32-S3 diagnostic target [#45051466029](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45051466029): SUCCESS**, the actual Boat E22 airtime-lock header included.
- **Remote Waveshare target [#45051469146](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45051469146)** was still compiling at last inspection; do not claim success until completed.
- **Latest updated Boat+Remote source snapshot ZIP workflow [#45051628618](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45051628618): SUCCESS**. Its immutable-release workflow intentionally publishes snapshots as artifacts without bumping Remote/releases/VERSION or Boat/releases/VERSION; **no official VER029 / VER015 promoted**.

## R30H-2 checkpoint — bounded safety trace and dual-link timing simulation (2026-11-22)

**Work committed to `hardware-ready-dual-radio-r1`:**

- [R30H-2 engineering report](../Boat/docs/BOAT_R30H_2_LOCAL_TRACE_AND_SIMULATION.md) documents the new bounded event recorder `Boat/source/boat_r30h2_local_trace.h`, instrumented `BoatDualRadioPort`, and non-actuating Boat diagnostic USB output. Its optional compile flag `BOAT_R30H_LOCAL_TRACE_ENABLED=0` remains **disabled in the default source**. It never sends RF packets, drives motors/solenoids, changes authentication or confirms physical STOP.
- `Boat/tests/boat_r30h2_local_trace_test.cpp` and `Boat/tests/test_r30h2_boat_local_trace.py` cover 32-slot ring integrity, overflow, matching authenticated STOP to logical STOP intent, wraparound timestamp handling, 250/6000ms freshness boundary and 10,000ms conditional RTH refusal before threshold. `Boat/tools/analyze_r30h2_boat_local_trace.py` reads source-local event lines and never labels them RF E2E or physical current-zero evidence. Blank logs remain NOT_RUN.
- The standalone Boat target CI now compiles **both** the normal uncommissioned diagnostic firmware and an isolated USB trace build with RF/audited module flags **still zero**. This is compilation only; never an approved production image or commissioned radio.
- [Boat host CI #45052442054](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45052442054): SUCCESS for initial R30H-2 C++/Python logic. [Boat host #45052521183](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45052521183): SUCCESS after USB serial line delimiter fix. The optional target-build CI was in progress at last check and is not represented as PASS yet.
- **Unchanged:** both endpoint HMAC/session/sequence/replay controls; 250ms primary and 6000ms backup freshness, RTH at >=10000ms **from the last accepted authenticated Boat packet**, only with eligible mission/Home/navigation/interlocks; R30G optional diagnostic traffic priority; R27 voltage-only INA231 and R29 one common 3S4P VM/VH battery bus. R30A physical STOP/feedback and current-zero interlocks remain unsigned. Both 22-item R30H/R30H-1 physical test matrices remain NOT_RUN. Boat VER014 / Remote VER028 frozen; sonar deferred.

**Critical unresolved R30H-3 risk:** the E22 6000ms freshness means an actual cut immediately after a good E22 heartbeat can defer recognition of total link loss for up to ~6 seconds plus scheduler latency. The remote's 3-second E22 pacing may delay delivery of STOP; this has **not** been measured. No live propulsion is approved with these timers unreviewed. Need actual module IDs, checked 5V/3.3V logic, antenna/EU868/legal and *measured airtime*, authenticated RF-only pairing and a synchronized external scope/logic analyzer before changing the policy or approving a STOP time bound.

**Next step R30H-3:** run physical board/carrier inspection and signoff, then RF-only synchronized link-loss/STOP captures with MDD20A VM/EKM014 VH disconnected; compare measured worst-case delays against a defined engineering safety acceptance limit, revise logic if necessary and rerun negative tests. No new custom PCB or module selections.

## R30H-3 continuation — source-measured policy windows, Remote STOP queue trace, signed-RF blockers (2026-11-22)

**Current engineering milestone committed; R30H-4 physical hardware is still required.** R30H-3 is strictly a **source-derived, synthetic 1ms phase sweep** and a new inactive Remote STOP observability path, not a physical radio test. Neither endpoints' control policy nor chosen modules were changed.

### New authoritative files

- [R30H-3 full engineer review](../Boat/docs/BOAT_R30H_3_RF_STOP_EXPOSURE_REVIEW.md) with calculated software-only STOP/RTH conditions, E22 airtime hypothetical pressure, and physical blocker decisions.
- [R30H-3 16-gate RF/STOP acceptance matrix](../Boat/docs/BOAT_R30H_3_STOP_RF_ACCEPTANCE.csv): **16 NOT_RUN, no measured STOP max, no approved safety limit and no engineering signature**; R30H-1 has 22 module signoffs NOT_RUN, R30H has 22 RF scenarios NOT_RUN; R30A has 24 physical gates OPEN and prior 81 checks NOT_RUN.
- [Source-synchronized deterministic simulator](../Boat/tools/simulate_r30h3_rf_timing.py) and [Python regression](../Boat/tests/test_r30h3_software_exposure.py): reads Boat nRF 250ms / E22 6000ms freshness, Remote 3000ms E22 STOP+heartbeat pacing and RTH 10000ms from last accepted Boat authenticated frame, then sweeps E22 phase exactly.
- [Remote trace struct](https://github.com/vankatad4-hue/BaitBoat-Update/blob/e7eaa3ba7854d10c30ffafc683e2cb594c2528f9/Remote/source/r30h3_stop_trace.h), [Remote source](../Remote/source/boat_radio.cpp) and [C++11 unit test](../Remote/tests/r30h3_remote_stop_trace_test.cpp): one 16-slot **REMOTE-LOCAL** record queue, labels STOP request, nRF driver admitted/rejected, E22 3-second deferred, E22 UART-buffer admitted/rejected. Driver-buffer admission is **not** RF over-air TX or Boat current-zero. `REMOTE_R30H3_STOP_TRACE_ENABLED=0` remains default and prevents debug traffic/overhead in normal builds. A read-only take function is available for a future non-actuating bench harness; no live module/RF output is enabled.
- [R30H source preflight](../Boat/tools/verify_r30h_radio_preflight.py) + hostile mutation tests reject trace unlocking, unsigned board flags, early release, or fabricated R30H-3 physical acceptance; CI triggers for Boat/Remote shared simulator changes.

### Confirmed CI and actual limitations

- [Boat portable host #45054477765](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45054477765): **SUCCESS**, including R30H-3 Python 1ms phase sweep and fail-closed physical preflight.
- [Remote portable host #45054477730](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45054477730): **SUCCESS**, including C++ Remote STOP trace ring and shared simulator.
- [Remote Waveshare target #45054171585](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45054171585) remained **in progress** at the time of recording; do not call it PASS without completed CI. [Boat diagnostic + optional trace target #45052544986](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45052544986) previously **SUCCESS**. ZIP snapshots are uploaded by existing package Actions on source/docs commits with immutable versions unchanged.

**Software-only findings (NOT measured physical limits):** At a STOP press just after a permitted E22 frame, Remote can hold it for 3000ms before the next permitted E22 transmission slot, plus unknown UART/RF/Boat output delay. For RF cut just after an authenticated E22 frame, Boat E22 may be marked fresh for up to 6000ms, first stale at 6001ms in a 1ms simulation; when E22 last RX age is 0–2999ms at cut, dual-link stale is modeled at 3002–6001ms (nRF at t=0). RTH remains conditional at last authenticated Boat RX +10000ms, independent of total-RF-cut start. If actual E22 airtime were 30ms/frame, hypothetical 1200 heartbeats/h would exhaust the provisional 36s/h software airtime budget **before any STOP**. True RF duty/EIRP/channel legality, UART/air delays, jitter and independent current-zero remain unverified and **cannot** be inferred from simulation.

**Next R30H-4:** obtain exact board module revisions/photos and inspected carrier wiring, legal and measured E22 airtime, MCU 5V/3.3V signals, dual radio paired secure RF-only traffic, common-clock STOP/link-loss logs and a signed physical acceptance limit. Only then revise STOP priority/pacing or shorten freshness based on evidence; keep shared 3S MDD20A VM/EKM014 VH physically disconnected and independent STOP/current-zero blockers unresolved.

**Release markers unchanged:** Boat VER014, Remote VER028; sonar unselected/deferred.

## R30H-4 continuation — real RF-only common-clock evidence pipeline (2026-11-22)

**R30H-4 software and documentation committed. Real physical measurements remain NOT_RUN.** Boat and Remote module GPIO/RF transmission flags are still 0; this work changes **no** live radio scheduling, failsafe STOP/RTH code, secrets, safety outputs or hardware selection. The normal diagnostic Boat firmware has no attached physical actuator driver. Boat VER014 / Remote VER028 remain frozen.

**New files and authority:**

- [RF-only external-clock engineering procedure](../Boat/docs/BOAT_R30H_4_EXTERNAL_CLOCK_RF_BENCH.md). Requires genuine inspected board/carrier/antennas, legally validated E22 RF airtime, safe 5V/3.3V signal levels, and **physical disconnection of MDD20A VM and EKM014 VH** from the single common 3S4P battery bus before RF-only capture. An antenna must not be removed while a PA transmitter is powered.
- [Empty external-clock CSV](../Boat/docs/BOAT_R30H_4_LOGIC_CAPTURE_TEMPLATE.csv) and [unsigned JSON acquisition manifest](../Boat/docs/BOAT_R30H_4_CAPTURE_MANIFEST_TEMPLATE.json). An instrument must actually acquire one common clock over Remote STOP edge / Remote E22 UART or nRF CSN / Boat E22 UART or nRF IRQ / RF-cut trigger. Local Remote and Boat millis logs **cannot** be subtracted. Raw capture SHA256, module revisions, software commits, probe voltage evidence, instrument model/sampling, and disconnected VM/VH must be recorded independently of the code.
- [Ten real channel/probe mappings](../Boat/docs/BOAT_R30H_4_RF_ONLY_PROBE_CROSSWALK.csv) are **10/10 NOT_READY**. STOP-button and RF-cut-trigger active edge polarities are **TO_VERIFY**, not guessed; Boat authenticated STOP, logical output, last accepted auth and RTH entry GPIO markers **do not exist/are not commissioned** today. UART and SPI activity alone cannot prove an authenticated STOP.
- [Common-clock parser](../Boat/tools/analyze_r30h4_common_clock_capture.py), [host regressions](../Boat/tests/test_r30h4_common_clock_capture.py) and updated [unsigned preflight](../Boat/tools/verify_r30h_radio_preflight.py) + hostile tests. The parser checks schema, actual sample provenance, source clock, edge order, metadata digest and optional early-RTH marker consistency. **Exit 3 = empty NOT_RUN; exit 2 = invalid; exit 4 = even valid-looking external recording requires manual review (or synthetic noncertifiable). There is deliberately no exit 0/PASS.** This protects against accidentally accepting simulated or falsified physical data.
- [Boat host CI #45055190262](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45055190262): **SUCCESS** and [Remote host CI #45055190268](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45055190268): **SUCCESS** for source/preflight/negative tests. The latest unsigned physical-polarity regression and full [Boat host #45055302647](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45055302647) were inspected and completed **SUCCESS**. [ZIP source snapshot #45055302620](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45055302620) also completed **SUCCESS**, without official version promotion. Latest production Boat target [#45052544986](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45052544986) and Remote Waveshare [#45054171585](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45054171585) are **SUCCESS**; these precede R30H-4 host-only tool additions and do not validate new physical RF capture.

**Hardware and physical safety still open:** original R30H 22 RF trial cases NOT_RUN; R30H-1 22 purchase/module signoffs NOT_RUN; R30H-3 16 physical STOP acceptance gates NOT_RUN; R30H-4 probe mappings 10 NOT_READY; R30A 24 assembly safety gates OPEN and prior 81 physical checks NOT_RUN. E22 backup STOP may be locally queued for up to 3000ms; dual-link loss may be recognized up to ~6000ms after last accepted E22 frame. These are software policy exposures, not approved or measured STOP limits. Conditional RTH remains last accepted authenticated Boat frame +10000ms, only for eligible active mission and valid local interlocks.

**Next R30H-5:** engineer and static-test a *non-actuating, fail-closed* authenticated-event/testpoint marker interface, with no GPIO assigned or output physically wired until the exact boards are inspected. Then obtain real radio modules and safe common-clock RF-only measurements. No independent physical STOP hardware has been commissioned and no motor/solenoid outputs can be enabled. Sonar deferred.

## R30H-5/6 continuation — GNSS real UTC time shared by Boat/Remote ESP32, wall-clock only (2026-11-22)

**Software implemented, host verified; hardware GNSS, PPS and RF pairing NOT_RUN.** The Boat HGLRC M100 PRO integration reads checked NMEA (RMC with date plus GGA/GSA validity) or UBX NAV-PVT (fully-resolved UTC, tAcc, 3D fix) over an **independently verified and locally signed** UART hardware profile. `Boat/source/gnss_utc_sync.h` converts the GNSS UTC date/time to Unix milliseconds, rejects invalid years/day/second/time fields and stale fixes. `Boat/source/firmware/Flytec_Boat.ino` observes two consistent samples, sets the Boat ESP32 CLOCK_REALTIME via `settimeofday()` and provides optional fresh UTC to the radio.

**Authenticated sharing:** Boat `Boat/source/boat_dual_radio_port.cpp` transmits low-priority 8-byte GPS UTC telemetry subtype 9 (`[9,1,seconds_LE32,milliseconds_LE16]`) over authenticated nRF24 primary only, no E22 air budget. Remote `Remote/source/boat_radio.cpp` accepts it after HMAC/session/sequence/link checks, requires two consistent samples, updates the Remote ESP32 CLOCK_REALTIME via `settimeofday()` and exposes `boatRadio_utcNow()` for the future Bulgarian UI clock. The time-only packet is **excluded from control link freshness**, STOP ACK, mission authority and motor/solenoid interlocks.

**R30H-6 next step actually implemented:** `Boat/source/r30h6_utc_marker_policy.h` and `Remote/source/r30h6_utc_marker_policy.h` provide identical `ClockReport` quality and fail-closed `MarkerReadiness`. Added a read-only `lastSampleAgeMs()` to both UTC discipline headers. Remote `boatRadio_utcQuality()` is INVALID without fresh authenticated primary, or AUTHENTICATED_REMOTE_COARSE with UTC + local sample age; it always reports traceReferenceCertified=false and rfEndToEndStopClock=false. No debug marker GPIO has been assigned, written or physically commissioned, and all seven GPIO/voltage/actuator-off/common-clock conditions remain unsigned.

[Detailed R30H-5/6 GPS UTC and marker report](../Boat/docs/BOAT_R30H_6_GPS_UTC_AND_MARKER_READINESS.md) and new Boat/Remote R30H-6 C++11 portable tests are part of the current source. [Boat portable CI #45056406215](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056406215) **SUCCESS**, [Remote portable CI #45056411520](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056411520) **SUCCESS**. The latest Remote ESP32-S3 target compile should be checked separately after source changes, do not claim physical UTC acquisition from successful compilation.

**Fundamental clock distinction:** Both RTC/CLOCK_REALTIME wall clocks can converge to Boat UTC when actual GNSS/radio are present, but **neither ESP32's `millis()` nor hardware monotonic counters are stepped/synchronized**. They still govern nRF 250ms/E22 6000ms freshness, watchdog STOP and conditional RTH only >=10000ms since last accepted Boat authenticated packet. GNSS UART latency, radio transport delay, PPS and oscillator drift are *unmeasured*. This method is not a common physical microsecond reference and cannot replace an external single-clock logic analyzer for true STOP/current-zero end-to-end timing.

**Safety status unchanged:** no paired physical RF modules, no independently signed STOP/current-zero or physical GPIO markers. R30H 22 RF scenarios NOT_RUN, R30H-1 22 module gates NOT_RUN, R30H-3 16 acceptance gates NOT_RUN, R30H-4 10 probes NOT_READY, R30A 24 physical readiness OPEN and previous 81 physical checks NOT_RUN. Official Boat VER014 / Remote VER028 unchanged; sonar unselected. **Next R30H-7:** inspect actual M100 PRO GNSS output baud/profile, PPS if physically available, capture authenticated RF-only UTC transfer and compare to external common-clock logic analyzer before any clock-error estimate, then finish STOP hardware acceptance prior to propulsion.

## R30H-7 — GPS UTC consistency and physical PPS signoff gates (2026-11-22)

[Engineering review](../Boat/docs/BOAT_R30H_7_GNSS_CLOCK_RECOVERY_REVIEW.md) and [12 unsigned real GNSS/PPS clock-offset tests](../Boat/docs/BOAT_R30H_7_GNSS_PPS_RF_CLOCK_SIGNOFF.csv) are committed. Boat NMEA UTC now requires **RMC date/UTC second equal to the valid GGA fix second**; unequal epochs refuse the wall-clock discipline even when a previous position remains fresh. New host regression verifies mismatch is denied and matching GGA restores qualification. Remote `boatRadio_utcNow()` now also refuses a stale authenticated nRF primary link, independent of any previously set RTC. Both ESP32 still synchronize **only CLOCK_REALTIME from GNSS**, not millis()/STOP/RTH timebase, and neither is PPS calibrated. There is no deployed GNSS or real RF timing measurement.

Shared preflight and hostile tests verify epoch gating, primary freshness, identical UTC wire codec and no fabricated PPS data. [Remote host #45056804347](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056804347) **SUCCESS** after static guard repair. [Boat host #45056804415](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056804415) was checked and completed **SUCCESS**, including the GNSS epoch test and hostile preflight.

**Physical states unchanged:** R30H-7 12 GNSS/PPS gates NOT_RUN; R30H-4 10 probe mappings NOT_READY; R30H-3 16 STOP gates NOT_RUN; R30H-1 22 module signoffs NOT_RUN, original R30H 22 RF scenarios NOT_RUN; R30A independent current-zero safety gates OPEN. Official Boat VER014 / Remote VER028 frozen; no actuator authorization. **Next R30H-8:** inspect real GNSS UART mode/PPS pin/logic level, commission RF-only pairing and measure UTC phase / STOP latency against a single independent external clock before considering precise timestamp calibration.

## R30H-7 continuation — practical Remote GPS UTC display, host regression, unsigned physical clocks (2026-11-22)

**Source implementation committed to `hardware-ready-dual-radio-r1`:** Boat M100 PRO → GNSS validation → Boat ESP32-S3 `CLOCK_REALTIME` (only behind physically signed sensor profile); a low-prio…146 tokens truncated…43 match repository readback. Tests wrong sequence/epoch-generation, unauthenticated, pre-offer/replay, timeout, unstable spacing, stable proof and wraparound. This is isolated evidence logic, not cryptographic packet/PHY test.
- [badc0d9](https://github.com/vankatad4-hue/BaitBoat-Update/commit/badc0d914ad91bde9c1eeb9ced32692cd529af43): lifecycle workflow adds trigger paths and strict compile/run for recovery regression. New CI execution pending.

Next W8.4b: verify latest CI by exact revision/run ID, fix integrated failures; audit existing RADIO_MSG_LINK_PROBE wire semantics before binding a signed correlated primary-only challenge/echo to mock peer, TX scope and application. Ensure STOP preemption, preserve backup pacing and outcome, revoke backup generation on qualified recovery without restoring movement, preserve RTH and terminal mission state. Add hostile/unsafe STATUS and timeout tests, verify both PlatformIO targets. Physical NOT_RUN, production Legacy-only, workers/upload locked, Boat VER014 / Remote VER028 unchanged. Append updates below.

---

## Active continuation — R30H-124W8.4b (2026-11-25)

Exact CI combined statuses for badc0d9, 810286b and 6c9397c returned empty lists; latest integrated builds/tests UNVERIFIED. Existing frame header reserves RADIO_MSG_LINK_PROBE; repository-wide search timed out, so compatibility audit of all legacy uses remains open. New tagged payload is experimental mock-only, not a production protocol change.

- [3c6758a](https://github.com/vankatad4-hue/BaitBoat-Update/commit/3c6758ac745295cbb1e77b4c7c43bfa75e4b76c4): new recovery probe wire codec, distinct RC/version tag, challenge/echo direction, nonzero sequence, reserved bytes zero.
- [6bd5434](https://github.com/vankatad4-hue/BaitBoat-Update/commit/6bd54341e5c5a06e40a617133ddd7a936a8acded): mock Boat peer replies with signed primary-only echo after existing HMAC/replay checks; no mission/actuator state change.
- [c542cdc](https://github.com/vankatad4-hue/BaitBoat-Update/commit/c542cdc70345983d9b0b868a1f45ccdb9bfd4728): scoped STOP-safe primary-only TX probe admission, 100 ms local TTL, generic submission denied, completion routed by messageType.
- [2c406fd](https://github.com/vankatad4-hue/BaitBoat-Update/commit/2c406fd52b796ae1eea008034bfe0a35fd3483df): mock application schedules 500 ms primary probes after raw fault clears, while primary remains logically unavailable. Requires authenticated correlated echo evidence; no local ACK/STATUS qualification. Waits for pending backup PAUSE/CANCEL, then revokes backup scope without rearm; preserves existing STOP intent and ACK tracker if present. Invalidates old primary STATUS; fresh primary heartbeat resumes after recovery. Sticky handoff faults do not recover in-place. Provisional gate thresholds unchanged. Historical backup phase not used to authorize motion.
- [6c9397c](https://github.com/vankatad4-hue/BaitBoat-Update/commit/6c9397c10b43a2cfdd54e355e0d29b8f5e82257b): existing W5 primary-loss lifecycle test adds dropped echo despite local ACK, three stable authenticated echoes and STOP/movement-lock preservation. All five source/test changes read back from branch successfully. Test execution NOT_RUN/UNVERIFIED; earlier isolated W8.4a local gate PASS is not integrated coverage.

Next W8.4c: obtain exact lifecycle/target CI results, correct compile/integration failures, test recovery with active backup PAUSE and CANCEL outcomes, missing/hostile echoes, STOP preemption, fault reassertion, sticky queue fault, rollover and unsafe battery/RTH. Verify legacy LINK_PROBE compatibility before real Boat endpoint binding; then finish neutral retry/temporary override and production dual-core migration. Physical NOT_RUN, no real radio worker activation or upload, Boat VER014 / Remote VER028 unchanged. Append updates below.

---

## Active continuation — R30H-124W8.4c (2026-11-25)

W8.4b exact-revision combined status for 6c9397c remains empty; integrated CI UNVERIFIED. Source audit found a risk of fast primary recovery traffic overtaking delayed backup feedback in shared sequence/replay handling, and a historical-result loss when backup authority is revoked.

- [1407d09](https://github.com/vankatad4-hue/BaitBoat-Update/commit/1407d096a79f108a623362da9ff0eebf522edae1), [05286dc](https://github.com/vankatad4-hue/BaitBoat-Update/commit/05286dc8bfbde313f4dbf7c20fcef91f75c69be7), [5954300](https://github.com/vankatad4-hue/BaitBoat-Update/commit/5954300c63f8ae1539ad3379d0b4a6e105d6ced4): mock recovery probes deferred while backup mission is pending/in flight; new backup requests deferred during outstanding primary probe/echo window. Probe echo correlation is checked before shared replay counters are advanced. Retains separately labeled historical authenticated backup feedback across authority revocation/recovery/STOP, clears on session reset; no motion permission. This reduces probe/mission overlap; other cross-link sequence ordering still needs audit.
- Strict local C++17 gate regression PASS (exit 0, -Wall -Wextra -Werror); local modified gate blob 75d699e8679f1d918e96d3b83f93a6e1b2cde9e6 matches repository. This does not establish full app or target compilation.
- [7acb742](https://github.com/vankatad4-hue/BaitBoat-Update/commit/7acb7420be362218ee863d094d0723b842476783): existing W5 integrated regression extended for raw primary recovery during pending PAUSE and CANCEL, tampered echo despite local ACK, historical CANCEL acceptance preserved across STOP/recovery and cleared on retirement. Execution UNVERIFIED.
- [6031c8f](https://github.com/vankatad4-hue/BaitBoat-Update/commit/6031c8f89b5e8fbca54dbe8f49468554f590d816): lifecycle triggers include recovery wire codec. Source, test and workflow blobs read back successfully.

Next W8.4d: obtain exact workflow results and correct full integration failures; test primary STOP priority during recovery, reasserted faults, sticky queue faults and backup safety-return, audit cross-lane ordering beyond recovery probes. Verify legacy LINK_PROBE compatibility before actual Boat binding; confirm physical drivers and complete neutral retry/temporary override. No production activation, physical timing NOT_RUN, upload locked, Boat VER014 / Remote VER028 unchanged. Append future updates below.

---

## Active continuation — R30H-124W8.4d (2026-11-25)

- [62dcaa6](https://github.com/vankatad4-hue/BaitBoat-Update/commit/62dcaa62bbfc0232b9ea364419162b757985c92c): expose original primary STOP retry eligibility; retain original 2.5 s deadline and 8-reservation budget.
- [53f70d3](https://github.com/vankatad4-hue/BaitBoat-Update/commit/53f70d386e02e971a7b62a91b4f45a67624b9f23): raw-available but logically faulted primary can service eligible STOP retries ahead of recovery probes. During recovery accept only current authenticated STOP ACK/stopped STATUS or correlated probe echo; restricted STATUS cannot authorize CLEAR/movement. Reset probe evidence when STOP confirmation advances generation. Existing raw fault reassertion clears proof accumulation. Already admitted RF cannot be retracted.
- [3531825](https://github.com/vankatad4-hue/BaitBoat-Update/commit/35318255b9d2497e8bc7fae6ec534f6481356fa8): integrated W5 regression adds new STOP 21 preempting admitted probe, late old-generation completion/echo, primary STOP confirmation while still logically faulted, reasserted raw fault, fresh recovery proofs, retained historical CANCEL and movement lock.
- All three changed blobs verified by readback. Exact 3531825 combined status empty; integrated regression/target CI UNVERIFIED. Re-ran existing strict C++17 isolated gate regression locally: exit 0 PASS, header 75d699e8679f1d918e96d3b83f93a6e1b2cde9e6 and test c1b4ba745cc2408b9696bebbca99b208e05ee043 match saved revisions; this is not execution of new integrated test. No full PlatformIO run.

Next W8.4e: verify lifecycle and target CI, resolve integration failures, finish sticky queue-fault and unsafe-battery/safety-return regressions. Audit remaining shared monotonic cross-link sequence ordering, including STOP/heartbeat and physical admission timing; do not weaken replay protection. Confirm legacy LINK_PROBE compatibility and real Boat binding before production migration. Neutral retry and temporary override remain. Production Legacy-only, workers/upload locked, physical NOT_RUN, Boat VER014 / Remote VER028 unchanged. Future updates append below.

---

## Active continuation — R30H-124W8.4e (2026-11-25)

- [b8b197a](https://github.com/vankatad4-hue/BaitBoat-Update/commit/b8b197ad02edc4a79b0a07f92ea3cf5ac0868923): experimental Remote app latches authenticated unsafe backup status/phase until scope revocation, including low/unknown battery, stopped/disabled state, failsafe and safety return. Later healthy snapshots in same drain cannot undo it. Reject pre-transfer STATUS from authority snapshot. No production activation.
- [9ccfc86](https://github.com/vankatad4-hue/BaitBoat-Update/commit/9ccfc862dda5656a382cb537e227bd342b80c703): mock peer synthetic battery percentage and safety-return injection; reject new ordinary mission requests in those unsafe conditions. STOP remains separate.
- [e8d40f0](https://github.com/vankatad4-hue/BaitBoat-Update/commit/e8d40f0a764f2e05d011636e42266a03027e1788): integrated regression includes unsafe then healthy backup snapshot in one drain, revocation, real mock handoff queue overflow on each lane and sticky fault rejection. Execution UNVERIFIED.
- [1a81ad9](https://github.com/vankatad4-hue/BaitBoat-Update/commit/1a81ad9d8fe3e1a1b2c91515d4be16153b2ddb4f): focused backup timeout/authority regression compiled and ran locally with C++17 -Wall -Wextra -Werror, exit 0. Tests 2350 ms completion boundary, wrong ticket, late feedback, accepted/rejected preservation and denial/revocation on low battery, safety return and stale backup. Exact local ledger and test hashes match saved blobs 1e92206545a7d9068a897aed893dfde9470d78be and 319745c9f06cd6520da5b709247f623e29cf96b1. Local wire-header copy hash 2c4ff18 differs from current repo c3eaa6e; local PASS is not exact full-revision proof.
- [534b2dc](https://github.com/vankatad4-hue/BaitBoat-Update/commit/534b2dc70a0848885122f8fa65f8417b4280df6c): lifecycle CI includes new focused test. All five modified/new files verified by GitHub readback. Exact workflow combined status empty; full CI and PlatformIO remain UNVERIFIED.

### Next — R30H-124W8.4f
Close exact-revision integrated CI and compile failures. Resolve remaining shared monotonic sequence risk across primary STOP/heartbeat and delayed backup packets, with explicit authentication, per-link freshness, cross-link command deduplication, and no replay weakening. Test mock safety-return injection end to end (currently ledger-level coverage and injection only). Audit real Boat LINK_PROBE compatibility before binding. Finish neutral retry and temporary override, then production application migration. Physical NOT_RUN, Legacy-only production, worker/upload locks unchanged, Boat VER014 / Remote VER028 frozen. Append future updates below.

---

## Active continuation — R30H-124W8.5a / W8.4f (2026-11-25)

User approved faster LoRa backup, retain nRF24L01+ PA/LNA primary, improve UART and adaptive airtime scheduling before dual-core activation. No hardware substitution authorized yet. Existing E22-900T22S software profile is provisional; exact module purchase/revision must be confirmed. Manufacturer manuals support 115200 baud UART and 62.5 kbps candidate RF rate; current REG0 0x67 already selects that RF rate. Candidate 115200 8N1 register 0xE7 requires actual module and both host interfaces verified, configuration-mode readback, runtime transition and RF bench. No UART or RF register changed. 868.125 MHz channel and 1% budget provisional; EU 2025/105 and Bulgarian CRC short-range-device rules require occupied bandwidth, ERP and access conditions verified. Direct SPI SX1262 module candidate offers finer tuning and FSK; investigate 869.4–869.65 MHz conditions before hardware choice; do not assume wideband LoRa fits 250 kHz sub-band. Sources: https://manualzz.com/doc/69984417/ebyte-e22-900t22s-user-manual ; https://www.semtech.com/products/wireless-rf/lora-connect/sx1262 ; https://crc.bg/files/_bg/Prilojenie_2.1._non-specific_short_range_devices.pdf ; https://eur-lex.europa.eu/eli/dec_impl/2025/105/oj .

- W8.5a: d203b63/478213d, a949dd9/e9f1eda: matching Boat/Remote lora_airtime_policy.h, dormant owner-only budget policy, candidate 500 ms urgent interval and 10% of allowed hourly airtime reserved for emergency traffic, conservative rolling bucket expiry after possible TX end, no refund for uncertain writes, no reconfigure reset, uncommissioned denied, quiet-hour fallback on unknown reboot history. No claim of legal compliance or real transmission timing. c7824e2 focused regression and 32f1b60 lifecycle CI compile/run against each endpoint header and compare copies. Local strict C++17 regression PASS exit 0 after final constants refactor; final policy blob 0197c16555bd11d61a0b0cf619752f6bd5055596 and test 82ebd03eb1b8148c68e44b0eb5d0f9457ec78929 match commits.
- 8e31b07/1feb606/316864d/7db2d59/9925d2a: centralized unchanged 25 ms estimate, 36000 ms hourly allowance and 3000 ms baseline gap in both E22 headers and Remote async control, handshake and backup mission ledger. Other legacy/PHY timing call sites still need inventory. Adaptive scheduler not connected to live driver; physical and application admission must share policy, priority classes must come from authenticated owner, emergency cannot exceed legal budget, avoid erasing history on restart. Existing transmission behavior unchanged.
- W8.4f continued in 2281f43 and fa6ae30: newly authenticated, per-lane monotonic but cross-lane overtaken unsafe backup STATUS/phase may only revoke backup scope; cannot accept positive feedback, refresh authorization or alter cross high-water. Regression simulates overtaken low-battery warning followed by healthy snapshot. Integrated execution UNVERIFIED; remaining STOP/heartbeat and positive feedback ordering audit open.

Next W8.5b: confirm exact CI runs and fix integration failures; inventory remaining fixed timing, build opt-in fast UART/airtime admission adapter with explicit approved profile and measured worst-case airtime, preserve STOP priority and 10-second dual-link-loss RTH; test driver busy, uncertain writes and no starvation. Compare direct SPI SX1262 alternatives against confirmed hardware and Bulgarian rules. Continue W8.4f shared ordering/actual Boat probe compatibility, neutral retry/temporary override and real dual-core migration. No physical tests, production Legacy-only, upload/worker locks retained, Boat VER014 / Remote VER028 unchanged. Append below.

---

## Active continuation — R30H-124W8.5b (2026-11-25)

- 2d7bf6b/f40a394 and 9e9bf94/f900342: mirrored E22AdaptiveAdmission wrapper, explicit commissioned policy/driver identity and verified RF-tail guard required. Reserve before possible write; busy preflight no charge; known driver no-write rejection retains conservative charge and retires request; uncertain write or transport fault locks seam and retains active reservation indefinitely until an independently safe commissioning/reset process. Local AUX readiness is not RF completion/ACK. Existing driver duty budget remains an additional restriction.
- 6686b2e/8ce8a99: mirrored E22UartProfile compile-time contract: setup 9600 8N1, candidate runtime 115200 8N1, REG0 0x67 -> 0xE7 changes only baud bits, 32-byte UART serialization ceiling 34 ms -> 3 ms. Requires actual module, host baud, register readback, normal-mode verification and approved RF profile. No actual UART transition or radio register write implemented. E22 manual: https://manualzz.com/doc/69984417/ebyte-e22-900t22s-user-manual .
- 39585b0/93bbd0e: focused mock regression compiled and executed locally C++17 -Wall -Wextra -Werror, exit 0 after correcting test expectation for conservative bucket retention. Final tested hashes match saved policy 0197c16555bd11d61a0b0cf619752f6bd5055596, wrapper f547e3881cdcef947f6123835c4ff645fbe3512f, UART profile ef0b5c74ade83c68af248d6d7e682a9d5b850596 and regression d0b5a9221392f9613e19ca3afd0182c0a33e2ab5. Synthetic 20 ms tail only, NOT measured.
- 5fdf78e: lifecycle CI compares both endpoint copies and builds/runs portable regression against each endpoint.
- 14b447d/313e70b: mirrored existing E22PhyAdapter opt-in constructor routes TX admission and conservative completion through adaptive seam, requires trusted owner classifier and matching driver. Legacy constructor behavior retained; actual worker instantiation still unchanged. Source blob 33013b031e8709eb7d61388b3e43c0fca78bef53 verified readback on both endpoints. 4b311eb/6757482: existing E22 adapter queue regression extended for exhausted routine budget, STOP latch generation revocation, reserve availability and delayed completion. Integrated compile/test NOT_RUN locally and CI UNVERIFIED; latest combined-status lookup 4b311eb returned empty.
- Hardware comparison: Ebyte E22-900M22S direct SPI/SX1262 (850–930 MHz, surface-mount module requires ready-made carrier), Waveshare Core1262-868M SPI/SX1262 (requires carrier/connector check), existing UART E22 candidate. SX1262 up to 62.5 kbps LoRa/300 kbps FSK at chip level, neither implies compliant continuous traffic. Direct SPI adds CS/BUSY/DIO1/reset ownership and shared SPI arbitration; no replacement chosen. Sources: https://www.ebyte.com/product/435.html ; https://www.waveshare.com/wiki/Core1262-868M ; https://www.semtech.com/products/wireless-rf/lora-connect/sx1262 ; https://crc.bg/files/URChS/RChS/Pravila_svobodno_polzvane/Prilojenie_2_1_non_specific_short_range_devices.pdf . Exact occupied bandwidth, legal ERP, channel access, supply and ready-made carrier required.

### Next — R30H-124W8.5c
Verify exact lifecycle/target CI, fix integrated regression failures. Implement real owner-classified traffic metadata and application-side shared adaptive admission (do not simply shorten 3000 ms constants); resolve persistent budget across reboots and remaining driver duty-bucket limitations. Plan actual 9600 config-mode -> 115200 runtime host/bridge transition/readback with explicit locks and fallback; measure worst-case packet airtime and RF-tail delay before activation. Resolve W8.4f cross-link ordering/real Boat recovery, neutral retry and override, then production dual-core migration. nRF24 primary, both-radio-loss RTH 10 s unchanged. Physical NOT_RUN, Legacy-only, workers/upload locked, Boat VER014 / Remote VER028 unchanged. Append future updates below.

---

## Source consolidation pass 1 — before R30H-124W8.5c (2026-11-25)

User requested shrinking the repository source count and reviewing Rxx milestone filenames before continuing. Full recursive Git tree at a555ad5: 1286 tracked blobs; Boat/source 166 and Remote/source 168 (includes non-code README/previews), 38 exact corresponding Boat/Remote source mirrors and 66 milestone-named firmware source paths. No full local checkout (DNS failure); PlatformIO not installed locally.

- [ed7d570](https://github.com/vankatad4-hue/BaitBoat-Update/commit/ed7d570e73232b05858310c15ffdf2ee923652c4): merge LoRa airtime, adaptive E22 admission and UART profile headers into lora_link_policy.h in both endpoint trees, preserving contents/guards and baseline settings. Two LoRa tests renamed by function.
- [61ee0d0](https://github.com/vankatad4-hue/BaitBoat-Update/commit/61ee0d059387123568513401c8ccb9ba8d69eb6c): merge Remote primary recovery gate and probe codec into remote_primary_recovery.h; rename recovery and backup-timeout tests. Updated known includes and lifecycle trigger/test paths. Atomic trees and fast-forward branch update, no force. Recursive candidate tree verified: 1281 blobs, Boat/source 164, Remote/source 165; removed paths absent; no release or hardware changes. Both new LoRa headers identical blob 8f0e22e40564fc5ee68e06ed21141b7829bafcaa; recovery header d386186b7bd0ae8af16da730edaf55753c976a48.
- Local strict C++17 recovery gate, LoRa airtime and adaptive admission regressions PASS against exact candidate header/test hashes. Backup timeout PASS with exact ledger/test hashes but local mission_control_wire.h 2c4ff18 differs from repository c3eaa6e; not exact full-revision evidence.
- Exact CI at 61ee0d0: source inventory [45658384712](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45658384712) PASS; packaging [45658384641](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45658384641) PASS. PlatformIO [45658384583](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45658384583) failed preflight stale EST_AIRTIME_MS literal (neither target compiled). Boat host 45658384579 and Remote host 45658384772 failed timing simulator extraction of same literal. Lifecycle 45658384674 failed missing RadioSessionCounter declaration in W7 backup transport test. Mock target 45658384589 and bench 45658384577 in progress at inspection. These are actual exact-revision workflow results, not combined-status summaries.
- [ad1e9e7](https://github.com/vankatad4-hue/BaitBoat-Update/commit/ad1e9e7423340992e5fd14eb1954a399b77f8ec9) and [6796a40](https://github.com/vankatad4-hue/BaitBoat-Update/commit/6796a403832ca115f9c53d7d76668b92f27e8a50): preflight and RF timing simulator verify consolidated alias, matching endpoint policies and unchanged provisional 25 ms / 36000 ms baseline. All RF signoff locks remain zero. [48976b8](https://github.com/vankatad4-hue/BaitBoat-Update/commit/48976b8f50ee025fe8c31d8ab2e862c8500b9e33): explicit radio_session_v2.h include in W7 regression. Latest retry runs 45658604629 (PlatformIO), 45658604522 (Remote host), 45658604704 (lifecycle) in progress; ZIP 45658604557 cancelled. No new PASS asserted.
- [ba3b9dd](https://github.com/vankatad4-hue/BaitBoat-Update/commit/ba3b9dd3c034ed779b8d60614c1fc7b5c68e543b): existing source inventory now reports milestone-named source paths with textual references in active code, tests, tools, PlatformIO and workflows, and rejects retired merged/renamed filenames there. Audit execution on this revision pending. No additional report file added to repository.

### Remaining source cleanup
Do not bulk delete Rxx headers or tests solely based on name. Examples for later dependency-aware rename: boat_r30h18_stop_ack_outbox.h -> boat_stop_ack_outbox.h; r30h118_spsc_queue.h -> radio_spsc_queue.h; r30h120_handshake_lane.h -> radio_handshake_lane.h; r30h123_owner_link.h -> boat_radio_owner_link.h; r30h17_stop_confirmation_gate.h -> stop_confirmation_gate.h. Keep milestone IDs in test descriptions/history, not new implementation filenames. Review groups of owner/worker/transport helpers for cohesive consolidation, retain separate tests and bench entry points until migration acceptance. Remaining exact mirrors should only move to common canonical source after standalone Boat/Remote Arduino and PlatformIO package generation, tests and include paths support it. Historical docs and releases retained intentionally; no blanket archive/delete.

Next: verify latest CI and inventory report; fix any stale references and actual compile/test failures. Continue source cleanup in dependency-aware batches before W8.5c if requested; W8.5c and W8.4f remain pending. nRF24 primary, 10 s both-radio-loss RTH, software-only safety, faster UART/adaptive activation locked; production Legacy-only, physical NOT_RUN, upload locked, official Boat VER014 / Remote VER028 unchanged. Append future progress below.

---

## Source consolidation pass 2 — before R30H-124W8.5c (2026-11-25)

Corrected pass-1 CI verified: PlatformIO Boat+Remote 45658604629 PASS; Boat host 45658642719 PASS; Remote host 45658604522 PASS; lifecycle 45658604704 PASS; source inventory 45658643911 PASS; package 45658732933 PASS. Retrieved exact 389f9875 source snapshot from packaging artifact 15044610697 and verified SHA-256 309f166187455a8741d60dd667be8db42f11b19f0e1b3186eb51b073aa7db7fa against accompanying checksum; this provides a complete local source tree despite direct Git checkout DNS limitation. PlatformIO remains unavailable locally; target compile uses CI.

- [f4ccf12](https://github.com/vankatad4-hue/BaitBoat-Update/commit/f4ccf12bcec5b6d46c3ccc173cb286aa8939f820): 19 Boat headers from R30H-118/123 consolidated into four descriptive headers: boat_radio_transport.h (7), boat_radio_phy.h (4), boat_radio_owner.h (5), boat_radio_services.h (3). Preserve original classes/namespaces, ordering, guards and logic; update includes, workflow trigger paths, regression and stale filename audit. All 18 modified/new blobs exactly match local tested candidate; 19 old paths absent; branch fast-forward. Removed 15 files. Exact CI: Boat host 45659895409 PASS, lifecycle 45659893832 PASS, inventory 45659893876 PASS, package 45659893855 PASS; PlatformIO 45659894000 and mock target 45659893875 in progress at inspection.
- [338529b](https://github.com/vankatad4-hue/BaitBoat-Update/commit/338529b4b200ff7cd715179782d2de76f909aa67): merge handshake/PHY service/lifecycle into boat_radio_worker_policy.h (3), physical worker/task into boat_radio_physical_worker.h (2). Rename five source files by role: boat_radio_mock_task.h, boat_radio_mock_bench.cpp, boat_dual_phy_mock_bench.cpp, boat_radio_physical_compile.cpp, boat_radio_application.h. Adjust PlatformIO filters and mock/lifecycle workflow paths without changing environment IDs or diagnostic locks. All 14 modified/new blobs match local candidate, 10 retired paths absent; fast-forward. Additional 3-file reduction. Final exact CI run list initially empty, pending verification.
- Local on complete source snapshot after BOTH batches: source inventory PASS (301 firmware code files; 1 review-only example header); platformio source layout PASS; unified project audit PASS; strict C++17 completion gate, PHY adapter, SPSC queue and handshake cancellation tests PASS; complete R30H-94 lifecycle host workflow shell steps PASS. First batch also passed radio preflight locally. No real target compile or hardware tests executed locally.
- Tree counts verified: 1263 tracked blobs (1286 before pass 1); Boat/source 146, Remote/source 165 = 311 tracked directory files (334 before pass 1); 301 actual .h/.cpp/.c/.ino files. Milestone-named firmware source paths 66 -> 37; 29 old milestone names removed in pass 2. No test case intentionally removed. Historical documentation, release artifacts, hardware configuration and namespace/compile macro identifiers retained.

Next cleanup pass: verify exact 338529b CI, fix regressions before more moves. Rename remaining 37 milestone-based source paths in dependency-aware batches using full snapshot/audit; consolidate remaining small safety/telemetry modules where appropriate. Plan canonical Common source and compatible standalone ZIP staging before eliminating endpoint mirrors. Do not remove test-only or physical-commissioning guards merely to reduce count. Continue W8.5c only after source cleanup validation; W8.4f still pending. Production Legacy-only, upload/worker locks retained, physical NOT_RUN, nRF24 primary, 10 s both-radio-loss RTH, Boat VER014 / Remote VER028 unchanged. Append future progress below.

---

## Source consolidation pass 3 — before R30H-124W8.5c (2026-11-25)

Pass 2 exact-revision 338529b CI now verified: PlatformIO Boat/Remote 45660194000 PASS, mock targets 45660194107 PASS, dual-core bench 45660193984 PASS, Boat host 45660193816 PASS, lifecycle 45660193864 PASS, inventory 45660193785 PASS, packaging 45660193853 PASS. Downloaded complete e7eaa3ba source snapshot from artifact 15044049753, verified its SHA-256 055cbf525e998869e828751ce84afe5b22df9f0eba9aa8766f949e26e18c587a and all 1263 manifest entries.

- [0ee4630](https://github.com/vankatad4-hue/BaitBoat-Update/commit/0ee4630833773a67ed44ee670572f11af7fbc2c1): all remaining 37 milestone-named firmware source paths renamed or merged. STOP ACK outbox, STATUS outbox and primary ordinary TX budget consolidated into boat_stop_delivery.h; Remote STOP retry and correlated ACK/status confirmation consolidated into remote_stop_delivery.h. Preserve existing classes, namespaces, timing, commissioning gates and behaviour. 24 other paths pure blob-preserving renames, 8 renamed headers with internal include updates. Update 95 existing code/test/build/active README/master-status files, plus assembly integration CSV source references; 167 changed paths total (37 removed, 34 added, 96 modified). Historical milestone docs retained for traceability; use mapping below for their old names. No tests intentionally removed.
- Complete local tree SHA calculated from all tracked paths and Git blob bytes: 7ae94b623a9d894a86ec649fe7573844a712ea9b, matches published Git tree exactly. Atomic fast-forward, no force. Final recursive tree: 1260 tracked files; Boat/source 144, Remote/source 164; 308 source-directory files vs 334 originally, including 298 actual firmware code files. 66 -> 0 milestone-named firmware source paths. Inventory still shows 144 milestone-named test paths, 36 byte-identical cross-endpoint groups, one explicitly review-only tracker sensor profile example, zero retired-name references in audited active code/build files.
- Local strict workflow regression coverage: Remote host 38/38 run steps PASS; complete lifecycle host workflow PASS; module-only hardware workflow 6/6 PASS; Boat host 91/91 run steps PASS across initial run and restart at step 73 after fixing assembly CSV's three stale source references. Static inventory, PlatformIO source layout, radio preflight, unified project audit PASS. No physical acceptance; no local PlatformIO target compiler.
- Exact Pass 3 CI initiated: PlatformIO [45661604915](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45661604915), lifecycle [45661604960](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45661604960), Remote host 45661604991, mock target 45661604951, dual-core bench 45661605067, ZIP 45661604999, queued at inspection. No latest CI PASS claimed until execution completes.

### Pass 3 source filename crosswalk

| Retired basename | Current basename |
|---|---|
| boat_r30h18_stop_ack_outbox.h, boat_r30h19_status_outbox.h, boat_r30h21_primary_tx_budget.h | boat_stop_delivery.h |
| r30h15_primary_stop_retry.h, r30h17_stop_confirmation_gate.h | remote_stop_delivery.h |
| boat_common_bus_feedback_r30c.h | boat_common_bus_feedback.h |
| boat_common_bus_readonly_port_r30d.h | boat_common_bus_readonly_port.h |
| boat_pin_assignments_r30h32.h | boat_pin_assignments.h |
| boat_r23_gpio_connection_contract.h | boat_gpio_connection_contract.h |
| boat_r29_shared_bus_contract.h | boat_shared_bus_contract.h |
| boat_r30e_fault_status.h | boat_fault_status.h |
| boat_r30g_optional_diag_budget.h | boat_optional_diagnostic_budget.h |
| boat_r30h26_output_off_feedback_guard.h | boat_output_off_feedback_guard.h |
| boat_r30h27_feedback_provenance_audit.h | boat_feedback_provenance_audit.h |
| boat_r30h2_local_trace.h | boat_local_stop_trace.h |
| boat_r30h30_software_output_boundary.h | boat_software_output_boundary.h |
| boat_r30h9_marker_config.h | boat_diagnostic_marker_config.h |
| boat_shared_supply_fault_guard_r30b.h | boat_shared_supply_fault_guard.h |
| ekm014_logical_interface_r16.h | ekm014_logical_interface.h |
| ina226_voltage_candidate_r26.h | ina226_voltage_candidate.h |
| ina231_acquisition_r28.h | ina231_acquisition.h |
| ina231_arduino_wire_r28.h | ina231_arduino_wire.h |
| ina231_voltage_contract_r27.h | ina231_voltage_contract.h |
| mcp23017_joint_boot_audit_r24.h | mcp23017_joint_boot_audit.h |
| premade_module_output_r15.h | premade_module_output.h |
| r30h10_gpio_test_profile.h | gpio_test_profile.h (both endpoints, distinct contents) |
| r30h6_utc_marker_policy.h | utc_marker_policy.h (both endpoints) |
| r30h9_marker_contract.h | diagnostic_marker_contract.h (both endpoints) |
| r30h12_i2c_wire_budget.h | i2c_wire_budget.h |
| r30h3_stop_trace.h | remote_stop_trace.h |
| r30h7_utc_clock_ui.h | utc_clock_ui.h |
| remote_pin_assignments_r30h32.h | remote_pin_assignments.h |
| remote_r30h9_marker_config.h | remote_diagnostic_marker_config.h |
| sc16is750_fifo_budget_r30h.h | sc16is750_fifo_budget.h |

Next: verify 0ee4630 CI. Source filename cleanup objective complete. Common canonical source consolidation remains optional further structural pass (36 exact mirror groups); requires packaging/staging plan that keeps each Boat/Remote ZIP independently buildable, updates include search paths/host tests/Arduino reference, and preserves matching protocol files. Test filenames remain historical and can be renamed by function in a separate dependency-aware pass; do not delete evidence or test cases. After CI, resume R30H-124W8.5c adaptive LoRa ownership/UART integration, with W8.4f ordering and real Boat recovery pending. nRF24 primary, 10-second both-radio-loss RTH, software-only safety, production Legacy-only, physical NOT_RUN, workers/upload locked, Boat VER014 / Remote VER028 unchanged. Append future progress below.

---

## Source consolidation pass 4 — Common source architecture (2026-11-25)

Pass 3 exact revision 0ee4630 CI verified: PlatformIO both endpoints 45661604915 PASS; mock targets 45661604951 PASS; dual-core bench 45661605067 PASS; Boat host 45661605094 PASS; Remote host 45661604991 PASS; lifecycle 45661604960 PASS; inventory 45661604961 PASS; ZIP 45661604999 PASS.

- [04cc9a2](https://github.com/vankatad4-hue/BaitBoat-Update/commit/04cc9a20db2d53c70907a47af1cdf5702cc6f4fd): move all 36 byte-identical Boat/Remote source pairs into one canonical Common/source tree (original Git blobs retained). 72 tracked endpoint source copies removed; 36 canonical source files added. Common/stage.py materializes endpoint copies, records hashes, refuses modified generated files/collisions, removes verified obsolete copies and supports --check. Generated copies and manifests ignored by Git, VS Code explorer uses excludeGitIgnore; shared root added to workspace. Stage before host/Arduino reference builds and add Common path triggers in 13 workflows; both PlatformIO environments have pre-stage script. Root audit and host entrypoints stage automatically. Full project snapshot is canonical and Git-tracked only; standalone endpoint ZIPs contain the endpoint plus sibling Common and staged copies for reference tooling. Extract entire ZIP, not just Boat/Remote folder. No hardware or release policy altered.
- Tracked repository 1260 -> 1226 after migration; combined source directory files 308 -> 272 (Boat 108, Remote 128, Common 36), actual canonical firmware code files 298 -> 262. Original total 334 source-directory files -> 272, reduction 62/334 (18.6%); 0 milestone-named firmware source paths. Build working roots still materialize the 72 ignored shared copies by design.
- Local verified: Boat host 92/92 run steps, Remote host 39/39, lifecycle full host, queue stress, interface gates 26/26, module-only 7/7, project/staging tests 7/7, static layout, source inventory and radio preflight PASS; both endpoint archives independently extracted and checked without other endpoint. No local PlatformIO executable.
- Exact 04cc9a2 CI: inventory 45662757449, ZIP 45662757477, lifecycle 45662757380, Remote host 45662757346, Boat host 45662757467, transport queue 45662757376 PASS. Target 45662757368, mock 45662757517 and bench 45662757493 failed at SCons pre-script because __file__ is absent.
- [1613ba2](https://github.com/vankatad4-hue/BaitBoat-Update/commit/1613ba29413a26ace5d09c4b196a76a7e94f94cd): SCons resolves root via imported env PROJECT_DIR instead of __file__; CLI path unchanged. Add no-__file__ fake SCons regression. Both changed blobs match tested local source. All 8 project/staging tests PASS locally. Exact corrected CI: lifecycle 45663292577, package 45663292405, Remote host 45663291991, inventory 45663291859, queue 45663292073 and Boat host 45663291870 PASS. PlatformIO 45663291903, mock 45663291831 and bench 45663291844 in progress at inspection. New target compilation not yet claimed PASS.

## R30H-124W8.5c — increment 1: owner-classified adaptive LoRa (2026-11-25)

- [597d31d](https://github.com/vankatad4-hue/BaitBoat-Update/commit/597d31d804148eff805f6b99ad1a3a0a63f20c7c): actual RemoteAsyncTx emits local TxTraffic metadata only after existing session/owner/generation and STOP/mission scope checks. No changes to RF wire format (32-byte authenticated frame). E22PhyAdapter default adaptive classifier accepts only owner-tagged, structurally valid Remote-to-Boat routine HELLO/PROOF/heartbeat, authorized backup PAUSE/CANCEL and current STOP; denies unclassified or inconsistent wire shape. The existing generation gate remains before PHY admission. Physical Boat reply owner is not yet connected to this classifier; no physical worker activation.
- LoRaOwnerTiming is an immutable pacing hint derived from the same commissioned profile; default 3000 ms if adaptive binding/profile is not valid. In isolated mock only, candidate 500 ms urgent interval for STOP and backup PAUSE/CANCEL, routine/handshake stays 3000 ms, preserve final mission feedback window 3000 ms, existing retry budgets, deadlines and 250 ms admission TTL. Core 1 owner does not mutate or bypass PHY airtime ledger. Authenticated mock bench explicitly binds a synthetic commissioned profile, adaptive admission and synthetic 20 ms tail; no real UART or RF. Production legacy schedules unchanged.
- New lora_owner_priority_test.cpp runs real RemoteAsyncControl/RemoteAsyncTx + adaptive E22 PHY against mock driver with synthetic 50 ms allowance and 25 ms reserve. Validated owner STOP at 500 ms after local completion vs prior 3000, no duty override after budget exhausted, rejects missing/wrong traffic class and START on backup, allows CANCEL classification, retry spacing and retained final feedback window. Existing W7 regression verifies actual owner tags. Strict C++17 test PASS, full local lifecycle workflow PASS, all 11 changed/new blob hashes match exact tested candidate. Latest source count remains 262 canonical firmware code files; one new test increases total tracked files to 1227.
- Exact W8.5c CI started; at inspection PlatformIO 45663467915 pending and Boat host 45663468071 queued; latest integrated/target build still UNVERIFIED. No physical measurements.

### Next — R30H-124W8.5c.2
Verify exact corrected Common staging and W8.5c CI; fix any compiler/test failures before further migration. Implement explicit locked 9600 config-mode -> candidate 115200 runtime UART transition with host/SC16 bridge configuration/readback and failure recovery, measured RF-tail/airtime approval, persistent budget or proven quiet-hour restart, shared admission across real owner/driver and Boat response traffic. Review the existing driver duty buckets, remaining cross-link ordering and real Boat LINK_PROBE binding (W8.4f), neutral retry/temporary override, then dual-core production migration. Faster LoRa is simulated only. nRF24 primary; 10 s both-radio-loss RTH; software-only safety; physical NOT_RUN; production Legacy-only, workers/upload locked; official Boat VER014 / Remote VER028 unchanged. Append future progress below.

---

## R30H-124W8.5c.2 — increment 1: locked UART commissioning transition (2026-11-25)

- Exact W8.5c revision 597d31d CI verified: dual-core bench 45663467875 PASS; Boat host 45663468071 PASS; transport queue 45663467902 PASS; inventory 45663468191 PASS; lifecycle 45663467925 PASS; Remote host 45663467967 PASS; package 45663468050 PASS; mock targets 45663467974 PASS. Primary PlatformIO compile 45663467915 cancelled; complete production-target proof remains open.
- [8e728d9](https://github.com/vankatad4-hue/BaitBoat-Update/commit/8e728d91bc33fdfccfadbaecadf501396dcaf1ad): extend canonical Common/source/lora_link_policy.h with E22CommissioningPermit and portable E22UartTransition. Offline verified owner, exact module, RF profile approval, host rate verification, isolated/drained port required. One bounded commissioning operation per step, 500 ms per-operation contract / 5000 ms overall scheduler deadline, same port binding. Verify setup mode, 9600 8N1 host, exact full existing profile readback, temporary C2 write of REG0 only (0x67 -> 0xE7), exact ACK and independent full readback, verified 115200 host, normal mode and receive-only fixture evidence. Success remains VerifiedLocked, not application admission. Failure latches FaultLocked and performs no further operations automatically; explicit offline baseline recovery recognizes only exact baseline/candidate full profiles before volatile rollback and repeat readback. No blind fallback, persistent module write, RF test TX or live setting change. Actual bounded physical port operations and isolation evidence still need binding/commissioning.
- SC16 divisor helper rejects nonintegral/unrepresentable values and unsupported rates; 1.8432 MHz divide-by-one candidate gives divisor 12 (9600) or 1 (115200). Actual crystal/prescaler, TEMT and DLL/DLH/LCR readback and bridge RX drain must be verified. Current SC16IS750Bridge::begin remains 9600-only; existing flush checks FIFO vacancy rather than final shift-register drain. Boat UART/Remote bridge implementation pending.
- E22-900T22S mode-2/config-9600 and REG0/temporary C2 details checked against manufacturer manual reproduced at https://manualzz.com/doc/69984417/ebyte-e22-900t22s-user-manual and https://device.report/m/e7ace7355be92a88bf4bff4fce67731f1d004b674f777a85ab2b5d4034673b11.pdf ; SC16IS750 reference https://www.nxp.com/products/interfaces/ic-spi-i3c-interface-devices/bridges/single-uart-with-i2c-bus-spi-interface-64-bs-of-transmit-and-receive-fifos-irda-sir-built-in-support%3ASC16IS740_750_760 . Actual E22 revision still unconfirmed.
- Strict C++17 lora_uart_transition_test PASS: denied prerequisites, exact fast transition, explicit rollback, failure at each of eight operations, wrong full-profile/ACK, timeout across wrap, port substitution and lost isolation. Existing lora_airtime_policy_test and lora_adaptive_admission_test PASS; source inventory, staging check and radio preflight PASS locally. Canonical policy hash c0fee1610aa24cfb1692e752e22a7931ece7a986 and test 51170d452a2d7461a82c5174fb25bae566313039 match committed bytes; new regression added to lifecycle CI. No additional production source file.
- Exact 8e728d9 CI at inspection in progress: PlatformIO 45664129456, mock 45664129539, bench 45664129579, inventory 45664129650, package 45664129952, Remote host 45664129646, queue 45664129338, Boat host 45664129344, lifecycle 45664130059. No PASS asserted for these runs yet.

### Next — R30H-124W8.5c.2 increment 2
Verify exact latest CI and resolve failures; connect checked commissioning port operations to actual Boat HardwareSerial and Remote SC16IS750 using measured crystal/clock and exclusive offline mode/baud/drain/readback. Keep physical admission disabled; no automatic baud fallback or production change. Implement restart quiet-history guard/persistent accounting, real Boat response priority and shared driver budget, verify worst-case RF airtime/tail, complete W8.4f ordering/real Boat probe, neutral retry/override and dual-core production integration. nRF24 primary, 10 s dual-radio-loss RTH, software-only safety, physical NOT_RUN, production Legacy-only, worker/upload locks retained, Boat VER014 / Remote VER028 unchanged. Append below.

---

## R30H-124W8.5c.2 — increment 2: checked UART host operations and restart guard (2026-11-25)

- Exact prior 8e728d9 CI verified: primary PlatformIO Boat+Remote 45664129456 PASS, mock targets 45664129539 PASS, dual-core benches 45664129579 PASS, lifecycle 45664130059 PASS, Boat host 45664129344 PASS, Remote host 45664129646 PASS, queue stress 45664129338 PASS, source inventory 45664129650 PASS, ZIP 45664129952 PASS.
- [c607834](https://github.com/vankatad4-hue/BaitBoat-Update/commit/c607834a6c85a59962fbd45734b8a1015ba3750c): Boat E22UartBoardPort explicitly binds known UART1 in both existing construction sites. Add sticky offline commissioning lock requiring a valid E22CommissioningPermit, active audited port, no outstanding/uncertain TX, and external isolation callback; revoke application admission. Checked host baud operation verifies 8N1 and supported baud via ESP-IDF UART getters, waits for TX completion with bounded tick timeout and additional character guard, checks RX empty and AUX, sets baud through UART driver, verifies readback within 1%, and checks drain again within supplied deadline. No change to existing baseline 9600 startup. Actual ESP32 target compile pending on this revision; hardware drain and clock evidence NOT_RUN. No raw configuration-command exchange or receive-fixture binding yet.
- Remote SC16IS750Bridge adds sticky commissioning lock requiring the I2C owner, valid permit, existing ready bridge, external isolation callback, direction readback, AUX ready and fully drained UART. Blocks normal Stream reads/writes/flush and begin after lock. Common sc16CommissioningSetBaud requires TXLVL=64, LSR TEMT, no LSR RX/error flags, RXLVL=0, LCR 8N1, MCR=0 (divide-by-one) and IER=0; checks actual DLAB before touching aliased DLL/DLH, reads divisor back, restores and verifies normal LCR even after ambiguous bank/write failure where possible. No automatic application restart. Candidate crystal must be independently verified; no baud switch invoked by production. Real mode transition/exact configuration response/fixture binding remains pending. I2C transaction deadlines still depend on actual Wire timeout configuration; no physical 500 ms guarantee claimed.
- Correct pre-existing SC16 IODIR inversion: 0xF4 drove AUX and unused pins as outputs while M0/M1/reset were inputs. New E22_GPIO_OUTPUT_MASK=0x0B (GPIO0,1,3 output; GPIO2 and unused inputs), with IODIR readback and output state check in baseline bridge begin; physical approval flags unchanged. NXP data sheet Rev 7.1 sections 7.8, 8.17/8.18: https://www.nxp.com/docs/en/data-sheet/SC16IS740_750_760.pdf . ESP32-S3 UART driver reference: https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/uart.html .
- Add LoRaQuietRestart one-use conservative restart evidence: a full 3600000 ms quiet interval, observations at most 1000 ms apart, reset on missing sample or interrupted isolation, consume proof before configuring new policy, noncopyable. Caller must independently prove continuous no-RF isolation between samples including last RF tail; sampling alone is not proof. Actual persistent storage or physical isolation binding not implemented; existing mock and legacy admission remain unchanged.
- New Remote/tests/lora_host_commissioning_test.cpp strict C++17 PASS locally: both divisor rates, every injected register access failure, busy shift register despite empty FIFO, nonempty RX, LSR error, prescaler/sleep/invalid clock rejection, DLAB mismatch without alias writes, divisor mismatch and normal-bank restoration, direction mask, UART readback tolerance and quiet-hour rollover/gap/one-use behavior. Existing UART transition, airtime policy, adaptive admission and SC16 FIFO regressions PASS locally; Common stage check, radio preflight, source inventory, PlatformIO layout and unified audits PASS. All eight modified/new firmware/test blobs exactly match local candidate. Concrete Arduino/ESP-IDF adapter methods not executed against hardware or full target locally. Lifecycle workflow includes new regression.
- Exact c607834 CI at inspection: ZIP 45665327148 PASS, source inventory 45665327094 PASS, queue 45665326972 PASS; Boat host 45665326981, Remote host 45665326966, lifecycle 45665327163, PlatformIO 45665327270, mock 45665327054, bench 45665326996 in progress. No new target PASS asserted. Canonical code file count remains 262; one new regression, no new production source file.

### Next — R30H-124W8.5c.2 increment 3
Verify exact latest CI and correct any target/API errors. Complete actual offline commissioning port binding for checked E22 mode GPIO/AUX, exact bounded config response exchange, receive-only fixture verification and explicit recovery under sticky TX lock. Validate Wire transaction timeout and actual crystal/baud/drain with hardware when available. Integrate proven quiet history into real shared driver budget, or implement conservative persistent history; connect Boat response traffic classification; finish W8.4f ordering/real Boat probe, neutral retry/override and production dual-core migration. nRF24 primary, 10-second dual-link-loss RTH, production Legacy-only, physical NOT_RUN, upload and worker locks retained, Boat VER014 / Remote VER028 unchanged. Append future progress below.

---

## R30H-124W8.5c.2 — increment 3: offline UART commissioning binding (2026-11-25)

- Exact prior c607834 CI verified: primary PlatformIO Boat+Remote 45665327270 PASS; mock 45665327054 PASS; dual-core bench 45665326996 PASS; lifecycle 45665327163 PASS; Boat host 45665326981 PASS; Remote host 45665326966 PASS; transport queue 45665326972 PASS; inventory 45665327094 PASS; package 45665327148 PASS. Baseline snapshot c32a2fb from artifact 15045993703 verified SHA-256 116ebbb354aeb5978a38802d28509a7e29c480009cd28131f3b5ed656f06b0ce.
- [1923dc0](https://github.com/vankatad4-hue/BaitBoat-Update/commit/1923dc01db0851291a1fa8ef41f966170b6f172e): extend canonical lora_link_policy.h with E22OfflinePort<Host>, noncopyable, requires existing sticky host lock, exact verified mode, config baud and whitelist (C1 full read, C2 volatile REG0 only; persistent C0 denied). Pre-write RX must be empty, local transmitter idle; exact response length, bounded poll/deadline, ten-ms trailing quiet guard and local transmitter idle before success; reject partial/surplus/stale bytes, missing clock progress or loss of isolation. Fixture arm receives caller-selected nonzero eight-byte token, one use per binding, after empty RX and normal-mode checks. Exact received token required; fixture must be independent, fresh and never transmit using this endpoint. No general RF payload TX permission. Trailing guard is finite, not proof of absence of indefinitely delayed bytes.
- Boat private friend binding: checked M0/M1/reset GPIO/AUX, bounded mode settle, ESP-IDF RX buffered count and nonblocking byte read, uart_wait_tx_done(0), exact short config command direct FIFO write via uart_tx_chars. Existing host baud/drain and sticky commissioning lock reused. Remote private friend binding: IODIR/output state checks, AUX/mode settle, LCR/TEMT/TXLVL/LSR/RXLVL checks, FIFO read and exact short config-only write. Requires preconfigured Wire timeout 1..20 ms, exclusive I2C owner and independent isolation callback; does not change shared Wire settings. Explicit compile-only template instantiation in Boat dual radio port and Remote bridge; no runtime construction or invocation. No physical timing or module-revision confirmation.
- Strict local C++17 lora_offline_exchange_test PASS: full mock fast transition through actual generic binding, one-use fixture, extra/short replies, stalled clock, wrong token, lost isolation, stale RX, persistent write rejection, busy TX, wrong mode and wraparound. Existing UART transition, host commissioning, airtime and adaptive admission tests also PASS (five focused regressions). Common stage check, source inventory, radio preflight, unified audit PASS. All seven changed/new blobs (including CI workflow) match tested/edited local candidate; fast-forward atomic tree. Exact revision CI not yet listed at inspection. No local Arduino/PlatformIO compilation of new concrete methods; target verification pending.
- Remaining limitation: concrete host faults remain sticky, and the existing host lock requires a previously initialized verified port. A safe fresh offline recovery entry point that does not invoke the existing persistent baseline configuration write is still required. Generic transition recovery was tested in increment 1, not physical host recovery. External fixture, isolation and actual clock/AUX/UART evidence remain NOT_RUN. Real quiet-history integration, conservative driver airtime accounting and Boat response priority have not been implemented in this increment. Source count remains 262 canonical firmware code files; one new test.

### Next — R30H-124W8.5c.2 increment 4
Verify exact 1923dc0 CI and correct concrete target issues. Add locked offline recovery entry independent of normal begin (no blind persistent write), prove explicit baseline readback/rollback under fresh fixture and isolation, audit mode/baud/TX drain and I2C deadline behavior. Then implement real owner-only quiet-history admission and Boat response classification; close legacy duty-bucket limitations, W8.4f ordering/real Boat probe, neutral retry/override and production migration. nRF24 remains primary, 10-second both-radio-loss RTH unchanged, software-only safety, Legacy-only production, physical NOT_RUN, worker/upload locks retained, Boat VER014 / Remote VER028 unchanged. Append below.

---

## R30H-124W8.5c.2 — increment 4: independent offline recovery attachment (2026-11-25)

- Exact prior 1923dc0 CI verified: primary PlatformIO Boat+Remote 45667053887 PASS, mock targets 45667053895 PASS, dual-core bench 45667053740 PASS, lifecycle 45667053828 PASS, Boat host 45667054804 PASS, Remote host 45667053833 PASS, transport queue 45667053700 PASS, inventory 45667053728 PASS, packaging 45667053727 PASS.
- [60b07a7](https://github.com/vankatad4-hue/BaitBoat-Update/commit/60b07a7667755a226ec2d1d2f6eb4c09281a0d37): both Boat E22UartBoardPort and Remote SC16IS750Bridge now offer fresh-instance attachOfflineRecovery. Require independent fixture preparation, valid commissioning permit, exclusive offline ownership and live isolation. No normal begin, legacy persistent C0 write, module reset, or blind hardware setup. Boat attaches to already installed audited UART1, checks known GPIO mode/reset, supported baud/8N1, TX drain/AUX and empty RX. Remote read-only preflight checks normal LCR bank, TEMT, TXLVL, empty RX/no errors, MCR/IER, corrected direction mask and known mode/reset/AUX. Failed attachment after taking lock remains sticky; prior application begin attempts cannot enter this fresh recovery path. A fixture-prepared host is a prerequisite, not implemented here.
- Common E22OfflinePort now requires an exact recognized full profile response before any temporary C2 write. Consume the readback proof before attempting the write; invalidate on mode/baud changes or subsequent exchange; reject unknown profile, mismatched ACK or repeat write without fresh evidence. Existing state machine recovery recognizes baseline/candidate and requests baseline only; if already baseline, read twice without write. Remote public mode, direction, state and reset writes are blocked during commissioning; private checked mode transition remains permitted. Application TX remains locked after any recovery success.
- Local exact source candidate (matching 1923dc0 source blob hashes before edits): strict C++17 lora_offline_exchange_test, lora_host_commissioning_test, lora_uart_transition_test, lora_airtime_policy_test and lora_adaptive_admission_test PASS. Extended regressions cover fast->baseline fresh recovery, baseline no-write path, unknown profile, blind/repeated C2 denial, SC16 read-only attach known normal/config modes, incorrect GPIO direction/mode/AUX/register bank and each injected read failure. Common staging, radio preflight, source inventory, PlatformIO layout and unified project audit PASS. All six changed blobs match local candidate; atomic fast-forward. Existing test files extended, no new production or test source file; 262 canonical firmware code files remain.
- Exact 60b07a7 CI at inspection: primary PlatformIO 45667608618 queued, dual-core bench 45667608813 queued; Boat host 45667608577, Remote host 45667608809, package 45667608613, transport queue 45667608626, mock 45667608705, lifecycle 45667608604, inventory 45667608609 in progress. No latest target or physical PASS claimed.
- Remaining: fresh attachment depends on an independently prepared fixture and does not repair unknown host register state. Concrete host attachment and RF isolation have not been physically exercised; 500 ms I2C deadline remains dependent on actual transaction behavior. Real shared airtime accounting and Boat response priority not yet integrated.

### Next — R30H-124W8.5c.2 increment 5
Verify exact 60b07a7 CI and fix target/API issues. Implement Boat owner-classified STOP ACK and safety STATUS response scheduling with appropriate airtime reserve and routine/mission feedback separation; preserve authenticated evidence and command generation. Then integrate physical driver conservative budget and verified quiet-history or persistent accounting without allowing bypass or unapproved RF activation. Continue W8.4f cross-radio ordering/real Boat probe, neutral retry/temporary override and production dual-core migration. nRF24 primary, 10-second both-link-loss RTH unchanged, software-only safety, physical NOT_RUN, production Legacy-only, workers/upload locked, Boat VER014 / Remote VER028 unchanged. Append future updates below.

---

## R30H-124W8.5c.2 — increment 5: Boat response classification and adaptive admission seam (2026-11-25)

- Exact prior 60b07a7 CI verified: primary PlatformIO Boat+Remote 45667608618 PASS, mock targets 45667608705 PASS, dual-core bench 45667608813 PASS, lifecycle 45667608604 PASS, Boat host 45667608577 PASS, Remote host 45667608809 PASS, transport queue 45667608626 PASS, inventory 45667608609 PASS, packaging 45667608613 PASS.
- [2bbe273](https://github.com/vankatad4-hue/BaitBoat-Update/commit/2bbe273f940b9508ee80c94761505cbc42490ee6): immutable local ReplyClass metadata in Boat Transport::Request, default Unclassified; OwnerLink authenticated feedback assigns Routine/Mission, STOP preemption retains StopAck class across deferred queue retries, StatusService submits Status class, separate authenticated handshake lane marks Routine. No change to RF frame ABI, ticket generation or legacy physical instantiation. Existing generic application submit defaults unclassified and cannot obtain adaptive reserve.
- Boat E22Adapter optional adaptive constructor uses existing Common E22AdaptiveAdmission with matching driver identity. Raw admit blocked when adaptive bound. classifyBackupReply checks source/destination 2->1, backup flag, ticket/domain/epoch and sequence, owner metadata and strict relevant wire shape. STOP ACK and stopped STATUS can use emergency reserve; non-stopped unsafe STATUS (low/unknown battery, STOP uncertainty, safety return/interlocks) uses urgent non-emergency class; healthy STATUS and periodic mission status routine. Correlated PAUSE/CANCEL mission feedback uses urgent non-emergency class; other correlated mission operations, unrelated ACK and unsupported routine frames denied in this restricted experimental backup path. Handshake CHALLENGE/CONFIRM routine. PHY does not replace HMAC verification on owner or generation checks in SharedPhyService. Adaptive completion waits for configured RF tail, and fault/uncertainty never counts as local success.
- Strict local C++17 new Boat/tests/lora_boat_response_test.cpp PASS: actual OwnerLink, AppRadio, SharedPhyService, StopAckService and StatusService with signed RadioFrames and mock E22 driver; synthetic 75 ms total/50 ms reserve, 25 ms packet charge, 500 ms urgent gap, 20 ms tail. Routine heartbeat uses 25, STOP ACK uses reserve at 500 ms after local tail, fresh stopped STATUS uses remaining reserve after 500 ms, next STOP denied by exhausted total. Correlated outbox clears only after guarded local completion; failed admission does not clear pending ACK. Invalid metadata/direction/status shape and START response rejected, PAUSE accepted, healthy versus low-battery status/periodic mission feedback classified. Existing strict transport completion, SPSC, backup ACK, PHY adapter and handshake cancellation regressions PASS; Common stage check, static inventory, radio preflight and unified project audit PASS. All seven changed/new blob hashes match local tested candidate (including new lifecycle test). 262 canonical firmware code files unchanged; one new test.
- Exact 2bbe273 CI at inspection: lifecycle 45668555590, mock 45668555839, Boat host 45668555819, packaging 45668555637, inventory 45668555704, primary PlatformIO 45668555580 in progress. No new target PASS claimed.
- Limitations: this is opt-in owner-to-PHY mock integration, not real physical worker binding. The existing SharedPhyService consumes an unavailable/duty-limited request as a failed admission; an outbox can exhaust retries unnecessarily if budget is unavailable. Must add budget-aware retention/preflight preserving original deadlines and generation checks; STOP cannot be delayed behind routine work. Current Boat production backup telemetry path only offers stopped STATUS; non-stopped safety/healthy STATUS classification exists but actual owner offer/scheduling needs careful integration without starving mission feedback or sending stale snapshots. Shared physical airtime budget, verified quiet-history/persistence, measured RF airtime/tail and exact hardware commissioning remain incomplete. No real RF transmission activated.

### Next — R30H-124W8.5c.2 increment 6
Verify exact 2bbe273 CI; resolve compile/test errors. Implement adaptive Boat worker admission preflight/retention for temporary Busy/DutyLimited results without consuming STOP retry budget or extending deadlines; retain immutable class and generation and allow STOP preemption of stale ordinary requests. Bind fresh backup STATUS producer with bounded cadence and priority (including unsafe warning, stopped evidence and healthy status needed for backup authority); ensure STOP ACK before stopped STATUS and no starvation of correlated PAUSE/CANCEL feedback. Then integrate shared real driver airtime/quiet-history admission with hardware locks, close W8.4f ordering/real Boat probe and neutral retry/override, then production migration. nRF24 primary, 10-second dual-link-loss RTH unchanged, software-only safety, physical NOT_RUN, Legacy-only production, worker/upload locks retained, official Boat VER014 / Remote VER028 unchanged. Append future progress below.

---

## R30H-124W8.5c.2 — increment 6a: adaptive worker retention (2026-11-25)

- Exact prior 2bbe273 CI verified: PlatformIO 45668555580 PASS; lifecycle 45668555590 PASS; Boat host 45668555819 PASS; mock targets 45668555839 PASS; inventory 45668555704 PASS; ZIP 45668555637 PASS. Latest documentation-only ZIP 45668648815 PASS.
- Add explicit Accepted/Deferred/Rejected Boat worker admission outcomes, preserving boolean legacy callbacks. E22Adapter::tryAdmitReply maps only guaranteed no-write Busy/DutyLimited and unavailable pump slots to Deferred. Terminal policy/shape/driver faults and charged no-write outcomes are not retried in-place. Shared application ordinary/STOP and handshake lanes retain immutable tickets and timestamps; stale generation or original age retires without a driver call, including when another lane has priority. STOP uses its independent lane and generation revocation; no interrupt of active physical TX. No production adapter binding or hardware enable changed.
- Extend existing lora_boat_response_test.cpp with actual adaptive budget exhaustion retention (one reserved STOP attempt, original deadline) and worker tests for temporary recovery, rollover, stale generation, STOP preemption and handshake revocation. Tests authored but not locally executed: container Git DNS and PlatformIO unavailable. CI required on this source revision. No new production/test file.
- Next increment 6b: verify latest CI, correct any regression, bind fresh backup STATUS producer with bounded cadence and priority without starving correlated PAUSE/CANCEL. Continue shared driver quiet history/physical airtime, W8.4f and neutral/override migration. nRF24 primary, 10-second dual-link-loss RTH, software-only failsafe, production Legacy-only, upload/worker locks, hardware NOT_RUN and official Boat VER014 / Remote VER028 unchanged.

---

## R30H-124W8.5c.2 — increment 6b.1: CI correction and dormant backup STATUS producer (2026-11-25)

- Exact 497d573 CI: Boat host 45669509888 FAILED at existing R30H-118D completion gate priority race assertion line 609 (job 139400638595). Lifecycle 45669509642 PASS, inventory 45669509482 PASS, ZIP 45669509606 PASS; PlatformIO 45669509526 and mock 45669509898 not yet verified. Correct shared arbiter so priority change during validation remains terminal rejection, distinct from explicit PHY Busy/DutyLimited deferral. Preserve existing race regression and retained-ticket regression.
- Add dormant BackupStatusCadence in existing boat_stop_delivery.h, bound only to locked worker path of sendHardwareTelemetry and serviceAsyncOwner. Preserve actual sample timestamp (300 ms maximum), 3000 ms new reservation cadence, newly observed stopped transition, no revision refresh during tracking, revoke invalid/changed or untrusted snapshots, suppress non-stopped periodic STATUS while correlated mission feedback is pending. Existing legacy status producer remains unchanged. STOP ACK remains first, stopped STATUS next. Extend existing lora_boat_response_test for cadence, rollover, trust, tracking and mission suppression. No new files; not locally executed. Target/host CI required. No measured latency or physical airtime claim.
- Lucky sonar research (no implementation/model approval): FF916 Wi-Fi decoded TCP 10.10.100.254:8899 reports processed depth/temp/targets/battery, not raw echo intensity (https://skov1.blogspot.com/2017/08/lucky-laker-wifi-fish-finder.html). One FF918 revision independent teardown reports 9-byte depth/temp/target messages, not raw echo (https://extreme-baitboat.pl/en/lucky-ff918-what-the-sonar-really-sends/). Open Echo demonstrates analog raw echo acquisition from Lucky electronics, ~2.3 pings/s and at least three different board pinouts (https://github.com/Neumi/open_echo/tree/main/reverse_engineering). Wired probe plus original analog board or premade acquisition module is a research candidate only; CHIRP, exact revision, analog voltage/timing, 0.5–10 m performance, genuine fish arches and Wi-Fi coexistence unverified. Sonar remains deferred; no purchase or firmware changes.
- Next: verify exact new CI and fix any regressions before full increment 6b acceptance. Validate integrated owner cycle with sustained STOP/mission/status and freshness, then physical driver shared duty/quiet history, W8.4f ordering/probe, neutral retry/override and dual-core production migration. nRF24 primary, 10 s dual-link-loss RTH unchanged, production Legacy-only, physical NOT_RUN, worker/upload locks and Boat VER014 / Remote VER028 unchanged.

---

## R30H-124W8.5c.2 — increment 6b.2: integrated owner-cycle scheduling and post-ACK STATUS pacing (2026-11-25)

- Exact 4777e018 CI verified: Boat host 45670145143 PASS (prior priority-race regression resolved), lifecycle 45670145174 PASS, inventory 45670145225 PASS, ZIP 45670145220 PASS; PlatformIO 45670145129 and mock target 45670145229 were in progress at inspection. Previous 497d573 PlatformIO 45669509526 and mock 45669509898 PASS.
- Fix dormant owner-cycle timing mismatch: the stopped STATUS snapshot is fresh for only 300 ms, shorter than the candidate 500 ms LoRa urgent gap or baseline 3000 ms. Optional post-ACK hold records owner observation of correlated local ACK completion, does not reserve a stopped STATUS during that gap, allows producer to replace unsent samples, retains independent age/trust reconciliation and STOP ACK precedence. Primary default unchanged; locked Boat backup binding uses conservative baseline 3000 ms until the adaptive profile is commissioned; synthetic integration uses 500 ms. No physical airtime permission or deadline extension. If no fresh status is available, existing ordinary service may proceed.
- Extend existing lora_boat_response_test with real OwnerCycle, OrdinaryTx, cadence, transport, worker, signed frames and adaptive E22 mock: heartbeat, temporarily deferred healthy STATUS, PAUSE suppression, STOP preemption, exactly one retained ACK reservation, fresh stopped STATUS after pacing, correlated PAUSE completion, expired evidence and session close. Test authored but not executed locally. Container confirmed g++ available, git checkout DNS unresolved and PlatformIO absent. No additional files or hardware activation.
- Next: verify exact new host/target CI; correct any failure before proceeding to physical driver shared airtime accounting and verified quiet-history/persistent history integration. Preserve W8.4f ordering/real probe, neutral retry/override and production migration tasks. Lucky sonar candidate remains research-only. nRF24 primary; 10-second dual-link-loss RTH; software-only failsafe; Legacy-only production; worker/upload locked; physical NOT_RUN; Boat VER014 / Remote VER028 unchanged.

- Follow-up test review: epoch-zero reset intentionally disables application generation and returns false; correct the integrated test assertion to require disabled generation and empty outboxes (no production behavior change).

---

## R30H-124W8.5c.2 — increment 6b.3: gated shared Boat E22 airtime admission (2026-11-26)

- Bind the dormant Boat physical worker to `E22AdaptiveAdmission`; shared application/handshake requests now retain owner reply classification and use the adaptive policy. The adapter's legacy direct `admit()` path is disabled while adaptive admission is bound.
- Add a cold-start quiet-history path to `PhysicalWorker`. It requires uninterrupted worker observations for one hour with an initialized, configured E22, no pending TX and no transport fault. Any missing/failed observation restarts the quiet interval. Only after that interval may policy configuration proceed, and only when the supplied profile is commissioned, the explicit airtime-evidence flag is set, and a nonzero RF-tail bound under 60 seconds is supplied. The worker's adaptive adapter remains closed before configuration. Each worker restart begins a new quiet hour because the rolling policy is RAM-resident.
- Existing E22 driver duty buckets remain as a secondary guard. No persistent NVS history, measured RF profile or tail measurement was supplied by this change. Current compile-only config leaves the profile uncommissioned, tail at zero and evidence flag false; it cannot transmit. Legacy production and upload remain locked.
- Local validation: `git diff --check` passed. PlatformIO and C++ compiler are unavailable in this workspace, so physical-worker compile, Boat host tests and lifecycle tests were not run. No CI was triggered because changes remain local.

### Next

Run the Boat physical-worker compile, Boat response host, lifecycle, and primary PlatformIO CI on this increment. Review quiet-hour reset behavior and validate the measured profile/tail commissioning inputs before enabling the adaptive path. Persistent history remains a future alternative if a full quiet hour is unsuitable. Physical RF remains NOT_RUN and Boat VER014 / Remote VER028 unchanged.

### Documentation follow-up — 2026-11-26

- Cleaned the root README into a project guide and moved its full former contents to [`PROJECT_REVISION_AND_UPDATES.md`](../PROJECT_REVISION_AND_UPDATES.md). Historical milestone entries were retained there; their old status/next-step statements are explicitly marked as historical. The revision log is at repository root so the migrated README's original relative links continue to resolve.
- No firmware behavior, official Boat VER014 / Remote VER028 markers, hardware gates, upload permissions, or CI state changed as part of the README cleanup. The 6b.3 worker draft remains local and unverified; follow the compile/host/lifecycle/PlatformIO next steps above before advancing.

### Verification follow-up — 2026-11-26

- Confirmed GitHub Actions for base commit `6e260e906dddec1adc3e6b940e060a6c6ce6fddd`: Boat host [45670643248](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45670643248) PASS, lifecycle [45670643235](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45670643235) PASS, primary PlatformIO [45670643240](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45670643240) PASS, ZIP [45670643277](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45670643277) PASS. These runs predate the local 6b.3 changes and do not verify them.
- Local verification is unavailable in this Windows workspace: `pio`, `g++`, `gcc`, and `clang++` are absent; WSL is not installed; Arduino CLI has no ESP32 platform; the Windows Python app-execution alias cannot start. `git diff --check` passes. The 6b.3 changes remain uncommitted, so no GitHub run exists for that draft.
- Prepared repo-local PlatformIO storage: Boat and Remote `platformio.ini` now share `../.platformio`, and that cache is ignored by Git. The workspace still needs a Python interpreter plus local `.venv` containing PlatformIO Core; dependencies have not been downloaded.
- Next: install Python 3.9+ (3.12 recommended), create `.venv`, install PlatformIO into it, then run the physical-worker compile, Boat response host, lifecycle, and primary PlatformIO workflows against the exact 6b.3 revision. A native host C++ compiler is still needed for the local host/lifecycle tests; do not treat base-commit CI above as draft verification.

### W8.4f follow-up — real LINK_PROBE compatibility audit (2026-11-26)

- The mock Remote recovery path sends a tagged `RADIO_MSG_LINK_PROBE` challenge and requires a matching authenticated echo. The real Boat `receiveCaptured` post-session allowlist excludes `RADIO_MSG_LINK_PROBE`; its later branch would return without echo even if reached. The real Remote receive path accepts only an all-zero probe payload and treats it as a no-op. Therefore the mock challenge/echo exchange is not interoperable with either live endpoint and cannot qualify primary recovery.
- Moved the unchanged tagged Challenge/Echo payload codec from the Remote-only mock header into canonical `Common/source/recovery_probe_wire.h`; Remote's recovery gate now includes the staged common header. Manually staged and SHA-256 checked all 37 canonical Common files and manifests for both endpoints. This is a source-sharing change only; no runtime endpoint behavior changed. `git diff --check` passes; tests/compiler remain unavailable.
- Added a Boat challenge handler restricted to the compiled endpoint path with `BOAT_R30H121_PHYSICAL_OWNER`, worker runtime ownership, primary link only, stale-primary condition, a <100 ms captured frame, exact tagged payload/sequence, active session HMAC, and per-link plus cross-link sequence acceptance. It sends a tagged echo through the existing owner TX path at heartbeat priority; STOP/STATUS priority still wins. Probe input does not refresh authenticated link freshness or actuator authority. The existing `BOAT_R30H121_PHYSICAL_OWNER == 0` static lock remains, so this handler is dormant.
- The real Remote parser now accepts a correctly tagged Echo only on primary. Its payload has no command dispatch; like the pre-existing zero-payload LINK_PROBE, an authenticated accepted frame still passes through the generic RX freshness path. It does not by itself rearm motion or bind the mock recovery policy to production. Recovery therefore remains unbound. Endpoint regressions were added in the following subsection; they still need execution in CI, along with worker-disabled verification, before any Remote recovery binding. Production remains Legacy-only; no physical RF or release status changes.

### R30H-124W8 follow-up — endpoint contract regressions (2026-11-26)

- Added a standalone wire-codec host regression for Challenge/Echo round trips, sequence byte order, invalid kind/zero sequence, wrong kind, malformed marker and reserved bytes.
- Added source-contract assertions covering Boat's authenticated primary Challenge gates and no-freshness side effects, replay rejection before dispatch on both endpoints, the compile-locked worker-disabled default, the OwnerLink tagged Echo allowlist, and Remote primary-only tagged Echo parsing with legacy zero-payload compatibility and no command dispatch authority. Remote still applies its existing generic authenticated-RX freshness update to valid probes. Hooked these checks into Boat and Remote host workflows and their path filters.
- Added a focused `OwnerLink` host test for invalid flags, nonzero command ID, Challenge-as-Echo rejection, and valid primary Echo admission at heartbeat priority.
- When first added, these tests had not yet run locally. See the local verification follow-up below for subsequent host results. The exact GitHub endpoint workflows remain required before Remote recovery binding. Recovery remains unbound and production remains Legacy-only.

### R30H-124W8.5c.2 follow-up — quiet-history edge coverage (2026-11-26)

- Reviewed `LoRaQuietRestart`: unsigned elapsed arithmetic handles `millis()` rollover; exactly 1000 ms between samples preserves continuity, a 1001 ms gap or false-isolation sample restarts the interval, and proof consumption is one-shot. An invalid profile after proof consumption conservatively requires another full quiet interval.
- Added `Boat/tests/lora_quiet_restart_test.cpp` for the timing boundaries, wrap, one-shot proof, invalid profile, and no-write denial before policy configuration. Added a source-contract check that `PhysicalWorker` requires configured/idle/fault-free E22 state, signed commissioned inputs, bounded nonzero tail, and ready quiet proof before enabling shared backup admission. Hooked into Boat host CI.
- When first added, these checks had not yet run locally; see the subsequent local verification results below. Next: run Boat host, lifecycle and PlatformIO CI on the exact local draft; keep RF admission disabled until measured profile and tail evidence are signed off. Remote recovery remains unbound and production remains Legacy-only.

### Local verification follow-up — 2026-11-26

- Found Visual Studio MSVC and the existing PlatformIO-managed Python 3.11 runtime. The four new Python source-contract tests pass; `Common/stage.py --check` verifies all 37 canonical Common files and both endpoint copies.
- MSVC C++17 compiled and passed `recovery_probe_wire_test`, `lora_quiet_restart_test`, and `recovery_probe_owner_test`. It also passed the existing Boat `lora_boat_response_test` and Remote `r30h124w5_primary_loss` host integration. For the two frame-authenticated integration tests, a temporary deterministic HMAC shim was used because the host mbedTLS/OpenSSL dependency is unavailable; this validates state/scheduling behavior only, not cryptography. The focused OwnerLink test intentionally uses an always-true verifier and validates shape/admission only.
- PlatformIO was attempted with the cached ESP32 3.3.12 platform on the isolated dual-core bench. It stopped before compiling source because both installed Xtensa toolchain packages fail to launch with Windows `Illegal System DLL Relocation`. The full physical-worker target also requires RF24, which is absent from the caches. GitHub CI remains unrun because these changes are local and uncommitted. Do not claim target/GCC CI verification. Keep RF admission disabled, recovery unbound, and production Legacy-only.

### Cooperative-loop audit follow-up — 2026-11-26

- Corrected the historical R30H-116 closeout note: Remote center calibration is already cooperative through `CentreSampler`; the existing R30H-117 sampler regression is in host CI. Added a source-contract regression for nonblocking calibration, radio/joystick/display loop ordering and bounded map reads; local run: 3 tests PASS.
- Removed the unused synchronous `offlineMap_readTile()` wrapper and declaration. Active renderer code uses one cooperative tile operation per update and 4 KiB read chunks. Map import also copies in 4 KiB chunks at 25 ms pacing.
- Remaining dual-core timing work is measurement-led: ADS1115 reads still poll up to 8 ms per channel across four channels plus I2C overhead; SD operation latency, manifest validation, display service gaps and full-loop/radio poll gaps have no target measurements. Preserve one loop owner for Wire, SD, LVGL and physical adapters; measure first, then decide if ADS conversion merits a cooperative state machine or further migration.
- Validation for this follow-up: focused Python source-contract tests PASS; `git diff --check` PASS (only the existing README/checkpoint LF-to-CRLF warnings). No target compile, GitHub CI, physical timing, RF, or worker ownership change. The Xtensa Windows loader failure and absent cached RF24 library still block local target verification. Keep production Legacy-only, recovery unbound, RF disabled, physical acceptance NOT_RUN, and official Boat VER014 / Remote VER028 unchanged.
- Source review follow-up: explicitly initialized the physical worker's compile-only airtime profile as uncommissioned, RF tail as zero, and evidence flag as false at both configuration sites. Added a source-contract assertion; the worker airtime and cooperative-loop checks now pass 5 tests together. This makes the compile lock visible in the source rather than relying on aggregate value initialization.
- Next: run full Remote host CI and both relevant PlatformIO builds on the exact draft when a working Xtensa toolchain/dependency path is available. Then record target worst-case ADC conversion, SD chunk/validation duration, full loop gap, and radio poll interval before selecting the next dual-core boundary.

### R30H-124W8.5c.2 — increment 7a synchronized from current branch (2026-11-26)

- Fetched and fast-forwarded the local branch to `5d5985016767f738feaef28df81c2eb34956c924` (`W8.5c.2 increment 7a: share conservative rolling airtime ledger across E22 drivers`). The base is now the remote `platformio-unified-r30h20` head; prior uncommitted local edits were preserved.
- Exact 7a GitHub checks: Boat host [45788626539](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45788626539), Remote host [45788626409](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45788626409), Boat+Remote PlatformIO [45788626420](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45788626420), lifecycle [45788626426](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45788626426), mock target [45788626521](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45788626521), dual-core benches [45788626516](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45788626516), queue host [45788626604](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45788626604), inventory [45788626407](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45788626407), package [45788626484](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45788626484): all PASS.
- Review found `Remote/tests/lora_airtime_policy_test.cpp` was not called from either host workflow despite being expanded in 7a. Added an explicit Remote host CI compile/run step locally. MSVC C++17 `/W4 /WX` run: PASS. This workflow edit is part of the uncommitted draft; 7a's CI does not cover it.
- 7a shares `LoRaRollingLedger` between the two legacy E22 drivers and `LoRaAirtimePolicy`, charges before UART writes, retains ambiguous active charges, avoids reconfiguration while TX is pending/faulted, and preserves a valid quiet proof after invalid profile configuration. These software accounting estimates do not establish actual RF airtime/tail or cold-start silence.
- Next: 7b managed E22 ownership. Bind the adaptive policy and physical driver so one TX is charged once, block direct legacy admission after binding, and require a one-use quiet proof before managed TX. Keep production owner disabled, RF locks false, and exact-target CI required for the local draft.

### R30H-124W8.5c.2 — increment 7b: exclusive managed E22 admission (2026-11-26)

- `E22AdaptiveAdmission` now attempts a one-time driver binding. A bound driver is written only through its private managed seam; its direct `sendFrame`/`trySendFrame` route returns unavailable. A second manager is rejected. Drivers with pre-existing legacy airtime charges cannot transfer into a fresh manager, so the new policy cannot forget old budget.
- Managed writes skip the driver's legacy ledger and charge the single adaptive `LoRaRollingLedger` once. A driver-side active latch stays set from the possible UART write through the external RF-tail guard; setup-profile reconfiguration is rejected while TX is pending/faulted or the managed tail remains active. Ambiguous writes keep both manager accounting and the driver's managed lock fail-closed.
- Extended `tests/r30h117_e22_test.cpp` with direct-bypass rejection, single-manager exclusivity, refusal to adopt a legacy-charged driver, one-charge managed admission, and no reconfiguration before tail completion. The same regression compiles and passes against Boat and Remote E22 implementations using local MSVC C++17 `/W4 /WX`. Added the Remote workflow invocation; Boat's existing E22 host step already compiles the test. Added a Python source-contract assertion for the managed gate.
- Local validation: Common stages 37/37 canonical files to Boat and Remote; focused Python source-contract tests 9/9 PASS; Boat and Remote E22 managed host binaries PASS under MSVC C++17 `/W4 /WX`; Remote airtime policy, recovery-probe wire, and Boat owner regressions PASS. The quiet-restart host binary passes under the local MSVC default language mode; MSVC ignores `/std:c++11`, so the exact C++11 compiler check is covered by GitHub Boat host CI.
- Current limitation: production Remote still uses its legacy owner and is not rebound to the worker; Boat production owner remains compile/runtime locked off. The managed seam is available for the isolated owner path only. No RF enable, activation, upload or version marker change.
- Exact 7b CI correction: first pushed commit `e42e5065424a89651eff2398d68857a6a3ac58eb` exposed two host issues. Boat's generic OwnerLink test frame has no `payload`, so recovery-Echo inspection now uses a SFINAE overload with a false fallback for frames without payload. The Remote airtime test now includes `Common/source`. Both endpoint host suites pass on follow-up head `74ec8e814bd8010b8230fe80cadc66593c26e5ad`.
- Exact 7b checks on `74ec8e814bd8010b8230fe80cadc66593c26e5ad`: Boat host 45884562160 PASS; Remote host 45884562234 PASS; Boat+Remote PlatformIO 45884562040 PASS; lifecycle 45884562035 PASS; mock target 45884562137 PASS; source inventory 45884562220 PASS; package 45884562038 PASS. Initial commit's R30H-90 dual-core bench 45884091617 and queue stress 45884091585 also PASS. No RF or physical validation.
- Documentation sync: branch head `8326410cb5db5e04e31a5deee7839108229ddf4b` records the verified 7b checks and next gates; firmware source is unchanged from the tested `74ec8e8` head.
- Next: independently establish one-hour E22 cold-start quiet isolation and measured RF-tail evidence before any managed RF commissioning. Production Boat ownership stays compile/runtime locked, Remote remains Legacy-only, RF gates remain false, and official VER014/VER028 unchanged. Continue measurement-led dual-core work after target timing evidence is collected.

### R30H-124W8.5c.2 — source consolidation and Windows audit follow-up (2026-11-26)

- Consolidated three matching Boat/Remote source mirrors under `Common/source`: the E22 UART driver, the radio command codec, and the radio key-store interface. `python Common/stage.py` now generates their endpoint build copies from 40 canonical files; the endpoint mirrors are ignored by Git. Divergent payload codecs/encoders and endpoint-specific modules remain separate because their APIs and responsibilities differ.
- Added a fail-closed staged-copy check to the radio preflight and shared-source contract, including a mutation regression for command-codec drift. Updated both source guides, fresh-checkout bench instructions, the host-test command explanations, and the interface workflow path filter. Added comments to the E22 driver API, codec policy, key-store contract, and bounded SC16 FIFO/flush loops.
- The full Boat Python source suite passes 248 tests; the Remote Python source suite passes 11. Shared command-codec, sequence-guard, Remote backup-policy, and Boat/Remote staged E22 host binaries pass locally with MSVC C++17 `/W4 /WX`. Radio preflight, source-layout verification, `Common/stage.py --check` and `git diff --check` pass.
- The audit caught and fixed a Windows portability error in the R30H-4 test fixture: it used the POSIX-only `/dev/null` path. The test now uses a temporary capture file on both Windows and POSIX.
- Host tests and static source contracts do not establish ESP32 target behavior, RF airtime/tail, cold-start silence, hardware safety, or physical commissioning. No actuator, radio, worker, upload or version gate was enabled. Continue with exact-commit GitHub checks, then collect the one-hour cold-start isolation and measured RF-tail evidence before managed RF admission or production-owner migration.

### Exact-commit CI follow-up — 2026-11-26

- All nine workflows for source commit `d19b375f9874e1f1f900cf60c91eb81c66bde121` passed: Boat host [45888561625](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561625), Remote host [45888561765](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561765), primary Boat+Remote PlatformIO [45888561637](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561637), lifecycle [45888561686](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561686), standalone dual-core benches [45888561710](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561710), dormant-worker mock target [45888561660](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561660), queue stress [45888561665](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561665), source inventory [45888561628](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561628), and ZIP packaging [45888561738](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561738).
- These checks validate software builds/contracts and package generation only. They do not supply one-hour RF cold-start isolation, measured RF tail, hardware safety acceptance, or production owner authorization. Continue with those measurement gates before enabling managed RF admission or production worker ownership.

### R30H-124W8.5c.2 — quiet-history and mission recovery follow-up (2026-11-27)

- Added a host regression proving that a stale final isolation sample cannot unlock E22 admission: after a one-hour proof, a gap beyond 1,000 ms makes the evidence unusable, and the next sample starts a new interval. Documented the exclusive-owner sampling requirement beside `LoRaQuietRestart::observe`.
- Prepared the existing RF latency procedure for the pending cold-start and RF-tail gates. It requires continuous independent UART/RF capture for at least 3,600 seconds, restarts the observation on any gap/fault/reset/energy or capture failure, and measures complete packet airtime and post-`LocalReady` RF tail in a separate explicitly authorized RF-only session. Compile-only airtime/profile gates remain false.
- Local MSVC C++17 `/W4 /WX` regressions passed for quiet-history/admission, Boat mission controller/temporary override, Boat-Remote mission transport integration, and Remote mission-control ACK handling. Full Python suites passed (Boat 248, Remote 11); Common staging, radio preflight, source-layout, and diff checks passed.
- The remaining activation work is hardware-dependent: run the prepared RF-only capture on the inspected board/module with actuators disconnected, obtain independent review of the measured profile/tail, and only then consider commissioning inputs. No RF, actuator, worker-owner, upload, or firmware-version gate was changed.

### R30H-124W8.5c.2 — shared frame protocol contract follow-up (2026-11-27)

- Confirmed `radio_protocol.cpp/.h` were already canonical under `Common/source` and generated for both endpoints; no extra mirrored files remained to remove. Added this invariant to the shared-source contract test and R30F verifier, and documented the shared frame API in both endpoint source guides.
- Added concise API/process comments for CRC, HMAC, frame initialization/sealing/verification, and local tick freshness. HMAC setup failure now clears the partial digest and output tag before returning failure.
- Fixed the R23 interface workflow push filter to include `platformio-unified-r30h20` and point the radio-protocol paths at Common, so the active branch receives that gate.
- Local checks: shared staging 40/40, R30F verifier PASS, R30H radio preflight PASS, source-layout PASS, and 60 focused Python tests PASS. Exact-commit GitHub checks remain required after publishing; no physical or RF gate changed.

### Exact-commit CI follow-up — 2026-11-27

- All ten workflows for `db3d720b7d373409d73bef1f41dd1b04f93ef8bd` passed: Boat host [45947373828](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373828), Remote host [45947373771](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373771), Boat+Remote PlatformIO [45947373847](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373847), lifecycle [45947373778](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373778), dual-core benches [45947373757](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373757), mock target [45947373816](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373816), R24 interface gate [45947373864](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373864), queue stress [45947373823](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373823), source inventory [45947373937](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373937), and package [45947373934](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373934).
- The active branch now runs the shared interface gate on push. These CI results are software/build evidence only; measured RF airtime/tail, cold-start isolation, and physical safety acceptance remain NOT_RUN.

### R30H-124W8.5c.2 — production worker activation lock regression (2026-11-27)

- Added `Remote/tests/test_r30h124_worker_activation_lock.py` to the Remote host workflow. It asserts Remote production startup claims only the legacy owner, setup has no worker-start alternative, all Remote radio hardware/signoff inputs remain zero, and Boat's production physical-owner macro remains compile-locked to zero.
- Exact commit `385a02416852ea94046326f9ec686b9fac66c0eb`: Remote host [45951550220](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45951550220), Boat+Remote primary PlatformIO no-flash [45951550314](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45951550314), and ZIP packaging [45951550274](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45951550274) all PASS. The change adds CI protection only; no production runtime or firmware configuration changed.
- Remote production-worker integration, runtime timing, and radio commissioning remain hardware-gated. After board inspection and reviewed RF isolation/airtime/tail evidence, integrate the Remote worker path under explicit commissioning inputs and validate exact-target behavior. Until then production remains Legacy-only, Boat's physical owner remains disabled, and upload/physical acceptance gates remain unchanged.

### R30H-124W8.5c.2 — production worker boundary regression expansion (2026-11-27)

- Expanded `Remote/tests/test_r30h124_worker_activation_lock.py` so CI also verifies that the dormant worker application accepts STOP only, mission preparation requires the legacy owner, and worker startup requires explicit authorization, exclusive I²C ownership, and an absent legacy owner.
- Focused local Python regression: 6/6 PASS. Exact commit `f8634e962701a06ccc2676cda0eec6499c554912`: Remote host [46028451906](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46028451906), both Boat/Remote PlatformIO no-flash targets [46028451888](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46028451888), and package [46028451895](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46028451895) all PASS. Status-document follow-up `2622743683ae25e8ab1cc82fe771420fa233c6bf` passed package [46028752172](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46028752172).
- This is a source-contract safeguard only. Production startup remains legacy-owned, all Remote radio hardware signoffs remain zero, and Boat's physical-owner macro remains locked to zero. Do not bind mission/manual application traffic or activate production worker ownership until the board and radio evidence gates are completed and reviewed.
- Next software task: use the available host/target workflows to keep reviewing and covering the dormant worker lifecycle and STOP/ACK handoff contracts. Hardware-dependent Remote application migration and actual radio commissioning wait for the boards and measured evidence.

### R30H-124W8.5c.2 — exclusive runtime bind-failure retirement fix (2026-11-27)

- Review found that `RemoteExclusiveRuntime::begin()` retired application ownership after a setup failure but did not call `runtime_.requestStop()`. If retirement-callback binding failed because the borrowed runtime was already started, its worker could remain live.
- The failure path now revokes application authority and requests runtime stop. Added a regression that pre-starts the runtime, attempts exclusive adoption, and verifies the application claim is revoked and the worker receives a stop request.
- Exact commit `42bc4692a9ed23e40179b532311872b7f9fe448b`: Remote host [46029712743](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46029712743), dual-core lifecycle [46029712763](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46029712763), both Boat/Remote no-flash PlatformIO targets [46029712712](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46029712712), source inventory [46029712775](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46029712775), and package [46029712748](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46029712748) all PASS.
- The regression covers software lifecycle behavior only. No production worker binding, RF signoff, upload or hardware gate changed. Continue reviewing the STOP/ACK session handoff and keep the Remote production path Legacy-only until board and radio evidence is available.
- Follow-up STOP/ACK review confirmed the worker path consumes ACKs only after matching command/session/sequence checks, carries the local RX-capture timestamp into the async stop gate, and requires a later fresh STOP STATUS before primary confirmation. Existing `r30h124g_async_control.cpp` covers mismatched IDs, stale ACK/status, backup-only status not clearing the primary interlock, repeated STOP intent and bounded retries; no additional gap was found in this pass.






### R30H-124W8.5c.2 — external owner retirement callback fix (2026-11-27)

- Lifecycle review found that `RemoteExclusiveRuntime::retireApplication()` skipped its revocation callback if another path had already retired `RemoteRadioOwner`. The radio permit was blocked, but the app session and TX generation state could remain uncleared.
- The wrapper now invokes its one-shot application revocation callback on external retirement as well; normal retirement still runs the callback before retiring the owner. Expanded the exclusive-runtime host regression to assert callback ordering for normal shutdown and exactly-once session invalidation after external owner retirement.
- `git diff --check` is the only local verification available; the C++ host regression is queued for the exact-commit lifecycle workflow because no compiler is available in this workspace. No production ownership, RF, hardware, upload or version gate changed.


### Exact-commit CI follow-up — external owner retirement cleanup (2026-11-27)

- Code commit `9abb1dd940bfbc1e4c5c1ac3a6869649a567f38e` adds a dedicated `RemoteAsyncTx::retireSession()` cleanup path for the current I2C owner after `RemoteRadioOwner` has been externally retired. Ordinary `invalidateSession()` remains worker-only, so this shutdown path cannot reopen a retired session. The exclusive-runtime regression verifies one-shot application cleanup on both normal and external retirement.
- All six workflows for that exact code commit passed: Boat/Remote PlatformIO no-flash [46032218250](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218250), Remote host [46032218228](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218228), dual-core lifecycle [46032218231](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218231), standalone dual-core benches [46032218445](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218445), source inventory [46032218313](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218313), and ZIP packaging [46032218219](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218219).
- These remain software checks only. Production Remote ownership remains Legacy-only; Boat physical ownership, RF commissioning, upload and firmware version gates remain locked. Hardware cold-start silence and measured RF-tail evidence still require the boards.


### R30H-124W8.5c.2 continuation and map-source integration (2026-11-27)

- Final Remote retirement coverage commit `7c58a8b9e0e68c00f3c0cd7f64e987f5c1c9117b` also asserts that `beginSession()` cannot reopen TX after the owner is retired. Its Remote host [46033369704](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46033369704), lifecycle [46033369623](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46033369623), PlatformIO no-flash [46033369683](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46033369683), and package [46033369733](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46033369733) checks passed.
- Map-source audit found that `ONLINE` selection still rendered SD imagery and advertised an SD fallback, contrary to the documented ONLINE-only policy. Commit `39cb7a0d2a5e003187f920a6b2777d239a52080b` now suppresses offline tile rendering in ONLINE mode and reports that no map is available until an online provider exists. AUTO continues using the verified SD pack while online rendering is unavailable; OFFLINE remains SD-only.
- All four workflows for the map-source code commit passed: PlatformIO no-flash [46034064307](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46034064307), Remote host [46034064405](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46034064405), source inventory [46034064461](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46034064461), and package [46034064475](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46034064475).
- Google/online rendering, credentials, connectivity and licensing integration remain unimplemented. No firmware version, hardware, RF, upload, or production dual-core ownership gate changed.


### Offline map pack workflow integration (2026-11-27)

- Commit `4f6de7e16c7d90269180d5e4179a07ca22cea2ee` aligned the desktop MBTiles export paths with the Remote firmware import contract. The full-archive converter now emits the sorted `coverage_index.csv` and required manifest counts/fields; both exporters reject metadata outside firmware bounds, enforce the 6,000-tile cap, and remove stale completion markers before replacing tile data. The area planner rejects non-finite geometry and oversized plans without building unbounded tile lists.
- Added regressions for firmware-capacity planning, full-archive manifest/index output and interrupted re-export safety. Active-branch Offline Map Tool Tests [46036055901](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46036055901) passed all 12 tests; ZIP packaging [46036055969](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46036055969) passed. The workflow now triggers on `platformio-unified-r30h20`. Local planner tests and Python syntax checks passed; the local full suite lacked Pillow, so the Pillow-dependent exporter tests ran in GitHub CI.
- The generated packs can now follow the firmware's staged import format. Online imagery/provider, credentials, licence catalogue, and physical SD/display acceptance remain outstanding; no release marker or hardware gate changed.


## R30H-124W sensor telemetry continuation — 2026-11-27

Map integration is postponed. Current branch remains `platformio-unified-r30h20`; official firmware versions remain Boat VER014 / Remote VER028.

- Preferred sonar candidate is Open Echo TUSS4470 + Lucky D+T 200 kHz / 45° wired transducer, recorded in the latest repository sonar decision. The candidate remains unvalidated for ESP32-S3 electrical/software compatibility; pinout, voltage, power and J9 assignment remain open. Boat has a normalized depth-summary ingress, Remote receives depth/range/health/alarm/sample data with freshness, and synthetic DEMO arches/bottom have been removed from the UI. No physical sonar reader or echogram decoder exists yet.
- Water-temperature samples are now separate from the BMP280's sensor temperature. The D+T candidate advertises water temperature, but its cable output, pinout and calibration are unverified. The protocol transports centi-degrees and sample ID; no physical water-temperature read is claimed.
- Existing Boat GY-91/BMP280 acquisition now exports its fresh compensated pressure and BMP temperature in the Boat sample telemetry path; Remote displays BMP temperature and hPa pressure with stale-data blanking.
- Dual-core boundary: keep Boat sensor I²C and any future sonar/water-probe buses on the current application owner. The future radio worker may receive copied, timestamped compact summaries from a bounded queue. Remote rendering remains on the Remote application task. No production worker activation or RF gate was changed.
- Implementation contract: [R30H-124W sensor telemetry and dual-core plan](R30H124W_SENSOR_TELEMETRY_DUAL_CORE.md). This code still needs exact-commit host regressions and Boat/Remote target CI; physical readings require the boards and selected modules.

Next software step: connect the commissioned Boat sample owner to `TrackerSensorPort::copySensors`, add host regressions for subtype 10 and sensor freshness, then run the exact-commit PlatformIO, Remote/Boat host, source-inventory and package workflows. Hardware-dependent sonar and water-probe drivers wait for model/interface selection. Map stays postponed until user resumes it.


### R30H-124W sensor-owner handoff — 2026-11-27

`Flytec_Boat.ino` now copies the optional sensor snapshot on the existing loop/I²C owner and passes it into `BoatApplicationPort`. The application merges only sonar, water-temperature and BMP280 weather fields into the telemetry batch; the snapshot does not participate in actuator safety. The default firmware still has no commissioned `BoatPhysicalDriver`, so production telemetry through this path is not claimed. Remaining software: protocol/host regressions and both target builds; hardware-dependent drivers await verified interfaces. Map remains postponed.


### R30H-124W Open Echo DBT parser — 2026-11-27

Added the [Open Echo repository](https://github.com/Neumi/open_echo) reference and inspected its NMEA DBT sketch. Boat now parses bounded/checksummed DBT serial records through `OpenEchoDbtDecoder` and `TrackerSensorPort::feedOpenEchoDbtByte`, then publishes compact depth-only telemetry through the existing Boat/Remote path. It uses unknown range and reduced quality because DBT does not provide either. The reviewed sketch uses fixed 1450 m/s sound speed and emits no water temperature or echo amplitudes. No physical UART pins are assigned and the method is not connected to a serial port yet. Need unit/protocol regression and build verification, then target depth accuracy, cable temperature output and UART level/pin acceptance when boards arrive. Keep map integration postponed.


### R30H-124W Remote depth-history display — 2026-11-27

Remote now carries the sonar sample counter into `BoatState` and draws up to 64 distinct received depth samples in the sonar panel. The trace is labeled as depth history, uses a 15 m starting scale that expands in 15 m steps, and clears when telemetry becomes stale. DBT is identified as depth-only with unknown echo quality; the display does not claim fish detection or show a fabricated echogram. This remains compact summary telemetry; board-level UART/pin selection and physical validation are still pending. No local test/build commands were run. The automatic exact-commit GitHub checks for code commit `0a382f298508be34ad18841c435cc903df7c0d1b` passed: Boat/Remote PlatformIO [46042182714](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46042182714), Remote host tests [46042182632](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46042182632), source inventory [46042182674](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46042182674), and ZIP packaging [46042182905](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46042182905). Map integration remains postponed.


### R30H-124W direct Open Echo shield wiring preparation — 2026-11-27

Direct shield-to-Boat wiring is feasible in principle with an adapter harness; the Uno is only required if using Open Echo's unchanged Uno sketch as a temporary DBT host. Added a signal crosswalk using the sketch's UNO references (D10 CS, D8/D9 IO1/IO2, D3/D2 OUT3/OUT4, A0 VOUT, plus D11-D13 SPI); none are ESP32 pin assignments. Recorded two implementation constraints: the sketch's 1 MHz SPI setting exceeds TI's 500 kHz maximum, and its 5,224-sample capture takes roughly 69 ms at the documented interval, so it cannot be copied as a blocking Boat loop. Exact shield/Boat revisions, voltage levels, transducer supply, safe ADC conditioning, pin conflicts and timed-capture behavior remain gates. See `Boat/docs/BOAT_OPEN_ECHO_DIRECT_WIRING_GATE_R1.md`. No driver, pin map, hardware activation or tests/builds were added in this preparation.


### GPIO hardware assignment audit — 2026-11-27

- Added the [Boat and Remote GPIO assignment register](GPIO_HARDWARE_ASSIGNMENT_R1.md) and mirrored board-owned Waveshare pins, external bridge routes, and Boat reservations in the canonical source pin maps.
- Boat's current safe GPIO budget is fully allocated or reserved. Direct Open Echo GPIOs remain `-1`: the shield needs multiple digital controls plus an ADC input, and the existing unassigned pins are reserved or do not provide a complete conflict-free interface. Revisit after exact boards/shield are inspected and choose a compatible interface or additional controller if needed.
- Remote GPIO6/15 remain excluded for direct nRF controls; its nRF bridge, joystick ADC, buttons, E22 bridge and display are listed by resource. Sonar stays telemetry-only on Remote. All mappings remain unsigned design allocations; no hardware was commissioned, no output gates changed, and no local tests/builds were run.


### R30H-124W sonar coprocessor software continuation — 2026-11-28

- Added a standalone `Sonar/` PlatformIO target for the owner's ESP32-DevKitC V4. It is a disarmed USB diagnostic scaffold; the pin constants are candidates only, the TUSS pins/UART are not configured, sonar output is not enabled, and PlatformIO Upload remains denied.
- Added an integer-only NMEA DBT formatting helper matching Boat's 0.50–100.00 m acceptance range. It has no sensor or serial side effects and is not called until real depth acquisition exists. The Open Echo UNO NMEA sketch is not portable as-is: it uses AVR Timer1/ADC registers and its analog sample buffer is not populated.
- Resource audit found Boat currently uses HardwareSerial(2) for GNSS and HardwareSerial(1) for E22, with `Serial` as the debug console. Therefore the suggested Boat sonar UART has no confirmed controller allocation. GPIO21 is only an optional nRF IRQ in the current driver, but its pin/crosswalk references must be reconciled before reassigning it. Choose a serial-console/UART arrangement before connecting a wire.
- GitHub branch tree matches the local source tree for the scaffold. Command-line fetch/push remains unavailable because the shell cannot resolve `github.com`; the connected GitHub service updated the branch, so its remote-tracking ref in this local clone may lag. No build/tests or hardware activation were run.
- Next software step: decide/implement the Boat serial allocation and canonical GPIO crosswalk; then connect the already bounded DBT decoder to that stream and preserve the existing application-owned sensor snapshot / Remote summary path. Physical signal levels and capture accuracy still require the actual boards and scope.


### R30H-124W Boat UART0 sonar ingress candidate — 2026-11-28

- Chosen software interface: coprocessor GPIO22 TX → Boat ESP32-S3 GPIO21/J3-18 UART0 RX, shared logic ground. Boat UART2 remains GNSS and UART1 remains E22. The isolated `boat_open_echo_uart_compile` profile routes `Serial` to native USB CDC; the normal default environment retains its current console configuration.
- GPIO21 is no longer assigned to optional nRF IRQ; `NRF24Link` polls and does not consume IRQ. Source pin assignments, R20/R23/R30H crosswalks and passive resource checks now list sonar UART RX. All physical audit flags remain unsigned.
- `BoatOpenEchoUartPort` feeds the existing bounded DBT decoder before Boat copies its sensor snapshot into telemetry. Its start method requires both the profile and an explicitly signed sonar UART pin audit; that audit is hard-set to 0. Upload remains denied. No build/tests or hardware activation were run.
- Next: inspect the exact Boat ESP32-S3 DevKitC-1 revision and confirm the native USB CDC connector and GPIO21/J3-18 header, then measure coprocessor TX high level before signing the UART gate. After that, validate DBT end-to-end and continue with the ESP32 ADC/DMA and TUSS4470 timed acquisition port. Keep map integration postponed.


### R30H-124W sonar software handoff refresh — 2026-11-28

- The Boat-side software allocation and receiver are now implemented: the isolated `boat_open_echo_uart_compile` profile places diagnostics on native USB CDC and receives 9600-8N1 DBT bytes on UART0/GPIO21/J3-18. `BoatOpenEchoUartPort` feeds the existing bounded/checksum-validated parser and sensor snapshot. The normal firmware remains disabled because `BOAT_OPEN_ECHO_UART_PIN_AUDIT_SIGNED` is still 0.
- The separate 4 MB ESP32-DevKitC V4 target remains disarmed. GPIO22 TX is only a coprocessor pin candidate; no UART transmitter or acquisition driver is enabled, and there is no validated depth source. Wi-Fi remains unused during capture planning; wired UART is the selected compact telemetry candidate.
- Current documentation was reconciled with that state in the sonar README, coprocessor recommendation, and sensor telemetry contract. Earlier checkpoint entries record historical status at their dates.
- Added `Sonar/src/adc_capture_buffer.h`, a hardware-independent fixed 5,224-sample buffer. It accepts whole blocks that fit, rejects raw values outside the classic ESP32 12-bit range, reports overflow/incomplete/driver-failure states, and records elapsed microseconds without touching hardware.
- Added `Sonar/src/esp32_adc_continuous_capture.*` against ESP-IDF 5.5.5's continuous/DMA API and an isolated `devkitc_v4_adc_api_compile` profile. The adapter uses ADC1/GPIO34 candidate at an unverified 75.8 ksample/s, rejects wrong-channel or invalid samples, and stops only after a complete block or explicit failure. Its VOUT audit is hard-set false and it is not instantiated by the application. No compile was run.
- Added `Sonar/src/echo_profile_detector.*`, a pure classifier for a completed buffer. It validates the capture and requires an explicitly supplied calibrated VOUT ADC threshold, blanking sample, measured sample interval, sound speed, and minimum crossing width. It reports the first consecutive threshold crossing as an estimate only; no default calibration, OUT4 register interpretation, ToF publication, or telemetry is included.
- Next: review the detector's acceptance parameters against recorded real captures, and integrate the sampler with a measured transmit-time origin before adding any DBT transmitter. Keep transducer drive, Wi-Fi during capture, output telemetry and Boat UART runtime gated. After the board and shield are available, confirm exact pins and voltage levels before enabling any capture. Map integration remains postponed.


### R30H-124W sonar sleep/wake and Remote ping-alert software — 2026-11-28

- Added primary-link authenticated command 11 for Sonar Off/On. Remote codec, primary-only link policy, ACK tracker, ACK encode/decode, Boat command codec, and Boat async application forwarding now carry the command. Boat forwards a command-ID framed UART request and returns the Remote completion only after a matching Sonar ACK; missing adapter, duplicate conflict, timeout, or a wrong state fails closed. Boat driver fault permits Off only, not wake.
- Added Sonar light-sleep UART wake handling and an isolated `devkitc_v4_power_uart_compile` profile. Runtime UART and sensor acquisition remain disabled. Boat GPIO21 RX/GPIO47 TX and Sonar GPIO17 RX/GPIO22 TX are unsigned candidates. Verify the exact boards, common ground, header routes and signal voltages; GPIO47 may require level shifting on the selected module. Light sleep does not remove power from the shield/transducer, and ADC/TUSS stop/restart hooks await a real acquisition runtime.
- Remote now requests a short generated PWM chirp for strong local echo peaks when Fish Alarm is enabled. This reports an echo candidate, not classified fish or bearing. The PWM implementation is gated off; carrier R-J6 has no MCU pin assignment. No audible sound occurs until a GPIO and any needed driver are verified and the gate is enabled. The Pixabay MP3 remains a sound reference only.
- Top-view echo rings use measured profile peaks but do not imply azimuth; boat heading is shown as orientation only. Existing echogram/profile transport remains connected at the software boundary, but there are no real acquisition profiles until the shield driver is implemented and commissioned.
- No builds, tests, hardware checks or uploads were run in this update. Map integration remains postponed. Next: run affected Boat/Remote/Sonar compile profiles and exact-commit host/CI checks; audit UART pins/voltage, select a real TUSS/transducer standby or switched rail, and assign the Remote piezo output before enabling either runtime gate.


### R30H-124W sonar integration CI corrections — 2026-11-28

- Exact commit `fa50edb320fec913acbef0f95c489a98e97d1326` is synced on `platformio-unified-r30h20`. Its first push workflows found that the new shared UART protocol header was missing from the generated-source ignore/pair inventory, Sonar needed the Common include path, and legacy ACK tests still expected type 11 to be invalid. Sonar acquisition/DBT host tests, packaging, dual-core lifecycle and existing diagnostic suites passed; Boat/Remote host, source-layout audit and initial Sonar target did not.
- Corrected the paired-source/ignore contract, ACK expectations and Sonar include path. Added `devkitc_v4_power_uart_compile` to the Sonar CI target matrix so it compiles the new light-sleep API without enabling runtime pins.
- Follow-up CI has not completed yet. This Windows workspace has neither `g++` nor PlatformIO installed; no local firmware compile or direct test run is claimed. Update this checkpoint with exact run results after the follow-up commit checks complete.


### R30H-124W sonar integration compile follow-up — 2026-11-28

- Follow-up source commit `de6951f3f50390554cf4757159b72b453ac05049`: Boat host [PASS](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46156793205), Remote host [PASS](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46156793163), source inventory [PASS](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46156793220), ZIP package [PASS](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46156793210), Sonar host plus all Sonar PlatformIO profiles including the new UART sleep/wake compile profile [PASS](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46156793157), and Boat PlatformIO [PASS](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46156793161). These are software builds/contracts only.
- Remote PlatformIO found `radius` out of scope in the sonar top-view tick rendering. The radius calculation has been moved into the shared pixel loop; that small correction is pending exact-commit CI. Local PIO/g++ are unavailable. Physical UART pin/voltage audits, shield power reduction, piezo GPIO assignment, acquisition acceptance and upload remain unverified/disabled.


### R30H-124W sonar UI scope fix — exact-commit acceptance — 2026-11-28

- Exact commit `e13d0eef9d5eb32b3fac82f153e4e4df419e1e8e` is synced locally and on `platformio-unified-r30h20`. It fixes the circle tick radius scope error found by the Remote compile.
- All affected software workflows passed for this exact commit: Boat + Remote PlatformIO no-flash [46157215663](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46157215663), Sonar host plus disarmed/API compile profiles including power UART [46157215652](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46157215652), Remote host [46157215730](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46157215730), source inventory [46157215660](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46157215660), and ZIP packaging [46157215688](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46157215688).
- These validate compilation and software-only contracts, not live sonar acquisition, electrical pin routing, current reduction, target detection, piezo audibility, RF, or hardware operation. UART and piezo runtime gates stay off; light sleep leaves shield/transducer supply powered. User hardware is still needed for physical acceptance. Map integration remains postponed.

## Boat firmware software completion audit — 2026-11-30

The Boat is **build-verified but hardware-incomplete**. Current branch: `platformio-unified-r30h20`.

- Latest full Boat + Remote PlatformIO no-flash build: [run 46364987455](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46364987455), exact source commit `738d969b4ab1c0379b9679ef10ccb6c66ec6aac4` — PASS.
- Boat portable host tests: [run 46161411520](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46161411520) — PASS at sonar transport revision `26e07285`.
- Sonar acquisition/UART host tests and disarmed PlatformIO compile profiles: [run 46161411575](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46161411575) — PASS at `26e07285`. Standalone dual-core bench compile: [run 46161411539](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46161411539) — PASS.
- Boat sonar UART ingress and full-profile radio forwarding are coded and target-compiled. UART runtime remains disabled because the pin/voltage audit is unsigned. Sonar echo acquisition is not active: TUSS4470/ADC pins, timing, calibration and transducer interface need physical validation.
- BMP280 pressure and sensor temperature pass through acquisition and telemetry. Water temperature has a validated normalized telemetry boundary, but Lucky D+T's sensor output interface remains unidentified.
- Dual-core firmware remains a bench/experimental capability. Production radio ownership has not migrated. RF isolation duration, airtime/STOP latency, runtime scheduling and hardware acceptance still need measured evidence.
- Physical actuator driver, commissioning and upload remain locked; no hardware acceptance is claimed. Boat VER014 remains unchanged.

**Next:** complete pin/voltage review and sonar acquisition calibration with the hardware, identify the temperature interface, verify Sonar sleep/wake cuts or suspends all required sonar hardware, and perform RF/dual-core latency acceptance. Only then move accepted interfaces behind existing explicit commissioning gates. Map integration remains postponed.

### Boat Sonar Off/On application regression — 2026-11-30

- Added host coverage to `Boat/tests/boat_application_integration_test.cpp` for primary-link Sonar On admission, asynchronous ACK correlation, rejection of a mismatched coprocessor command ID, backup-link rejection, and closed timeout when no coprocessor result arrives. This exercises the production `BoatApplicationPort` with simulated radio and hardware; it does not enable UART pins or sonar hardware.
- Exact revision `2ec01e44188743eb9c1d053e3b9bb441229e5867`: Boat portable host suite [46374779981](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46374779981) PASS; Boat + Remote primary PlatformIO no-flash targets [46374780115](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46374780115) PASS; project ZIP packaging [46374779978](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46374779978) PASS.
- No physical hardware, UART wiring, Sonar power rail, actuator driver or upload was exercised. Hardware commissioning and production dual-core migration remain open.

### Boat telemetry host acceptance — 2026-11-30

- Extended `Boat/tests/boat_hardware_telemetry_test.cpp` to assert round-trip radio encoding for sonar depth/range, Lucky D+T normalized water-temperature samples, and BMP280 temperature/pressure, plus expiry of stale optional telemetry. Sensor payloads remain telemetry-only.
- Exact revision `85947b304ab060311692e1791bee35df79572046`: Boat host suite [46376213974](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46376213974) PASS; Boat + Remote PlatformIO no-flash builds [46376214100](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46376214100) PASS; ZIP packaging [46376214041](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46376214041) PASS.
- A first test attempt exposed a fixture timestamp reuse; the fixture was isolated and the corrected exact revision above passed. No production firmware behavior changed in this test-only update.

### Current branch software validation — 2026-11-30

- Synced branch head: `a47271736168b13d194b05bf6138f810b632a2d3`, `platformio-unified-r30h20`.
- Boat and Remote no-flash PlatformIO builds both passed on this exact head in [run 46421185508](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46421185508); the jobs also passed their source/configuration audits and portable regressions. No firmware was uploaded.
- Sonar host tests and disarmed PlatformIO profiles passed on the same head in [run 46421185467](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46421185467). The read-only source inventory audit passed in [run 46421185887](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46421185887).
- Boat portable host tests passed in [run 46376213974](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46376213974) at `85947b304ab060311692e1791bee35df79572046`. Boat/source, Boat/tests, Boat/tools, Common/source, tests, and tools are unchanged from that tested revision through current head `a472717`.
- This environment lacked usable Python, `g++`, and PlatformIO, so validation was obtained from GitHub Actions rather than local commands. Hardware-dependent work remains open: sign pin/voltage audits; commission sonar acquisition and real echo profiles; identify/calibrate Lucky D+T water-temperature wiring; validate BMP280 wiring/readings; verify sonar sleep and actual shield/transducer standby; and measure production dual-core RF timing, airtime, STOP latency, and watchdog behavior. Actuator commissioning and firmware upload remain locked; map integration remains postponed.

### Sonar analog-temperature request and BOM refresh — 2026-11-30

- Added the current priced BOM snapshot VER002 and its 2026-11-30 register. The two optional sonar candidates are Open Echo TUSS4470 shield (€71.19 converted from US$78; vendor listed out of stock) and Lucky 718LIC D+T transducer (€32.85 converted from US$35.99; official store listed backordered). Conversion uses the latest available ECB reference checked, 1 EUR = USD 1.0957 on 2026-11-27. Shipping, import charges and final VAT treatment are unconfirmed. Their €104.04 subtotal is not an available checkout quote. Existing base estimate remains €736.18 and was not fully refreshed in this focused review. The user-owned 4 MB Sonar ESP32 adds €0 new cost.
- Investigated the requested analog temperature reading “from a transistor.” Public manufacturer information reviewed confirms water-temperature functionality but does not identify a transistor/thermistor element, conductor mapping, bias conditions, voltage range, or calibration curve. Added `docs/SONAR_TEMP_ANALOG_INTERFACE_R1.md` documenting the required identification and calibration steps. No unsafe pin guess or uncalibrated conversion was added.
- Existing signed centi-degree Sonar → Boat → Remote transport remains the normalized software boundary; ADC acquisition and UART runtime remain disabled pending interface and pin audits. This update is documentation/BOM only; no firmware test or hardware measurement was performed.

### Boat/Remote software continuation — Remote sonar controls — 2026-11-30

- Boat's normalized sonar, water-temperature, and BMP280 readings continue through the existing telemetry-only path; no actuator policy changed. Remote now consumes saved local echogram settings: four palettes, slow/normal/fast profile-column cadence, a range-only echo-ping visibility switch, and shallow/deep on-screen alerts based on fresh depth.
- Replaced the misleading fish-arch toggle label with “echo pings (no azimuth).” The UI does not claim fish classification or target bearing. Alerts are visual only because the buzzer output remains gated off.
- Remote range/gain/sensitivity/noise/ping-rate choices remain local preferences and are not sent through Boat to Sonar. Sonar hardware controls, profile production, and temperature ADC remain unavailable until a matching driver/interface is confirmed.
- Source changes are in `Remote/source/sonar_display_preferences.{h,cpp}`, `Remote/source/settings_ui.cpp`, and `Remote/source/boat_ui.cpp`. No build or tests were run in this edit; Boat/Remote release versions remain unchanged.

### Remote-only sonar demo — 2026-11-30

- Added a Remote `DEMO` control that generates deterministic synthetic 128-bin echo profiles and feeds them into the existing echogram and top-view renderers. Two strong peaks produce range rings without invented bearing or fish classification. The circle uses a 7.5 m synthetic depth and the 15 m range scale.
- Demo data never enters `BoatState`, radio telemetry, or sensor samples. The demo path does not call sonar audio alerts and suppresses shallow/deep depth alarms. Status text identifies the simulation; Sonar Off/On remains a separate hardware request.
- Updated locally in `Remote/source/boat_ui.cpp`. No local build or tests, hardware check, upload, or release change is claimed. This source change and the documentation update are not on the GitHub branch.

### Online map cache policy foundation — 2026-11-30

- Added `Remote/source/online_tile_cache_policy.h`, a pure helper for parsing `Cache-Control` max-age/no-cache/no-store/must-revalidate and RFC 1123 `Expires`/`Date`, subtracting response `Age`, plus the OSM seven-day fallback, millis rollover, and ETag/Last-Modified validator selection. Fresh `must-revalidate` tiles are usable; stale fallback is left for the HTTP adapter to enforce after validation failure. Added `Remote/tests/online_tile_cache_policy_test.cpp` and a no-network Remote host-workflow step.
- No HTTP transport/response adapter, persistent cache, tile request, or PNG decoding is implemented. `mapSource_onlineAvailable()` remains false; OSM requests and ONLINE rendering are still disabled.
- The local environment has no C++ compiler or PlatformIO, so the host test and target build were not run here. Remote host CI will cover the helper only after an authorized branch sync.
- Historical map note: Google-only provider research is archived at `Remote/docs/archive/revisions/GOOGLE_MAP_TILES_ONLINE_INTEGRATION_VER029.md`; the active source is the bounded OSM viewport client. The earlier warning about cache/SD ownership is resolved in current source through cooperative cache service and long-file-owner gates; retain physical SD/display acceptance as open.
- Added `Remote/source/online_tile_request.h` for zoom-bounded XYZ validation, exact HTTPS OSM URL generation, and a stable app-identifying User-Agent. It is not connected to a transport or renderer; ONLINE availability remains false. No compiler is installed in the current shell, so this header was reviewed but not compiled.

### Remote startup status and OSM tile validation — 2026-12-01

- Added a temporary Remote startup status screen after display/touch, joystick ADC, physical controls, radio supervisor, storage, and UI initialization. It shows live Boat link, GPS, sonar, BMP280, water-temperature, SD, and offline-map status with green/amber markers, then opens the normal controls after 2.6 seconds. Missing or uncommissioned Boat sensors and optional SD/map storage do not trap the operator on the splash screen. The current startup sequence remains synchronous; this is a readiness summary, not a granular boot-progress animation.
- OSM PNG responses and cache reads now share a strict first-header check for a 256×256 PNG IHDR before accepting the body for persistence or future decoding. The cache's existing CRC check remains in place. This bounds image dimensions before a renderer decoder is added.
- Online rendering remains unavailable (`mapSource_onlineAvailable() == false`). LVGL LodePNG remains disabled: the built-in 128 KiB LVGL heap cannot hold a 256×256 decoded 32-bit tile. The next renderer step must select and verify a PSRAM-backed decode strategy, connect the single-request worker/cache to visible viewport tile slots, and add visible OSM attribution before making ONLINE selectable.
- Exact commit `8a75b63f5f23d34ee1f39e03af158af3dcea99b6` is synced locally and on `platformio-unified-r30h20`. Exact-head CI passed: Boat + Remote PlatformIO no-flash [run 46694827706](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46694827706), Sonar host and target [run 46694827826](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46694827826), Remote portable host tests [run 46694827802](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46694827802), read-only source inventory [run 46694827714](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46694827714), and ZIP packaging [run 46694827701](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46694827701).
- This verifies source/build contracts only; no physical startup screen, hardware link, sensors, map rendering, or device flashing was exercised. The startup status screen and OSM header-validation edits are included in these CI builds. Online OSM rendering remains gated off until decoder memory, cache/network-result ownership, viewport scheduling, and attribution are integrated.

### Current software sequence status — 2026-12-01

- **Map decoder/cache/source switching:** PSRAM-backed PNG row decoding, visible-viewport online tile requests, persistent SD cache and AUTO/ONLINE/OFFLINE selection are implemented. Exact commit `a2e88197d0cec4d85db8d8362e9b262015ce479d` passed Boat/Remote PlatformIO, Remote host, inventory, ZIP and R30H-90 bench compile in [run 46706565438](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46706565438) and related workflow runs. Device Wi-Fi, PSRAM pressure, SD/cache and display acceptance remain open.
- **Sonar profile software:** added `Sonar/src/echo_profile_envelope.h` and a gated `sendCapturedEchoProfile()` API to reduce complete 5,224-sample captures into 128 peak bins, using caller-supplied baseline/gain. Exact commit `796d67ae1485742237f50fcdd04d137ca646e0ae` passed host and all six disarmed PlatformIO profiles in [run 46720158688](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46720158688). The runtime remains disconnected; no ADC timing, front-end calibration, burst synchronization or live echo is accepted.
- **Water temperature:** the calibrated GPIO35 ADC reader is a compile-gated scaffold with no Lucky-specific transfer curve and no enabled pin audit. The exact probe interface, safe conditioning and multi-point thermometer calibration still need physical discovery; do not report synthetic calibration as real water temperature.
- **Production dual core:** Boat has a compile-only physical worker path with its production owner statically locked off. Remote keeps production radio ownership in the legacy loop; worker pieces are isolated and gated. No physical RF or STOP-latency acceptance exists. The current source/status audit and RF evidence prerequisites are in [`docs/CORE_ALLOCATION_R30H66.md`](CORE_ALLOCATION_R30H66.md).
- Branch `platformio-unified-r30h20` is synced through documentation commit `2cd47556`; local firmware/test toolchain lacks `g++` and PlatformIO, so the exact GitHub Actions results above are the verification evidence. No hardware upload was attempted.

### Sonar echo-profile receipt/retry — 2026-12-02

- Commit `83884f9fcfc052456dc593b81ad33c66c6e6b4c5` adds an authenticated receipt to the existing primary Remote heartbeat: bytes 2–3 carry the latest accepted sonar profile ID/chunk for up to 1.5 seconds. Boat advances only on a matching receipt, retries a lost fragment every 350 ms up to four total transmissions, and expires the full profile after 15 seconds. The session reset clears pending receipt/transfer state. Profile data remains primary-only and below command/STOP traffic.
- Exact-head CI passed on commit `83884f9f`: Boat + Remote PlatformIO no-flash [run 46824099905](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46824099905), Sonar host and all six disarmed target profiles [run 46824099852](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46824099852), Remote portable host [run 46824099854](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46824099854), source inventory [run 46824099865](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46824099865), and ZIP packaging [run 46824099893](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46824099893). An initial strict-compiler warning was fixed before the passing exact-head checks.
- This verifies compilation and existing host contracts only. It does not activate the Sonar acquisition/profile producer or establish real radio loss recovery, throughput, or STOP latency. Next hardware-dependent step: commission a measured profile producer and test retry/airtime over the actual primary radio after the Sonar shield and both endpoints are wired and signed off. Local checkout and GitHub branch are synced at `83884f9f`; the following checkpoint-document commit will advance both.

### Gated Sonar capture publisher — 2026-12-02

- Commit `4a8071a7a8a4bfd647340db20835383ceb8b4102` adds `Esp32DbtUartTransmitter::publishCapture()`, which accepts a complete ADC capture and explicit detector/envelope calibration. It reports depth detection and UART write results separately, emits DBT only for `FOUND`, and can send a valid 128-bin profile even when no depth crosses the detector threshold. A zero profile ID is rejected. This method is an API seam only; `main.cpp` does not instantiate it, and UART/sensor hardware remain disarmed.
- Sonar host and all six compile-only PlatformIO target profiles passed on the exact code commit in [run 46918583870](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46918583870). The capture-to-radio application remains incomplete until calibrated capture is wired to the UART runtime; no real echo, depth, range, or transmission was measured.
- Latest code is synced at `4a8071a7`. Remaining software step after the shield's burst and sampling parameters are measured: call the gated publisher from a complete-capture runtime and verify profile arrival on Boat. Physical acquisition and calibration remain blocked on hardware signoff.

### Reserved sonar profile ID guard — 2026-12-02

- Commit `fe2a340d59682e2a9d1eefde866174388d0becc1` makes `Esp32DbtUartTransmitter::sendEchoProfile()` reject null bin data and profile ID zero. This matches Boat's use of ID zero as “no profile receipt” and prevents producing a frame Boat will reject.
- Sonar host and all six disarmed PlatformIO target profiles passed on the exact commit in [run 46919602866](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46919602866). No Sonar runtime, ADC, TUSS4470, or UART hardware was activated. The synced branch is `platformio-unified-r30h20` at `fe2a340d` before this documentation commit.

### Heartbeat receipt codec contract coverage — 2026-12-02

- Commit `19604c2d34f3403f51b73953482f5f4aac1e30a7` adds matching Boat and Remote codec cases for valid sonar receipt IDs/chunks, last-chunk bounds, zero-ID/nonzero-chunk rejection, out-of-range chunk rejection, and reserved-byte rejection.
- Exact-head checks passed: Boat host [46921117304](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46921117304), Remote host [46921117543](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46921117543), Boat/Remote PlatformIO no-flash [46921117036](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46921117036), and ZIP package [46921117108](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46921117108). The Sonar code is unchanged from the prior passing host/all-six-target run [46919602866](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46919602866).
- This verifies heartbeat wire encoding/decoding only. It does not simulate sender retry deadlines, received-radio loss, throughput, or STOP latency. The local branch and checkout are synced at `19604c2d` before the checkpoint-document commit.

### Sonar profile retry state-machine coverage — 2026-12-02

- Commit `9e7fd2cc82b3943ddf36d212d1ae48d69102a2de` centralizes profile transfer/retry state in `Common/source/sonar_profile_tx_v1.h`; staged Boat and Remote copies are kept in sync. Boat legacy and async send paths now use the same policy for transfer expiry, matching receipts, retry cadence, per-chunk transmission count, and session reset.
- Added `Boat/tests/sonar_profile_tx_v1_test.cpp` and strict C++11 CI coverage for ID/chunk matching, stale/duplicate/premature ACKs, 350 ms retry timing, four transmission maximum, 15 s expiry, final-chunk completion, session reset, and `millis()` rollover. The test deliberately claims each retry only once.
- First CI attempt caught a double-poll assumption in the test and missing generated-file ignore entries. Commit `fab85eca` corrected both. Exact-head checks on `fab85eca` passed: Boat host tests [46923320110](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46923320110), Boat/Remote PlatformIO no-flash [46923319980](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46923319980), Sonar host and all six disarmed target profiles [46923320317](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46923320317), source inventory [46923320221](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46923320221), and package [46923320242](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46923320242).
- This closes the software-policy and compile-test gap only. No radio loss, physical throughput, STOP latency, Sonar acquisition, or board runtime was measured. `g++` and PlatformIO are unavailable locally; the above GitHub Actions checks are the verification evidence. Next hardware step remains a commissioned sonar profile producer followed by two-endpoint retry/airtime/STOP tests. Local branch and remote branch are synced at `fab85eca` before this note.

### Remote sonar receipt freshness coverage — 2026-12-02

- Commit `262ed00ea6f392622646d83f5f2dca0a76b088d9` extracts Remote's 1.5 s latest-fragment heartbeat receipt into `Common/source/sonar_profile_ack_v1.h`. The existing critical-section lock and receipt update only after authenticated primary fragment validation are preserved.
- Added strict C++11 tests for ID/chunk validation, latest-receipt replacement, inclusive 1.5 s freshness, clear/reset, and unsigned `millis()` rollover. Exact-head checks passed: Remote host [46924970695](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924970695), Boat host [46924970714](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924970714), Boat/Remote PlatformIO no-flash [46924970805](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924970805), Sonar host and all six disarmed target profiles [46924970703](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924970703), source inventory [46924971506](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924971506), and package [46924970757](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924970757).
- This validates host policy and compiles firmware without upload. No live RF, Sonar acquisition, throughput, STOP latency, or board runtime was measured. The software receipt/retry path is ready for hardware commissioning after a calibrated profile producer and the radios/boards are available. Current code commit is `262ed00e`; this note is pending sync.
### Lucky D+T digital thermometer and simulation acceptance — 2026-12-02

- Owner selected a normalized digital temperature sample from the Lucky D+T sonar path, not an external DS18B20. The existing Sonar→Boat→Remote digital temperature framing and UI are implemented; the exact transducer-to-Sonar electrical output and source decoder are not.
- The official [718LIC wired D+T listing](https://www.luckylaker.com/products/luckylaker-sensor-718lic) advertises water-temperature capability and says the cable probe needs its fish-finder monitor, but does not publish an electrical digital interface or message format. See [`docs/LUCKY_DT_DIGITAL_TEMPERATURE_R1.md`](LUCKY_DT_DIGITAL_TEMPERATURE_R1.md). No guessed decoder or simulated live reading is enabled.
- The owner wants final Boat and Remote software acceptance to proceed despite absent physical measurements. Continue software builds, host tests, and explicit simulation; surface absent/stale hardware readings honestly. Simulation is not evidence that the actual sonar, power rails, propulsion, or solenoid outputs are physically safe or commissioned, so existing fail-safe hardware gates remain in force.

### KiCad combined-shield nominal fit trial — 2026-12-02

- Installed KiCad 10.0.8 and created a mechanical-only board model/generator under `docs/PCB_DESIGN/combined_fit_trial/`. Nominal 77 × 79 mm body/courtyard/USB/AFE rectangles passed the generator's geometry assertions. KiCad CLI reports zero DRC violations for this shell model; no electrical nets or production footprints are present.
- The model assumes a generic 40-pin classic ESP32 clone. Espressif's official DevKitC V4 header map has 19 pins per side (38 total), so the user's stated 40-pin board remains unidentified and its outline/socket footprint is not verified. The 1.20 mm module courtyard gap, 1.10 mm AFE band gap, and 2.60 mm USB edge margin are nominal only; antenna clearance, USB access, AFE fit, and 3D fit are unverified.
- Use [`docs/PCB_DESIGN/combined_fit_trial/flytec_combined_fit_trial.svg`](PCB_DESIGN/combined_fit_trial/flytec_combined_fit_trial.svg) for the CAD-generated 2D preview. Do not treat the shell-model DRC as electrical DRC or the geometry assertion as hull fit. The official 38-pin guide is [Espressif ESP32-DevKitC V4](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html).

### Local firmware builds and CAD verification — 2026-12-03

- Installed PlatformIO Core 6.2.0 and KiCad 10.0.8 locally. Boat `boat_n32r16v_diagnostic` and Remote `remote_waveshare_43_diagnostic` both compiled successfully. The Remote first clean dependency build took about 15 minutes; the cached repeat completed in 49.6 seconds. PIO reported Boat 27,720/327,680 bytes RAM and 383,476/3,145,728 bytes flash; Remote 224,308/327,680 RAM and 1,673,359/3,145,728 flash. These sizes follow configured profiles and do not verify physical flash/PSRAM chips.
- All six Sonar targets compiled successfully: `devkitc_v4_compile`, `devkitc_v4_adc_api_compile`, `devkitc_v4_spi_api_compile`, `devkitc_v4_uart_api_compile`, `devkitc_v4_power_uart_compile`, and `devkitc_v4_temp_adc_api_compile`. Main target size was 22,116/327,680 bytes RAM and 265,228/1,310,720 bytes flash. Upload remains denied, and all capture/temperature/TUSS/UART runtimes remain gated.
- KiCad's mechanical placeholder board and generator pass nominal rectangle checks and CLI DRC reports zero violations. This checks only the shell and unnetted header pads; the 40-pin clone has no exact manufacturer footprint, no electrical schematic/nets, and no hull model. The Sonar GPIO35 ADC scaffold is not a Lucky D+T digital driver; the sensor source protocol remains undocumented. No real temperature, sonar, RF, STOP latency, power, propulsion or physical boat operation was validated.

### Online map cache validation follow-up — 2026-12-03

- Commit `82e3197c9aa03b17cb046e28d9729394dd7c3634` changes Remote's online-tile flow to fully decode/CRC-check an HTTP PNG before persisting it. A cached PNG that fails decode is invalidated and the renderer attempts a clean online fetch, preventing a corrupt cache entry from looping indefinitely.
- Exact-head GitHub Actions passed: Remote portable host tests [47046505919](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47046505919), Boat + Remote no-flash PlatformIO builds [47046505951](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47046505951), source inventory [47046505843](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47046505843), and ZIP packaging [47046506086](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47046506086). Local Remote build did not reach compilation because PlatformIO exhausted available disk while unpacking a new RISC-V toolchain; CI provides exact-head compile evidence.
- This verifies source/build contracts only. It does not exercise a phone hotspot, SD card, PSRAM, TLS, OSM response or physical display. The cache and online map continue to require device acceptance.

### Remote hotspot/map settings accuracy — 2026-12-03

- Commit `cbe7f55f547964a14bd39f5012bba35a886c9823` replaces obsolete Settings text claiming ONLINE maps were unintegrated and required Google credentials. The UI now describes OSM tiles, the Wi-Fi/GPS-UTC/internet/TLS prerequisites, SD fallback, and visible attribution; `map_source.h` and the map-source catalogue now match the implemented OSM pipeline.
- Exact-head checks passed: Remote portable host [47047599764](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47047599764), Boat + Remote no-flash PlatformIO [47047599815](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47047599815), ZIP packaging [47047599848](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47047599848), and source inventory [47047599946](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47047599946).
- The UI describes code capability; a real phone hotspot, map requests, SD cache, PSRAM decoder, TLS and display still need device validation. The local C++ target build could not install its toolchain due to disk-space exhaustion; hosted CI compiled both targets successfully.

### Lucky D+T source-interface research — 2026-12-03

- Manufacturer materials confirm the wired DT-interface transducer supports both depth and water-temperature measurement, but do not document a direct digital output, conductor mapping, signal level, waveform, framing, or temperature conversion for a third-party ESP32. See [LUCKYLAKER 718LIC product info](https://www.luckylaker.com/products/luckylaker-sensor-718lic), [D+T transducer listing](https://www.luckylaker.com/products/luckylaker-sensor-1108), [wired/DT interface explanation](https://www.luckylaker.com/pages/wireless-sonar-vs-wired-sonar), and the [official manual download page](https://www.luckysonar.com/pages/lucky-download).
- The selected firmware contract remains a normalized digital sample over Sonar→Boat→Remote. Do not equate that contract with a proven digital output on the transducer cable; exact acquisition remains unimplemented pending documentation for the exact probe/monitor interface.

### Lucky D+T RS-232 / RS-485 review — 2026-12-03

- No reviewed manufacturer source documents RS-232, RS-485, NMEA, a serial port, or connector pinout for the wired 718LIC D+T transducer or FF718LIC-T monitor. The Lucky cable transducer is specified to work with a fish-finder monitor; its D+T capability does not identify an electrical transport standard.
- The Sonar GPIO22 TX → Boat GPIO21 RX 115200-8N1 link is Flytec's separate, unsigned UART data path. It is not a Lucky-probe serial interface. Current Sonar shield notes have no RS-232/RS-485 transceiver.
- Next evidence needed: exact transducer and compatible monitor model plus manufacturer documentation for an output port, pinout, voltage, and protocol. Do not wire the probe directly to ESP32 UART/ADC or select RS transceiver hardware by assumption. See [`docs/LUCKY_DT_DIGITAL_TEMPERATURE_R1.md`](LUCKY_DT_DIGITAL_TEMPERATURE_R1.md).

### Software sonar simulation, STOP coverage and local PlatformIO recovery — 2026-12-03

- Added deterministic sonar simulation subtype 12, separate from measured subtype 11. The synthetic integer profile passes through the Boat stop-and-wait profile sender, Boat radio payload encoder and authenticated RadioFrame, then the Remote decoder, bounded reassembler and display model. Remote UI labels it as simulation/not live; it does not set measured depth/profile validity, sonar-active state, alarms, or actuator permissions. The simulation pipeline is a host/preview path only; no production simulator transmitter was enabled.
- Extended the Remote async-TX host regression to check that queued pre-STOP motion cannot reach the PHY after STOP invalidates its generation. Existing activation-lock checks still require production radio workers to remain disabled.
- Moved the project PlatformIO Core/packages/toolchains to `D:\FlytecPlatformIO`; the repo-local `.platformio` path is a junction to that location. Added a standalone PlatformIO 6.2.0 CLI environment at `D:\FlytecPlatformIO\cli-venv` and set the user-level `PLATFORMIO_CORE_DIR` to D:. Clean local Boat, Remote, and Sonar builds and the end-to-end sonar/STOP CI checks have since passed; see the verified results below.
- Exact Lucky D+T monitor/probe interface and 40-pin ESP32 model remain unconfirmed. Keep sensor decoder, RS-232/RS-485 transceiver, and production shield footprints unselected until those exact models are identified.

### Verified sonar simulation, dual-core safety, and local builds — 2026-12-03

- Exact source commit `862d5aaf484ebf2482ecd016693212e127960c6b` passed its hosted checks: Remote portable host [run 47164364640](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47164364640), Boat portable host [run 47164364885](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47164364885), Sonar host and target [run 47164364753](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47164364753), Boat + Remote no-flash PlatformIO [run 47164364642](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47164364642), dual-core lifecycle [run 47164364657](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47164364657), transport queue stress [run 47164364616](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47164364616), standalone bench compile [run 47164364840](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47164364840), mock target [run 47164364699](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47164364699), source inventory [run 47164364831](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47164364831), packaging [run 47164364618](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47164364618), and Boat R24 safety gates [run 47164364588](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47164364588).
- Local Windows builds passed with the standalone PlatformIO CLI and project packages/build caches on `D:\FlytecPlatformIO`: Remote `remote_waveshare_43_diagnostic` (RAM 68.6%, flash 53.2%, 17:05); Boat `boat_n32r16v_diagnostic` (RAM 8.5%, flash 12.2%, 4:12); and Sonar `devkitc_v4_compile` on generic 4 MB ESP32 (RAM 6.7%, flash 20.2%, 1:22). No firmware was flashed.
- The six local Remote worker-activation lock unit tests pass. Production radio-worker ownership remains compile-locked off; STOP host coverage is software evidence only and does not establish real RF STOP latency or production dual-core acceptance.
- PlatformIO CLI, core packages, project package caches, and `.pio` build caches were moved to D: (with project-local junctions). Python itself remains installed under the user profile on C:, and unrelated installed applications were not relocated. This recovered local firmware compile capacity; it does not mean every installed Windows application is on D:.
- The synthetic sonar profile remains a host/preview-only data path marked not-live in Remote UI. Lucky probe transport/temperature decoding, 40-pin ESP32 exact model confirmation, sonar acquisition calibration, and physical measurement acceptance remain pending hardware identification and bench tests.

### Software-only sonar and dual-core verification follow-up — 2026-12-03

- Remote's deterministic sonar end-to-end host test now also covers reverse-order fragment reassembly, rejection of nonzero final-chunk padding, the inclusive 5-second synthetic-profile freshness boundary and expiry, and preference for measured data whenever both profile sources exist. Exact Remote host run [#587](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47167448329) passed on `a5dd00b756683f411d66551c0d46ad29b4d3d027`.
- Sonar UART tests now cover power REQUEST/OFF and ACK/ON frames, command IDs, checksum rejection, and magic-prefix resynchronization. This verifies protocol framing only; it does not prove a GPIO wake pulse or ESP32 deep-sleep transition. Exact Sonar host and six target-profile workflow [#35](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47167777167) passed on `216ffc6c36559854b31f0dec9d501a02a4fbf2fb`.
- Boat/Remote no-flash PlatformIO [#872](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47167448254) and ZIP packaging [#3205](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47167448232) passed. Local D: PlatformIO also passed all six Sonar profiles: `devkitc_v4_compile`, `devkitc_v4_adc_api_compile`, `devkitc_v4_spi_api_compile`, `devkitc_v4_uart_api_compile`, `devkitc_v4_power_uart_compile`, and `devkitc_v4_temp_adc_api_compile` (4:22 total). Remote worker-activation lock unit tests passed 6/6 locally.
- The synthetic sonar stream and UI remain clearly marked as demo/not-live, and cannot set measured depth/profile, sonar-active, alarms, or actuator safety. Production radio-worker ownership remains disabled. No firmware was flashed.
- Software-only verification is complete to the current hardware boundary. Remaining acceptance depends on identifying the exact 40-pin ESP32 and Lucky D+T probe/monitor interface; validating UART/wake/AFE wiring, live acquisition and temperature calibration; measuring RF throughput and STOP latency; and completing bench dual-core, buzzer-GPIO, and physical sonar standby/wake checks. Do not select a probe decoder, RS-232/RS-485 transceiver, or production shield footprints without the exact hardware evidence.

### Remote joystick menus and AUTO map tile fallback — 2026-12-04

- Commit [`c67e5b2d`](https://github.com/vankatad4-hue/BaitBoat-Update/commit/c67e5b2d1deb0ee8733fb846eca799c498c4143a) adds left-stick menu navigation on non-main screens. Up/down moves LVGL focus, left/right sends key events to the focused control, the physical OK button activates the focused control, and touchscreen navigation remains available. While a menu is active the joystick cannot emit propulsion commands; neutral mission-stick evidence continues. Closing a menu requires all joystick axes to return to calibrated neutral before normal motor control can arm. Submenu rebuilds and invalid ADC samples also require neutral before focus movement resumes.
- Commit [`5338c30f`](https://github.com/vankatad4-hue/BaitBoat-Update/commit/5338c30f187f654d9ec5418f677ad7220a207346) corrects the `millis()` rollover test deadline. The exact Remote host workflow passed: [run 47275790728](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47275790728). The exact Boat + Remote no-flash PlatformIO workflow passed: [run 47275790694](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47275790694). Project ZIP packaging passed: [run 47275790756](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47275790756).
- Commit [`7826e617`](https://github.com/vankatad4-hue/BaitBoat-Update/commit/7826e6179af4d43288574d0ba15574112668d1bb) adds the per-tile AUTO fallback: if an offline pack covers a missing online XYZ tile, the Remote displays that SD tile while online loading/retry continues. Valid online pixels replace the fallback after decoding. Explicit ONLINE and OFFLINE modes remain source-authoritative; attribution reflects the visible online and offline tiles. Exact-host Remote tests [run 47278858620](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47278858620), Boat + Remote no-flash PlatformIO [run 47278858663](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47278858663), source inventory [run 47278858603](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47278858603), project packaging [run 47278858528](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47278858528), and local Remote target build `remote_waveshare_43_diagnostic` all passed. No firmware was flashed.
- No device was flashed. Physical focus appearance, joystick center calibration/handback, mixed online/offline rendering with a real SD map pack, phone-hotspot requests, GPS/heading rotation, PSRAM pressure, and network/cache failure behavior remain NOT_RUN pending hardware and a representative map pack. Software acceptance does not establish those physical/display results.

### Sonar, Remote and map source consistency audit — 2026-12-04

- Renamed the active Boat UART adapter and pin/build symbols from Open Echo to Sonar (`BoatSonarUartPort`, `BOAT_SONAR_UART_*`, `boat_sonar_uart_compile`). Removed unused Open Echo shield CS/IO/OUT/VOUT pin placeholders from the Boat GPIO map; the custom TUSS4470 front end belongs to the separate sonar ESP32. Historical Open Echo DBT parser and reference notes are retained as protocol provenance, not as the selected shield.
- ADS1115 address `0x4A` is the fixed firmware design choice and requires ADDR tied to SDA. Added the strap to the Remote carrier draft netlist. The exact ADC module/carrier is not identified or physically checked, so its real strap remains unconfirmed.
- Official release markers are recorded in `Boat/releases/VERSION` (`014`) and `Remote/releases/VERSION` (`028`), with release notes, root README and checksums; they are not required to appear in source headers. Both remain unchanged.
- Sonar transfer is confirmed from the shared protocol headers: 128 bins / 5 per fragment rounds up to 26 fragments; ACK retry is 350 ms, transfer expiry 15 s, and the per-fragment limit is four transmissions. Remote echogram history is 64 columns.
- Production radio workers have no single `PRODUCTION_WORKER_ENABLED` flag. Boat physical-task code states it is not instantiated by production; Remote worker startup requires explicit commissioned/authorization inputs and exclusive legacy-owner retirement. The current production paths remain legacy-owned; isolated bench targets exercise the worker path.
- At this audit snapshot, Remote buttons 12/13 were no-ops. Subsequent commits implemented the local Slow/Fast stick profile and a disabled candidate Lights request/status path; see the Dec 5 current-status entry below.
- OSM online code sets an identifying User-Agent in `online_tile_client.cpp`, restricts requests to the fixed OSM HTTPS host, and has one request/result slot. The renderer requests only viewport tiles; the client API has no bulk/offline-area download operation. Offline area tools are separate. No separate rate-limit guard was identified in the client.
- The three root Remote CAD ZIPs have distinct SHA-256 values, so none is an exact duplicate. Keep release/print artifacts and historical milestone evidence; continue using the root README as the project guide and append progress to this revision log/checkpoint rather than creating a document per increment.
- The ADS1115 physical strap, exact controller/module revisions, sonar electrical levels, and map service behavior remain hardware/network evidence gates. No builds or tests were run for this documentation/source-name cleanup yet; official Boat VER014 and Remote VER028 remain unchanged.

### Permanent master specification — 2026-12-04

- Created [`MASTER_PROJECT_SPECIFICATION.md`](MASTER_PROJECT_SPECIFICATION.md), the permanent requirements/design baseline (what we are building), and linked it from the root README. This checkpoint remains the chronological progress, evidence, blockers and next-task record (where we are).
- Read both before new development. Update the specification for accepted requirements/design changes, this checkpoint for implementation/test/acceptance progress, and both where applicable; retain superseded decisions in revision history. The 27-section specification reconciles the latest 12-key Remote, combined Boat/Sonar carrier proposal, unverified Lucky temperature interface, hybrid maps and production activation gates.
- Master specification creation commit: `9f1bd27ab48818cc652939ae5ef84e62a6b2bef1`; README link commit: `6ff3191a4c5c3eb09ccdff4155dfb8c52ac5ce8a`. Documentation only; no firmware, release marker or physical acceptance change, and no new tests claimed.

### Remote Slow/Fast local stick profile — 2026-12-04

- Activated button ID 13 only as a **local development candidate**, with no added Boat command, GPIO, or autonomous speed policy. Full retains existing signed range at boot; Slow provisionally halves both mixed stick outputs, including temporary operator override. The 50% ratio is a software design default for owner review, not measured vessel speed. Lights ID 12 stays inactive pending an electrical output and authenticated command review.
- Consume each speed request at the next joystick update; invalid samples, menus, calibration, STOP, failsafe, non-manual, backup or active motor status discard it. An accepted toggle requires confirmed primary manual operation and fresh neutral sticks, clears the manual arm and returns without sending motion on that tick; normal neutral re-arm is still required. Bulgarian manual-mode label displays the selected profile.
- Added a pure C++11 signed-scaling and one-shot request regression to Remote host CI. The standalone regression was executed locally with strict compiler warnings and passed before sync. No full Remote target build, physical speed/STOP test, hardware activation or release change is claimed yet; inspect CI for the new commit before reporting target acceptance.
- Updated the master specification and current electrical button/carrier notes. Next: verify Remote host and PlatformIO CI, then review the Lights electrical/command interface and complete the combined Boat/Sonar schematic without enabling unsigned outputs.

### Lights via Sonar coprocessor — candidate, 2026-12-04

- Previous Slow/Fast source commit `49d2edcae1986294eb94aad17af1e4f30fcd9660`: all five triggered workflows completed success, including [Remote host and new speed-profile regression](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47302646340), [Boat/Remote PlatformIO no-flash](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47302646583), [Sonar tests/targets](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47302646246), inventory and packaging. Physical tests remain pending.
- Owner suggested using the independent Sonar ESP32 for light control. Reserve GPIO4 as unsigned candidate, with compile-time conflict checks and no runtime binding. Existing Boat MCP motor/solenoid adapters write complete port latches; no Boat pin/port changes.
- Candidate design uses a separate default-off load driver controlled by GPIO4, independent AFE/light states, no deep sleep while lights are on and wake for light-only requests without enabling TUSS4470. Proposed explicit ON/OFF via authenticated Remote→Boat→Sonar with correlated result, no new radio ID selected yet; no live command/driver enabled. Check actual lamps, clone header, power, EMI, wake and loss-link/RTH policy before activation.
- Updated master specification Rev 1.2, combined PCB requirements, Sonar continuation and Remote button crosswalk. Next: review actual light circuit and finalize independent auxiliary power and UART protocol; verify new CI. No local or physical tests claimed for this candidate pin change, no firmware upload or release change.

### Lights auxiliary protocol — disarmed contract increment, 2026-12-04

- Added shared candidate UART ON/OFF and result codec (`sonar_light_v1`), single-owner Boat-to-Sonar control parser, bounded one-outstanding transaction and independent sonar/light sleep policy. CRC16 protects framing; it is not radio authentication. Reject malformed, mismatched and stale replies; unknown output/result cannot certify OFF or applied illumination.
- Added a dedicated host regression to Sonar CI. No live GPIO, UART handler, radio command ID, Remote button or actuator behavior changed. No local test or new target pass claimed before CI.
- Next: verify this exact commit's CI; integrate guarded Boat/Sonar UART wake/response path with exclusive binary/DBT parsing and a single UART owner, then add authenticated primary RF command/ACK and Remote indication. Keep light driver unsigned and disabled; verify original lamp load and electrical design before enabling. No official release change.

### Lights UART adapter and driver candidate — 2026-12-04

- Verified prior 13da4b2 Sonar protocol host test and six target profiles passed ([CI](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47304244312)). Integrated exclusive binary/DBT receive ownership, light request/wake adapter with mutual exclusion, and compile-gated Sonar request handler and sleep policy. Added nested-frame regression. Both lighting runtime gates remain hard zero; no RF command selected/active. No fresh compile or physical test claimed.
- Driver candidate: one external DFRobot DFR0457 (Farnell BG 2946078, €3.36 ex VAT) for two compatible lamps together; bare LEDs need individual current limiting. Master specification Rev 1.3, PCB design, priced BOM candidate addendum and Sonar checkpoint updated; lamp characteristics, driver default-off and supply/fuse, EMI and actual sleep/wake still unverified.
- Next: verify current CI including Boat sonar UART compile profile where available; implement primary authenticated RF command and session/STOP cancellation with correlated result, then Remote button/status. Do not activate GPIO4 until audited. Official releases unchanged.

### Lights regression repair — 2026-12-04

- New Sonar host CI run 47305169001 failed to compile only the added nested-frame test: the ASCII dollar-character insertion duplicated the test tail and left an unterminated literal. Restored a single test body and used numeric ASCII 0x24. No production code change in this repair; recheck fresh CI before reporting success.

### Auxiliary Lights authenticated RF and Remote indicator candidate — 2026-12-04

- Corrected nested-frame Sonar host and all six target checks passed (47305401629); prior adapter revision 4d5b613 Boat/Remote compile and host tests passed. Previous protocol revision 13da4b2 workflows all passed.
- Reserved wire command CMD_LIGHTS_SET=12 with explicit desired state, zero motor bytes, primary-only action frame and ACK type 12. Preserved STOP scheduling; no backup permission. Added pre-admission Remote ACK reservation, Boat application callback and correlated result/cancellation on STOP, link loss, mission change or session generation change. Cancellation means unknown outcome, not physical OFF.
- Connected Remote button 12 to a compile-only request/status path; Bulgarian footer distinguishes disabled, pending, last correlated ON/OFF ACK and unknown. Unknown state requires explicit OFF first. No command is emitted because REMOTE_LIGHT_COMMAND_ENABLED=false, Boat UART light gate is hard zero and Sonar GPIO4 gate is hard zero. Actual lost-link/RTH light behavior still requires owner review; ACK is not optical/current feedback.
- Extended existing codec/ACK/application regressions. All new code remains unverified until exact-revision CI; no new local/physical test pass claimed. Next verify CI and fix regressions, add simulated application result/cancellation coverage, complete driver electrical audit and physical acceptance. No official release change.

### Lights integration verification coverage and driver schematic — 2026-12-04

- Verified 05e1137 Boat host ([47306932964](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47306932964)), Remote host ([47306932763](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47306932763)) and Sonar host job passed. Current full target checks were still running at that inspection. Earlier corrected Sonar UART adapter CI passed all six profiles.
- Expanded Boat application simulated lighting test for matching/mismatched ACK, primary-only control, unknown outcome, timeout and generation invalidation. Added dedicated no-flash Boat sonar UART profile job to Sonar workflow. New CI not yet verified.
- Master specification Rev 1.4 and Sonar checkpoint updated; DFR0457 V1.0 manufacturer schematic confirms high-side switch and pin mapping, documented as candidate only. One driver for both compatible lamps; actual light electrical data, supply/fuse/current limiting, switch/reset behavior, physical fit and sonar EMI remain open. No approval to energize; no release-marker change.

- The ADS1115 physical strap, exact controller/module revisions, sonar electrical levels, and map service behavior remain hardware/network evidence gates. At the time of this audit, builds/tests had not yet run; the subsequent exact-head CI result is recorded below. Official Boat VER014 and Remote VER028 remain unchanged.

### Audit commit CI and current map/software state — 2026-12-05

- The renamed Boat sonar adapter and audit updates were pushed as `f8b55b5c56ec86d1a593d632542362aaa7452e46`. Exact-push GitHub Actions all passed: Remote host [47283700934](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47283700934), Boat host [47283700822](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47283700822), Sonar host/target [47283700708](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47283700708), Boat+Remote no-flash PlatformIO [47283700794](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47283700794), dual-core bench [47283700669](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47283700669), mock target [47283700750](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47283700750), source inventory [47283700771](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47283700771), and ZIP packaging [47283700667](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47283700667).
- Current software baseline includes viewport-only OSM requests, PSRAM PNG decode, SD cache, attribution, source selection, and AUTO offline-tile fallback; Remote joystick menu navigation/neutral handback; and explicitly marked synthetic sonar profile transport/rendering. The Dec 4 menu/map host, target, inventory and package results are above. These checks do not prove physical hotspot, TLS, SD/PSRAM/display performance, sonar acquisition, RF throughput, or physical dual-core behavior.
- No reliable sonar probe decoder, production pinout, CAD footprint, or physical operational claim can be selected until the exact controller/module and Lucky probe/monitor interface are identified. Continue source-only work only for a concrete software defect or bounded simulation requirement. Boat VER014 and Remote VER028 remain unchanged.

### Upstream Lights and Slow/Fast integration audit — 2026-12-05

- Integrated remote branch commits through 280d02985f07e96fb02f183bab0dafbb3ed48996 after a local checkpoint commit conflicted with upstream checkpoint additions. The local checkpoint was rebased onto the current branch; no upstream source work was discarded.
- Slow/Fast button 13 now uses a local Remote profile: Full is the boot default; Slow applies provisional 50% signed scaling after mixing to operator-driven output. A toggle is one-shot and only accepted on fresh neutral sticks with confirmed primary manual mode and no reported active motors; the toggle tick sends no motion and requires normal neutral re-arm. This is not a measured speed guarantee.
- Lights button 12 has an authenticated primary-link Remote-to-Boat command and correlated candidate result path to the Sonar ESP32. The Remote flag REMOTE_LIGHT_COMMAND_ENABLED remains false; Boat BOAT_SONAR_LIGHT_UART_ENABLED is statically required to be zero; Sonar FLYTEC_SONAR_LIGHT_ENABLED defaults to zero and the source requires an audit signature before GPIO use. A UI ACK means the command was applied in software, not that lamp current or illumination was measured. Do not energize the candidate driver until lamp supply/current, driver default-off behavior, GPIO/header route, and lost-link policy are reviewed.
- Exact-push workflows on the upstream head passed: Boat host [47307380060](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47307380060), Sonar host/target [47307379802](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47307379802), Boat+Remote no-flash PlatformIO [47307379843](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47307379843), and project packaging [47307379899](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47307379899). No local build/test or hardware check was run in this continuation.
- Current branch: platformio-unified-r30h20; Boat VER014 and Remote VER028 unchanged. Remaining software work: review the disabled light path against the master spec and continue focused source-only tasks. Five repository skills now capture continuation, firmware verification, sonar, map policy, and hardware gates. Physical sonar acquisition, Lucky D+T interface, lamp electrical behavior, RF throughput/STOP latency, and dual-core acceptance remain hardware dependent.

### Sonar control-frame wake timing audit — 2026-12-05

- Reviewed the disabled auxiliary-light request path. The shared wake-pulse completion sets the candidate 500 ms boot-settle deadline before either sonar-power or light frames can be sent; the suspected early-send issue was not present.
- Renamed the Boat UART deadline from power-specific to control-specific and documented that it gates both control frame types. This is a behavior-preserving clarity change. No build/test, flash, or hardware check was run. Runtime gates remain disabled.

### Combined Boat + Sonar shield CAD audit — 2026-12-05

- Reconciled the current carrier requirements and assembly BOM to the owner-approved two-board topology: one combined Boat + Sonar carrier and a separate Remote carrier. The older three-board preview is now explicitly historical in the current requirements.
- Ran the existing KiCad 10.0.8 mechanical fit generator: nominal 77 × 79 mm rectangle checks passed, including 1.20 mm module-courtyard spacing, 1.10 mm AFE-band spacing, and 2.60 mm USB edge margins. KiCad CLI DRC on the stored placeholder PCB reported 0 violations and 0 unconnected pads.
- This is software-only geometry evidence. The board contains generic module outlines and unnetted placeholders; the exact 40-pin Sonar DevKit model, real connectors/AFE footprints, hull opening, mounting holes, height, antenna zones, schematic/ERC, and electrical routing remain unverified. Zero DRC violations do not establish physical fit or fabrication readiness.
- No firmware build/test or hardware check was run. Next design gate: match the exact Sonar DevKit revision and update its CAD outline before using this fit result as a footprint decision; retain all unapproved signal and power links as DNP.

### Owner-confirmed 38-pin Sonar board fit update — 2026-12-05

- The owner confirms the Sonar ESP32 board has 38 header pins (19 per row), resolving the earlier 38-versus-40 count discrepancy. The exact manufacturer, product/revision, row spacing, body, USB projection and antenna geometry remain unidentified.
- Updated the combined Boat + Sonar mechanical trial to use 19 × 2 Sonar pads and refreshed its SVG preview. Nominal rectangle checks pass at 77 × 79 mm: 1.20 mm module-courtyard gap, 1.10 mm AFE reserve gap and 2.60 mm USB-edge margins. KiCad 10.0.8 DRC reports 0 violations and 0 unconnected pads for the placeholder board.
- These are modeled-geometry checks only. The module outline and socket remain generic; exact footprint fit, hull/cover clearance, electrical schematic/ERC/routed-board DRC and fabrication readiness are not established. No firmware tests/builds or hardware checks were run.
- Next CAD gate: identify the exact 38-pin board/revision and import its manufacturer CAD before treating the model as dimensionally verified. Boat VER014 and Remote VER028 remain unchanged.

### ESP32-DevKitC V4 reference-dimension fit update — 2026-12-05

- The owner had linked Espressif's ESP32-DevKitC guide and confirmed 4 MB / 38 pins. The official guide lists 4 MB ESP32-DevKitC-32E and -32UE variants; its dimension drawing gives a 48.26 × 27.94 mm outline, 25.40 mm row spacing, and 2.54 mm pitch. Updated the Sonar mechanical reference to those published values and moved its USB projection to the board end. Exact 32E/32UE antenna variant and genuine-vs-clone status remain unverified.
- Regenerated the 77 × 79 mm fit model and SVG. Deterministic rectangle checks pass: 1.18 mm module-courtyard gap, 2.60 mm Boat-courtyard-to-AFE gap, 0.67 mm generic Sonar USB-to-AFE gap, and 1.10/14.17 mm USB-to-carrier-edge margins. J_SONAR contains 38 pads. KiCad 10.0.8 DRC: 0 violations, 0 unconnected pads, 0 footprint errors.
- The Boat outline and both USB plug projections remain nominal rectangles; no electrical schematic/nets, antenna keepouts, enclosure geometry, or exact module revision CAD are included. Results do not establish enclosure fit or fabrication readiness. No firmware tests/builds or hardware checks were run.
- Next CAD gate: confirm the actual 32E, 32UE, or clone variant and use its connector/antenna CAD; then verify the Boat module outline. Boat VER014 and Remote VER028 remain unchanged.

### Both controller outlines updated to Espressif references — 2026-12-05

- Checked Espressif's ESP32-S3-DevKitC-1 V1.1 dimension drawing. The published outline is 62.74 × 25.40 mm, with 22 headers at 2.54 mm pitch, rows 22.86 mm apart (derived from 1.27 mm edge offsets), and the last pad 8.00 mm from the USB end. Reworked both modules in landscape orientation with USB projections facing outward; Boat USB is a 17 × 6.2 mm aggregate for two ports and Sonar USB is an 8 × 6.2 mm single-port placeholder.
- Updated and regenerated the model and project records. Geometry checks pass in the 77 × 79 mm envelope: 2.43 mm module-courtyard separation, 1.83 mm Sonar-courtyard-to-AFE gap, and 0.93/8.17 mm USB-to-edge margins. Confirmed 38 Sonar pads. KiCad 10.0.8 DRC reports 0 violations, 0 unconnected pads, and 0 footprint errors. The Boat revision, Sonar 32E/32UE antenna variant, USB shapes and RF keepouts remain unverified.
- No firmware tests/builds or physical checks were run. Next gate: confirm exact purchased board revisions/antenna and import detailed CAD for USB, buttons and RF keepouts.

### Project dashboard and source-audit pass — 2026-12-05

- Added [`docs/PROJECT_DASHBOARD.html`](PROJECT_DASHBOARD.html), a self-contained bilingual project-management dashboard for software, CI evidence, hardware gates, map, sonar, dual-core, PCB and BOM work. It is a local summary/navigation view, not a live GitHub/CI feed or Boat/Remote operator screen.
- Ran the read-only source inventory on the active branch: 334 Boat/Remote/Common firmware source files, 78 compile roots, 301 reachable files, zero milestone-named firmware source files, and three review-only headers. All three are intentionally retained: one example configuration is cited by checks/docs, and two are generated Common mirrors in the Remote build tree. `Common/stage.py --check` passes.
- Corrected the inventory report's misleading `deprecated_lvgl_flag_calls` label: LVGL 9 `lv_obj_add_flag`/`lv_obj_remove_flag` are current API calls; the report now records them neutrally as `lvgl_object_flag_api_calls`.
- Expanded function-level comments in the synthetic sonar transfer contract and the Sonar capture, ADC, temperature, pin-helper, TUSS4470 codec and coprocessor-control code. The complete project-wide function-comment audit and any safe consolidation/removal work remain in progress; no source is deleted solely because a heuristic marks a header unreachable.
- No firmware build, host test, flash or hardware check was run. The dashboard/audit slice was committed as `6690b1346640197c67091c187439dbdf233945db`; `git ls-remote` confirmed that exact SHA on `origin/platformio-unified-r30h20`. The broader source audit remains active.

### Boat dead-code and API-comment pass — 2026-12-05

- Retired `BoatCommandPolicy` (`boat_command_policy.h/.cpp`) and its isolated host test/CI step. Repository reference search found no production callers; the module was exercised only by its own test. Active command handling is implemented through `BoatDualRadioPort` and `BoatApplicationPort` with the mission/safety supervisor. Historical release and R63 records remain as history.
- Added function contracts to the active bounded command queue, sonar UART adapter, and sensor-port APIs. The sonar data boundary continues to reject invalid/stale data, and no unsigned sensor pins or output paths were enabled.
- PowerShell file counts now show 332 Boat/Remote source files and 77 top-level C++/sketch build roots after the two source files were removed. The last Python reachability inventory (301 files) predates this cleanup. The Python launcher cannot start in this sandbox, so the inventory was not rerun here.
- No host tests, firmware builds, flash, or hardware checks were run. Continue the static review on Boat application/radio code and Remote UI/map code; check for further orphaned modules before merging or removing files.
- Boat sonar power commands now require an exact UART frame write before starting the reply timeout. A blocked or short local write is reported as failed immediately; partial frames are never retried.
- Anchored the Boat application timeout to actual sonar-power request admission rather than the command's receive timestamp, preventing a delayed queued command from expiring immediately after it is sent. Radio session rollover now re-offers the latest still-fresh sonar profile so a newly connected Remote is not left waiting for a changed profile ID.
- This Boat audit slice was committed as `2685650600d706e15420f2236b381799fd5c8a28`; `git ls-remote` confirmed that exact SHA on `origin/platformio-unified-r30h20`.

### Remote map-client and sonar-display API audit — 2026-12-05

- Added function-level contracts to the Remote's single-request online tile worker, tile result ownership API, sonar chirp alert, and cached display-preference helpers. These comments document queue/PSRAM ownership, HTTP validation, and that the piezo alert is a synthesized echo-candidate chirp, not a stored audio asset or fish classifier.
- Static review found no additional behavior defect in this slice. No runtime behavior changed; no build, test, flash or hardware check was run. Existing source counts and automated reachability data were not refreshed in this slice.
- The Remote API-comment and checkpoint changes were committed as `5f2ba897621d39ccc68718434390b153bd91e686`; GitHub's `platformio-unified-r30h20` branch head was confirmed at that exact commit. The current map-renderer/documentation edits are a later, uncommitted audit slice.

### Revision authority and Remote map-renderer audit — 2026-12-05

- Added [`docs/PROJECT_AUTHORITY_INDEX.md`](PROJECT_AUTHORITY_INDEX.md) to consolidate current authorities for Boat/Remote firmware, wiring, map, sonar, PCB and release markers. Corrected the checkpoint's present-tense PCB statement: the combined Boat + Sonar and separate Remote boards are design concepts, not fabrication-ready hardware.
- Updated current-facing connection/GPIO/sonar documents to reflect the owner's 38-header-pin, 4 MB classic ESP32 confirmation and the combined Boat + Sonar carrier direction. Exact DevKit revision/antenna variant, footprint, electrical design and commissioning remain unverified. Historical milestone text was left intact.
- Moved nine explicitly superseded or unreferenced revision documents into indexed Boat, Remote and project archive folders after checking repository references. Updated the moved files' current-authority links and marked the still-linked R2 sonar record as historical before archiving it. Existing release and progress evidence remains intact.
- Added function contracts throughout the Remote map renderer API and implementation, covering tile-slot ownership, online/offline/AUTO selection, async network/cache/decode lifecycle, pan/heading projection and overlay updates. This is a comment-only source change.
- No build, test, flash or hardware check was run. Broader revision-file link audit and code review remain in progress.

### Remote map cache and decoder API audit — 2026-12-05

- Added function-level contracts to the Remote's SD-backed online tile cache, PNG decode worker and map-source selection helpers. The comments describe bounded SD transactions, CRC-validated metadata/body ownership, borrowed HTTP/cache buffers, PSRAM result ownership, and the prerequisites for ONLINE availability.
- Static inspection found no new behavior defect in this slice. No runtime logic changed; no build, test, flash or hardware check was run. Current branch remains `platformio-unified-r30h20`; Boat VER014 and Remote VER028 remain frozen.

### Dormant dual-core worker startup gate review — 2026-12-05

- Confirmed that Boat `PhysicalTask` and Remote `RemoteWorkerRuntime` have no production construction/start call sites; the production owner remains the existing synchronous path. The Remote I2C task fence still restricts physical bus calls to its bound application task.
- Fixed a startup ordering gap in the dormant Remote runtime: owner-side PHY service now waits for the pinned worker's first healthy heartbeat. A watchdog `Starting` state no longer permits queued PHY operations to run. The runtime remains compile/bench-only and physically uncommissioned.
- Added function contracts around the worker lifecycle, watchdog, Remote owner fence and Boat physical worker. No builds, tests, flash or hardware checks were run.
- Updated the canonical `Common/source/radio_worker.h` and refreshed both local endpoint mirrors; SHA-256 hashes match across Common, Boat and Remote. `py -3 Common/stage.py --check` could not start because Windows denied launching the `py.exe` app stub, so the script itself was not rerun.

### Boat radio-priority helper documentation — 2026-12-05

- Added function contracts throughout the dormant Boat shared-radio priority, handshake-lane, worker PHY service and lifecycle policy header. The comments explain STOP-first arbitration, per-PHY ownership, stale-ticket retirement, and the difference between local admission and peer/application confirmation.
- No runtime logic changed. No build, host test, flash or hardware check was run. Further source-comment/dead-code audit remains active.

### Boat dual-radio transport API audit — 2026-12-05

- Reviewed `Boat/source/boat_dual_radio_port.cpp` across legacy and dormant async paths, including session reset, prioritized TX admission, captured RX validation, command queue/ACK routing, sonar profile transfer, mission/failsafe handling, and driver accessors.
- Added function-level contracts only. Static review found no additional behavior defect in this slice; comments do not change production worker gates or enable physical worker ownership.
- `git diff --check` passes. No build, test, flash, or hardware check was run. Continue the active-source function-comment and dead-code audit with Remote controls/application paths and refresh the source inventory only when the local Python launcher is usable.

### Boat application and mission supervisor API audit — 2026-12-05

- Reviewed `Boat/source/boat_application_port.cpp`, `mission_controller.h`, and `mission_execution.h`. Added missing function contracts for driver attachment, sonar-power request admission, mission state transitions, and execution outcomes; no executable logic changed.
- Static document-name reference scan found no revision-style Markdown files with zero references in repository Markdown/HTML/YAML/JSON. This does not prove every reference is current; the nine confirmed superseded documents remain in indexed archives, and the authority index is the current entry point.
- `git diff --check` passes. No firmware build, host test, flash, or hardware check was run. Continue the function-comment audit on active Remote UI/application and review the remaining revision/checkpoint files for contradictory present-tense status.

### Remote command API and checkpoint consistency — 2026-12-05

- Added function contracts in `Remote/source/boat_commands.cpp` for transport binding, command stamping, STOP/clear, manual/Home transitions, sonar power, independent release requests and gated Lights. No executable statements changed; static review found no new defect in this slice.
- Corrected the checkpoint's current standing-decision summary: Sonar selection is no longer marked pending, the owner-confirmed 4 MB / 38-header-pin classic ESP32 and combined Boat + Sonar carrier concept are represented, and exact board/electrical acceptance remains open. Historical statements elsewhere in this chronological file were left intact.
- Reconciled the Boat master file's top-level current status: removed the stale ADS1115/R30H-10 “latest” wording from present-tense banners and added the current INA231, owner-confirmed Sonar board, combined-carrier concept, locked worker gates and physical-acceptance limits. Dated R30H-10/R79 text remains as clearly labeled history.
- No build, test, flash or hardware check was run. Continue looking for present-tense contradictions in active authority documents and audit Remote input/UI code.

### Remote Boat UI function-comment pass — 2026-12-05

- Scanned `Remote/source/boat_ui.cpp` for implementation functions without an immediately preceding contract and documented the missing map, sonar, menu navigation, startup status, release-status, physical-action and light-control callbacks.
- Corrected the startup-screen comment to reflect actual behavior: readiness rows update, then the main UI opens after a minimum display interval even if optional sensors are unavailable. This is comment-only; no UI behavior changed.
- `git -c core.whitespace=cr-at-eol diff --check` passes. No build, test, flash or hardware check was run. Continue with Remote radio input/application paths and remaining source/comment coverage.

### Remote radio/application API contract pass — 2026-12-05

- Added function-level contracts across `Remote/source/boat_radio.cpp`: session and worker lifecycle, command admission, mission upload/control, inbound authentication and sequence validation, bounded legacy RX/TX, status accessors, UTC reporting and STOP trace hooks.
- A signature scan found no undocumented function implementations remaining in this file; its remaining matches are static object constructors and forward declarations. Comment-only; no runtime behavior changed and no new behavior defect was concluded from this documentation pass.
- `git -c core.whitespace=cr-at-eol diff --check` passes. No build, host test, flash or hardware check was run. The project-wide function-comment and outdated-code review remains open.

### Remote joystick, button and ordinary-intent API comments — 2026-12-05

- Documented calibration/NVS validity, center and endpoint capture, normalized stick reads, neutral/menu handback, and rate-limited control behavior in `Remote/source/joystick.cpp`.
- Documented expander I2C ownership, boot-held-button fault handling, debounce and release-key interlocks in `physical_button_scanner.cpp`; documented staged command identity, age checks and transport-revocation semantics in `remote_ordinary_intent.h`.
- The targeted implementation-signature scan found no undocumented functions in these files. Comment-only; CRLF-aware `git diff --check` passes. No build, test, flash or hardware check was run.

### Remote radio compatibility-hook cleanup — 2026-12-05

- Removed the unused `boatRadio_setTransport`, `boatRadio_setReady`, `boatRadio_reportValidPacket`, and `boatRadio_reportFailure` declarations/definitions after repository-wide search found no callers. The first and third were no-ops; the remaining two were unused outside the adapter. `RadioSendFn` remains because `DualRadioManager` still uses it internally.
- Updated the source consistency audit so its old F-10 note no longer presents those hooks as outstanding. This removes API surface, not a source file. No build or test was run.

### Remote disabled combined-release API cleanup — 2026-12-05

- Removed the unused `boatCommands_releaseBait()` and `boatCommands_releaseHook()` no-op wrappers after full repository search found no callers. The Remote exposes the four independently named, safety-gated hopper/hook functions; legacy wire enum values remain for decoder rejection/compatibility.
- Updated the source consistency audit note. No source file or wire value was removed. No build/test/hardware validation was run.

### Common radio-frame and mission codec contracts — 2026-12-05

- Added function comments to `Common/source/radio_protocol.cpp` for CRC, HMAC tag handling, frame initialization/seal/verify and wrap-safe tick freshness.
- Documented `Common/source/mission_protocol.cpp` field serialization, coordinate/plan validation, canonical digest, mission message encoding, assembler timeout/duplicate/cancellation rules and prepared-plan retrieval.
- Comment-only; CRLF-aware whitespace validation passes. No build or test was run. Continue with Common inline wire helpers and mirror/staging consistency.

### Common mission wire helper contracts — 2026-12-05

- Documented every helper in the shared mission-control, mission-stick/lease, mission-preparation ACK and experimental neutral-receipt headers. Comments clarify reserved-byte validation, transaction correlation, primary-authenticated stick leasing and that preparation ACK is not execution evidence.
- `git -c core.whitespace=cr-at-eol diff --check` passes. These headers are consumed from canonical `Common/source`; no endpoint mirror was changed. No build/test was run.

### Common sonar and UTC codec contracts — 2026-12-05

- Added function contracts to the sonar UART data parser, power/light control parsers and demux, light transaction/sleep policy, measured echo-profile reassembler, profile sender/receipt accessors, and UTC encoder/discipline.
- Comments preserve the distinction between measured profiles and synthetic/demo data, between software request state and physical OFF evidence, and between local UTC age and calibrated transit latency. Comment-only; CRLF-aware whitespace check passes. No build/test/hardware check was run.

### Common radio session and key-store contracts — 2026-12-05

- Documented session secret wiping, canonical key derivation, role proof comparison, monotonic sequence allocation, nonce serialization, handshake phase/window/timeouts, authenticated key access, secure-key-store gating and platform HMAC/nonce helpers.
- The comments retain the existing limits: the V2 handshake is not connected to the production legacy radio owner, and hardware entropy/secure provisioning remain unverified. Comment-only; whitespace check passes; no build/test/hardware check was run.

### Canonical Common mirror synchronization — 2026-12-05

- `py -3 Common/stage.py --check` initially caught stale Boat/Remote generated mirrors for the recently updated sonar profile sender header. Ran the canonical staging script, which synchronized only those two generated copies; the follow-up check passes for all 46 Common canonical files across both endpoints.
- The mirror diff contains comments only. No firmware build or tests were run.

### Bounded dual-core radio service contract review — 2026-12-05

- Added function-level contracts to the dormant bounded RX and TX service ticks. They describe the RX two-frame bound and queue-failure behavior, and TX priority, retryable busy work, stale/inhibited retirement and completion reporting.
- Refreshed/check-verified the generated Common source staging: `py -3 Common/stage.py --check` passes for all 46 canonical files across Boat and Remote. No generated mirror changes were needed for these headers.
- Comment-only; no runtime behavior changed. No build, test, flash or hardware check was run. Experimental worker ownership remains disabled in production; dual-core runtime acceptance remains open.

### Dual-core queue and generation-gate API review — 2026-12-05

- Added function-level contracts to the shared bounded FreeRTOS frame queues, per-PHY handoff helpers, and TX generation/STOP gate. The comments record nonblocking queue behavior, sticky overflow, queue-owner lifecycle, completion routing, strictly increasing generations, STOP retry semantics and the non-revocable nature of an already admitted hardware TX.
- Comment-only; production worker ownership and radio path are unchanged. No build, test, flash or hardware check was run. Dual-core runtime acceptance remains open.

### Dual-PHY worker lifecycle contract review — 2026-12-05

- Documented `DualPhyWorker` lifecycle, health supervision, bounded callback/join requirements, the dual-link polling snapshot semantics, and the isolated core-affinity diagnostic entry points.
- Static inspection confirms the worker callback must return before its 1 ms yield and owner-side `stop()` is a blocking join; no software STOP path should depend on that join for immediate physical shutdown. The worker remains dormant in production and no logic changed.
- No build, test, flash or hardware check was run. Dual-core runtime acceptance remains open.

### Static source inventory mirror-candidate correction — 2026-12-05

- Corrected `Boat/tools/audit_source_inventory_r30h10.py` so endpoint copies of canonical Common headers are not reported as unused when one endpoint does not include them directly. The sonar data and power protocol copies in Remote are required generated mirrors.
- Re-ran the read-only inventory into a temporary report: 332 endpoint sources, 46 canonical Common sources, 77 compile roots, 21 test-only headers, zero milestone-named active sources, and one retained review candidate (`Boat/source/tracker_sensor_profile.example.h`). The candidate is an intentionally disabled example, not safe to activate without a hardware decision.
- The audit and Common staging checks pass. No firmware build, host test, flash or hardware check was run; this is static source reachability evidence only.

### Boat diagnostic-target audit correction — 2026-12-05

- Corrected stale F-07 wording in `docs/SOURCE_CONSISTENCY_AUDIT_R1.md`: the current Boat sketch constructs and ticks `BoatDualRadioPort`/`BoatApplicationPort`, starts the guarded radio adapter, and can run sensor diagnostics under a private profile. It is still not operational because no commissioned independent physical STOP/current-zero reader or actuator driver is attached, actuator GPIO is locked, and authentication/physical radio acceptance remain open.
- The TODO/FIXME/stub scan found only intentional safe-placeholder UI/diagnostic wording and no actionable TODO/FIXME marker. No code behavior changed; no build, test, flash or hardware check was run.

### Remote settings and map-document consistency pass — 2026-12-05

- Corrected a stale `settings_ui.cpp` comment that still described ONLINE maps as reserved; the current selector is the implemented OSM ONLINE/AUTO/OFFLINE path. Clarified that the System page shows software/resource, SD, radio, key and STOP status without claiming physical acceptance.
- Marked the original Google Maps policy and the 2026-11-16 Remote code review as historical baselines. Their old “implementation pending/placeholders” statements now point readers to the current Remote master status and map checkpoint.
- Comment/documentation only; no runtime behavior changed. No build, test, flash or hardware check was run.

### Remote historical-plan status sweep — 2026-12-05

- Marked the 2026-11-29 map implementation paragraph as historical, and added current-status links to the older GPS/map plan, R2 firmware integration review, and R3 telemetry/command contract. Updated the radio design status to distinguish implemented source adapters from unverified physical pinout, key provisioning and RF acceptance.
- These are status-label corrections; retained the dated technical history. No firmware behavior changed and no build, test, flash or hardware check was run.

### Remote settings function-contract pass — 2026-12-05

- Added missing function-level comments across `Remote/source/settings_ui.cpp` for keyboard/layout events, sonar preference widgets, asynchronous Wi-Fi callbacks, display/control/map builders and category actions. Corrected the misplaced keyboard comment and described what the diagnostics page actually reports.
- A signature scan found no remaining uncommented function definitions in this file. Comment-only; no runtime behavior changed. No build, test, flash or hardware check was run.

### Remote sonar and radio-payload function contracts — 2026-12-05

- Added direct function contracts to Remote's piezo alert, display-preference cache and eight-byte radio payload encoder/decoder helpers. Comments capture local-only alert behavior, preference bounds, little-endian fields, reserved-byte validation and per-subtype telemetry checks.
- Targeted signature scan found no uncommented definitions in these files. Comment-only; no runtime behavior changed. Common staging and whitespace checks pass; no build, test, flash or hardware check was run.

### Remote map policy/projection function contracts — 2026-12-05

- Added direct API contracts to map source persistence/availability, Web-Mercator projection/pan helpers, and the asynchronous Internet reachability probe. The contracts state map bounds, persistence fallback, reachability gates and that the probe task performs blocking network work away from LVGL/control callbacks.
- Targeted signature scan found no undocumented definitions in the three modules; CRLF-aware whitespace validation passes. No runtime logic, build, test, flash or hardware check changed.

### Remote safety, telemetry and storage function contracts — 2026-12-05

- Added direct contracts to the Remote two-key release guard, telemetry freshness/projection path, SD mission-record CRC/backup routines and bounded map-pack copy lifecycle. The release guard comments preserve the key/OK hold and live safety gates; telemetry comments separate display-only diagnostics/simulation from actuator authority.
- Targeted signature scan found no uncommented definitions in these modules. `git diff --check` passes. Comment/documentation only; no build, test, flash or hardware check was run.

### Remote mission UI function contracts — 2026-12-05

- Documented the Mission UI storage fallback, GPS freshness and persistence guards, waypoint editing, explicit release-channel planning, mission-state display, STOP handling, timer refresh and exported waypoint/home APIs.
- Targeted signature scan found no uncommented definitions in `Remote/source/mission_ui.cpp`; `git diff --check` passes. Comment-only; no build, test, flash or hardware check was run.

### Remote lake storage/UI function contracts — 2026-12-05

- Documented profile selection and recovery, map-slot promotion and backup, lake-name and zoom record validation, and the Lake UI's editing, keyboard and activation callbacks.
- Targeted signature scan found no uncommented definitions in `Remote/source/lake_storage.cpp` or `lake_ui.cpp`; `git diff --check` passes. Comment-only; no build, test, flash or hardware check was run.

### Remote joystick ADC function contracts — 2026-12-05

- Documented the ADS1115 register transactions and I2C-owner gate, per-axis conversion timeout/range handling, all-or-nothing four-axis frame publication, initialization validation and public API behavior.
- Targeted signature scan and `git diff --check` pass. Hardware address/strap remains a physical confirmation item; no code behavior changed and no build, test or hardware check was run.

### Remote map manager function contracts — 2026-12-05

- Documented map estimate refresh, center and zoom controls, bounded staged copy setup, manifest validation/import start, close/root APIs and incremental verified map-pack activation.
- Targeted signature scan found no uncommented definitions in `Remote/source/map_manager_ui.cpp`; `git diff --check` passes. Comment-only; no build, test, flash or hardware check was run.

### Remote mission, manifest and expander contracts — 2026-12-05

- Documented manifest parsing bounds/schema, authenticated mission-phase transitions and timeout-to-STOP behavior, MCP23017 CE safe-low/readback checks, and owner-gated I2C register access.
- Targeted signature scan found no uncommented definitions in the four corresponding implementation files; `git diff --check` passes. Comment-only; no build, test, flash or physical acceptance was run.

### Remote offline-map coverage contracts — 2026-12-05

- Added direct implementation and public API contracts for sorted coverage-index loading, safe XYZ lookup, summary counts, Web-Mercator tile conversion and bounded square-coverage estimation.
- Targeted signature scan and `git diff --check` pass. Comment-only; no map pack was generated/imported and no build, test or hardware check was run.

### Remote dual-radio and ACK tracker contracts — 2026-12-05

- Documented link freshness/authentication windows, failover and primary recovery gates, backup command allowlist, ACK session/command/deadline validation, slot recycling and timeout reporting in implementation and API headers.
- Targeted signature scan and `git diff --check` pass. Comment-only; no build, test, radio throughput run or physical acceptance was performed.

### Remote offline-map runtime contracts — 2026-12-05

- Documented coverage stats, tile read/cancel/start/step ownership, staged-pack validation and active style queries in implementation and API headers. Added an explicit standard string header for the implementation's `memcpy`/`strncpy` calls.
- Targeted signature scan and `git diff --check` pass. This was an include hygiene fix plus documentation; no build, map import, test or hardware check was run.

### Remote online-tile cache contracts — 2026-12-06

- Added direct function contracts for cache CRC/sidecar validation, path and storage gates, bounded read/write ownership, HTTP 304 revalidation, and cache transaction state/release APIs.
- Targeted signature scan and `git diff --check` pass. The source file uses CRLF in the repository; the editor emitted a line-ending warning during the check. No build, test, network fetch or hardware check was run.

### Remote online-tile client and decoder contracts — 2026-12-06

- Added direct implementation contracts for bounded HTTP header handling, request-worker scheduling, result-buffer ownership, asynchronous PNG decode, and renderer handoff/release.
- Targeted signature scan and `git diff --check` pass. Git reported its CRLF normalization warning for the edited client source; no build, HTTPS request, decode test or hardware check was run.

### Remote SC18IS606 bridge and NRF link contracts — 2026-12-06

- Documented bounded bridge command/read retries, CE control, nRF register and pipe setup, TX/RX FIFO service, frame validation, queue ownership and transport readiness/diagnostic accessors.
- Targeted signature scan and `git diff --check` pass. No firmware build, radio test or physical acceptance was run; RF remains gated by the existing signoff policy.

### Remote SC16IS750 bridge contracts and usage audit — 2026-12-06

- Added direct contracts for bridge register/FIFO operations, Stream behavior, E22 mode/reset/AUX, guarded commissioning/recovery and bounded read/write verification. Added the missing calibration-screen active-state accessor contract.
- Usage search confirms SC16IS750 is live Boat radio code (`boat_radio.cpp`) and is exercised by radio preflight/hardware-bench sources, so it is retained rather than archived as dead code. Targeted function scan and `git diff --check` pass; no build or hardware test was run.

### Remote host-bench adapter contracts — 2026-12-06

- Documented the mock primary/backup transport methods, mock authenticated-session initialization/retirement, synthetic frame submission and result/latency bench loops in the two tracked Remote host bench sources.
- Targeted signature scan and `git diff --check` pass. The local `Remote/source/dual_core_bench.cpp` is explicitly ignored/untracked by `.gitignore`; its temporary comment edit was reverted to keep the workspace consistent with repository policy. No tests or bench firmware were run.

### Boat radio safety and sonar UART contracts — 2026-12-06

- Added direct contracts for command deduplication, cross-radio command classification, link-loss STOP policy, sonar UART startup gates, wake pulse sequencing, power/light request correlation and bounded mixed binary/DBT parsing.
- Targeted signature scan and `git diff --check` pass. No firmware build, sonar bench, radio test or physical acceptance was run.

### Boat tracker sensor acquisition contracts — 2026-12-06

- Added direct contracts for pin/profile validation, endian decoding, IMU/ADC/BMP280/M100 initialization and polling, freshness-gated Boat snapshot copy, sonar summary/profile publication, DBT parsing and water-temperature input validation.
- Targeted signature scan and `git diff --check` pass. The functions still depend on the exact commissioned sensor wiring/interface; no build or hardware validation was performed.

### Boat radio payload codec contracts — 2026-12-06

- Added direct contracts for little-endian wire helpers, heartbeat/ACK/telemetry subtype decoding, field range and reserved-byte checks, and status/battery/GNSS/navigation/sonar payload encoders.
- Targeted signature scan and `git diff --check` pass. This was documentation-only; no build, test or radio interoperability check was run.

### Boat motor-stage and NRF24 API contracts — 2026-12-06

- Documented the MDD20A stage's output-off/disable/validated-write lifecycle and NRF24 profile setup, asynchronous TX completion, bounded RX queue, local readiness/results and shutdown behavior.
- Targeted signature scan and `git diff --check` pass. Motor stage remains unattached pending independent STOP/rail/watchdog/gate and feedback acceptance; no build or radio/hardware test was run.

### Sonar acquisition and transport function contracts — 2026-12-06

- Added direct contracts for ADC DMA setup/poll/failure cleanup, TUSS4470 SPI gating/register/parity handling, calibrated analog temperature sampling, and sonar UART DBT/profile/temperature transmission.
- Targeted signature scan and `git diff --check` pass. Candidate hardware paths remain commissioning-gated; no firmware build, sonar acquisition run or physical test was performed.

### Revision-note consolidation — 2026-12-06

- Archived the superseded 2026-11-28 R30A checkpoint under `docs/archive/revisions/`; the active project handoff remains this continuation checkpoint. Archived the old ver029 map UI milestone under `Remote/docs/archive/revisions/` because its Google-only “not implemented” status is stale against the current OSM code.
- Updated both archive indexes and the Remote changelog pointer. Original records remain intact for history; no firmware behavior changed.

### Remote map and mission revision consolidation — 2026-12-06

- Archived the Google-only map design/contract and ver028 offline renderer snapshot because their implementation status predates current OSM integration. Archived mission NVS test plans ver026/027; the SD-backed ver028 checklist remains current.
- Updated Remote master status, changelog, archived historical links and this checkpoint to point to current documents. Source behavior is unchanged; no build, test or hardware check was run.

### README milestone cleanup — 2026-12-06

- Removed the dated sonar update and explicit firmware release markers from the root README; retained a concise current sonar concept and its unverified hardware limits. Revision details remain in the project revision log.
- README scan confirms no dated milestone/update paragraph or firmware package-marker list remains. No source behavior changed.

### Source usage audit — 2026-12-06

- Confirmed the Remote SC18IS606 bridge is live firmware code: Remote/source/boat_radio.cpp constructs Sc18is606WireIo and Sc18is606NrfLink; the worker compile target and SC18IS606 host tests also consume the implementation. Retain the bridge files.
- Confirmed the Sonar ESP32 ADC DMA capture, TUSS4470 SPI transport, UART transmitter, and ADC temperature reader are intentionally compile-only commissioning adapters. The standalone Sonar target includes src/*.cpp and has dedicated ADC/SPI/UART/temperature API compile profiles; src/main.cpp does not instantiate the sensor path and hardware enable remains compile-locked off. Their missing production caller is an explicit integration gap, not evidence that these adapters are obsolete.
- No source files were removed or merged from this usage audit. Removing the isolated adapters would erase reviewed integration work without reducing the active firmware's runtime footprint.
- The local branch was fetched from origin/platformio-unified-r30h20; no upstream commits were ahead and the working tree was clean at cd76c3c5 before this documentation update. No build, test, or hardware run was performed.

### Remote firmware source-filter cleanup — 2026-12-06

- Excluded Remote/source/mission_lifecycle.cpp from the normal PlatformIO firmware source filter. Repository usage scan found no firmware caller; its only consumer is the portable mission protocol regression test. The pure feedback state machine remains available to that test, so this trims compile scope without deleting coverage.
- Static caller/source-filter inspection and git diff --check pass. Firmware build and host tests were not run.

### Boat hardware revision archive — 2026-12-06

- Moved the explicitly superseded R19 hardware-selection snapshot to Boat/docs/archive/revisions/. Updated its R20 link, the Boat master-status and progress-review historical links, and the archive index. The active authority remains R20 with the R27 INA231 override; no BOM selection changed.
- git diff --check passes. No build, test, or hardware check was run.

### Boat R4 integration archive — 2026-12-06

- Archived the explicitly superseded, unverified R4 board-integration proposal and its GPIO candidate CSV. Repaired historical status links and the R5 cross-reference; active Boat hardware and pin authorities are unchanged.
- git diff --check passes. No firmware or hardware checks were run.

### Boat electrical draft archive — 2026-12-06

- Archived the Heltec-era R1/R2 electrical drafts and R2 capture sheets after the master pages were found pointing to them as current. Master pages now direct readers to the effective R30A assembly netlist and combined-carrier concept, and state that a fabrication-ready electrical schematic is not available.
- `git diff --check` passes. No build, test, or physical validation was performed.
### Boat R5 candidate archive — 2026-12-06

- Archived the explicitly superseded Heltec-era R5 integration, BOM, and GPIO schedule. Historical R5 banners now point to the active R20/R27 selection; current engineering netlists are unchanged.
- `git diff --check` passes. No build, test, or hardware check was run.
### Boat R8 Heltec/SX1262 archive — 2026-12-06

- Archived the obsolete R8 BOM, pin schedule, and integrated-SX1262 checkpoint. Updated historical references and marked the snapshots superseded by the R20/R27 Boat selection; retained differential steering and the MDD20A crossover records because their functional content remains applicable.
- `git diff --check` passes. No build, test, or physical validation was performed.
### Priced BOM VER001 archive — 2026-12-06

- Archived the superseded VER001 summary and 2026-11-23 register. Updated six live document banners to VER002 while labeling its €736.18 base as un-requoted historical planning, and repaired the VER002/VER001 links. The owner safety-scope decision remains in the current Remote status and VER002.
- `git diff --check` passes. No web price refresh, builds, tests, or hardware checks were performed.
### MDD20A adapter scope review — 2026-12-06

- Static review found `Mdd20aArduinoStage` has no runtime caller, leaves permit/WDI low and requires fresh local STOP/watchdog/gate feedback. `BoatPhysicalDriverAdapter` likewise requires independent hardware commissioning and current-zero feedback. These APIs do not match the owner’s current exclusion of dedicated hardware-failsafe equipment; they remain unintegrated and must not be treated as operational motor control.
- Updated `Boat/source/README.md` to state the actual integration boundary and distinguish the unintegrated candidate from the diagnostic firmware. No actuator logic or gates were changed; no build, test, or hardware run was performed.

### Serial diagnostic newline correction — 2026-12-06

- Corrected doubled backslash-n sequences in Boat, Remote, core-probe and Remote I²C bench `Serial.printf` strings. They were emitting literal `\n` text instead of line breaks. No protocol or runtime-control logic changed.
- Static source scan and `git diff --check` pass. Firmware builds and tests were not run.
### Boat diagnostic Serial initialization order — 2026-12-06

- Moved `Serial.begin(115200)` to the start of Boat `setup()` so the core/CPU diagnostic and optional core-probe startup message are emitted after serial initialization. The probe remains opt-in; no actuator or transport behavior changed.
- Static source inspection and `git diff --check` pass. No builds/tests were run.

### Remote duplicate Serial initialization cleanup — 2026-12-06

- Removed the second `Serial.begin(115200)` from Remote setup; the first call already initializes the diagnostic port before use. `git diff --check` passes. No build/test was run.

### Source inventory and active README refresh — 2026-12-06

- Replaced stale milestone banners in Boat/Remote source READMEs with current integration limits, links to the authority index/checkpoint, and an inventory of Boat 151, Remote 181, Sonar 18, and Common 46 source files. Relabeled the Nov 23 R30H-13 banner in Boat master status as historical; corrected its follow-up inventory to 332 Boat/Remote endpoint files (151 + 181).
- Clarified that `tracker_sensor_profile.example.h` is excluded from active firmware, and its 0x48 ADS1115 address is a retired diagnostic candidate, not the selected INA231 path. All approval flags and runtime code remain unchanged.
- SHA-256 scan found exactly 46 duplicate source groups, each a canonical Common source and its Boat/Remote staged mirrors; no other identical active source groups were found. Do not remove these generated mirrors.
- Confirmed active Boat pin assignments and the UART adapter use current TUSS4470/sonar naming; no `OPEN_ECHO_*` pin constants or `boat_open_echo_uart_port` remain. Remaining Open Echo names identify the compatible NMEA DBT parser/formatter and reference tests/docs, not use of the superseded shield.
- Changes pushed on `platformio-unified-r30h20`: `769ced6f` (README/inventory refresh) and `c587a2b3` (example-profile clarification). `git diff --check` passes; local branch is synchronized with origin. No builds, tests, or hardware checks were run.

### Sonar deep-sleep entry error guards — 2026-12-06

- `Sonar/src/main.cpp` now checks the AFE GPIO direction and off-level return codes before sleeping, and checks RTC wake-pin setup and EXT0 configuration. Any reported setup failure aborts deep-sleep entry; the GPIO off command is still attempted even if direction setup fails.
- Compile-time and runtime sonar activation gates remain disabled. This is static software hardening only; no build, test, or hardware sleep/wake verification was run. `git diff --check` passes.

### Sonar profile freshness metadata — 2026-12-06

- `TrackerSensorPort::copySensors()` now returns profile ID zero when the profile-valid flag has expired, instead of exposing an old nonzero ID beside an invalid profile snapshot. Profile bins and telemetry behavior remain validity-gated.
- Static inspection and `git diff --check` pass. No build, test, or sonar acquisition run was performed.

### Sonar ADC idle-poll diagnostic — 2026-12-06

- `Esp32AdcContinuousCapture::poll()` now clears `lastError()` to `ESP_OK` when the nonblocking ADC read reports the expected empty-pool timeout, while still returning `PollResult::NO_DATA`.
- `git diff --check` passes. No firmware build, host test, or hardware acquisition was run.

### Sonar calibration and echo math audit — 2026-12-06

- Reviewed the temperature calibration validator/interpolator, fixed capture buffer, envelope reducer, and echo threshold/depth conversion, including call sites and existing regression assertions. Point ordering/ranges, ADC bounds, capture completeness, output saturation, and intermediate arithmetic are bounded; no correctness defect was identified in this pass.
- Temperature conversion rejects uncalibrated/out-of-range ADC values and has no default calibration. Echo depth remains a software estimate requiring measured sample timing, sound speed, transmit origin, and threshold; this review does not enable sonar acquisition or validate hardware calibration.
- No code changes, builds, or tests were made. Static call-site/test-source inspection only.

### Disarmed STOP and queued-motion review — 2026-12-06

- Reviewed the Boat command queue, authenticated STOP receive path, asynchronous radio transport, worker admission policy, and existing host regression source. The legacy STOP receive path clears queued commands before enqueuing the STOP; the disarmed worker transport invalidates the previous generation, retains STOP priority, and rejects stale ordinary tickets at worker admission.
- Existing regression source covers queued ordinary work invalidated by a newer generation, STOP admission ahead of lower-priority work, and stale priority snapshots. Production worker ownership remains disabled; no runtime or RF behavior was enabled or claimed.
- No code change was indicated. This was static source/test review only; builds and tests were not run.

### Sensor telemetry freshness and simulation isolation review — 2026-12-06

- Reviewed Boat sensor snapshot freshness gates and Remote telemetry projection for depth, water temperature, completed echo profiles, and synthetic sonar preview profiles. Expired measurements are validity-gated; synthetic profiles use a separate payload/cache/state path and cannot set live sonar validity, alarms, or actuator-safety fields.
- No telemetry-source mixing or stale-value display defect was identified in the reviewed paths. No code change was indicated; builds and tests were not run.

### Sonar power duplicate-ACK handling — 2026-12-06

- The Remote ACK tracker classifies `DUPLICATE` as terminal, but the Sonar power-button handler previously handled only EXECUTED, REJECTED, and TIMEOUT. A duplicate terminal ACK could leave the button disabled indefinitely.
- The handler now clears its pending state and re-enables the button for a duplicate ACK while preserving the prior assumed standby state and showing an unconfirmed-status message. This does not treat deduplication as proof of the coprocessor's current power state.
- Static call-site review and line-ending-aware `git diff --check` pass. No build or test was run; sonar and UART activation gates remain disabled.

### Sonar power state after Remote restart — 2026-12-06

- The Remote previously initialized Sonar standby as false, implicitly assuming the coprocessor was awake after every Remote restart. If Sonar had remained in deep sleep, the initial Sonar Off command was sent without the wake pulse and could only time out; the UI then kept offering the same ineffective action.
- Startup now marks the power state unknown, offers Sonar On to wake/establish state, and records the local state only after the correlated EXECUTED response. Until then, the status explicitly remains unknown; this does not assert AFE enable or sensor acquisition.
- Static source-path review and line-ending-aware `git diff --check` pass. No build/test or hardware check was performed; power and acquisition gates remain disabled.

### Sonar power confirmation loss recovery — 2026-12-06

- A rejected, duplicate, or timed-out Sonar power command does not prove that the previous coprocessor state is unchanged: UART delivery, sleep entry, or a radio ACK may have been lost. The Remote now discards its remembered power state on these terminal outcomes, displays an unconfirmed state, and offers the wake/On reconciliation action again.
- Successful EXECUTED ACK remains the only event that updates the remembered standby state. The behavior remains software intent/ACK handling, not physical AFE or sleep-current confirmation.
- Static review and line-ending-aware `git diff --check` pass. No builds/tests or hardware checks were run.

### Sonar power UI verification and deterministic demo transport — 2026-12-06

- Built Remote `remote_waveshare_43_diagnostic` successfully after the Sonar power startup/recovery changes (no upload). Built Boat `boat_n32r16v_diagnostic` and the explicit `boat_sonar_simulation_compile` target successfully. The latter confirms the opt-in demo sender compiles; the default production macro remains 0.
- Added a diagnostic-only Boat path that offers one deterministic simulation profile when no measured sonar profile is available and the authenticated primary link is fresh. It uses the bounded sonar fragment scheduler and simulation-specific wire subtype; Remote retains it in a separate cache and labels it `SIMULATION: NOT A LIVE READING`.
- GitHub CI for commit `bb8b07d70b5744a05a7f5625ef79c5f983539937` passed Boat host tests, Remote host tests (including the end-to-end synthetic payload/reassembly/display test), sonar host/target tests, R30H-118 mock target, and the Boat + Remote no-flash PlatformIO compile. No hardware was flashed or physically tested.
- Production dual-core ownership remains disabled by `BOAT_R30H121_PHYSICAL_OWNER=0` and its compile-time assertion. Local branch and origin were synchronized at `bb8b07d7` before this checkpoint update.

### Slow/Fast safety-gate regression and Lights path review — 2026-12-06

- Extracted the Remote manual speed-toggle predicate into the existing `manual_speed_profile.h` policy. A toggle now has an individually tested requirement for neutral input, connected primary radio, active primary link, confirmed manual mode, inactive reported motors, and no temporary mission override. A denied press remains consumed; the accepted toggle still forces a fresh neutral arm sample before motion.
- GitHub CI for `381d231b54f8ad5cc0b965f3bfb2c37197e00ea0` passed Remote host tests, Boat host tests, source inventory, ZIP packaging, and the Boat + Remote no-flash PlatformIO compile. No firmware upload or physical speed test was run; the 50% Slow profile remains a command limit, not a measured motor speed.
- Reviewed the disabled Lights flow against `MASTER_PROJECT_SPECIFICATION.md`: Remote admission requires primary/manual/safety evidence, LoRa explicitly rejects the command, Boat checks manual/fresh-primary/no-fault conditions and cancels pending confirmation on safety/session/timeout changes, and UART rejects use while its light gate is zero. Existing host integration coverage uses a synthetic adapter for correlation, backup denial, timeout and session rollover. `REMOTE_LIGHT_COMMAND_ENABLED` and `BOAT_SONAR_LIGHT_UART_ENABLED` remain disabled, so no production light actuation is available; physical lamp/driver review remains open.

### Manual speed and auxiliary light safety follow-up — 2026-12-06

- The first new Boat light-cancellation regression correctly exposed that a simulated session rollover leaves the application STOP-latched. The fixture now performs a fresh CLEAR_STOP before starting the subsequent mission-transition case; no production logic change was needed for that correction.
- Final Boat host run [47630790949](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47630790949) passed, including Boat application integration with synthetic light cancellation on mission transition and emergency STOP. ZIP packaging [47630790940](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47630790940) passed. Full Boat + Remote no-flash PlatformIO run [47630791016](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47630791016) passed.
- Remote Slow/Fast gate policy changes at `381d231b54f8ad5cc0b965f3bfb2c37197e00ea0` passed Remote host [47630097589](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47630097589) and full no-flash PlatformIO [47630097692](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47630097692). Its explicit host matrix tests each required safety predicate separately.
- All evidence above is software/build only. The 50% profile does not establish actual speed; Lights remain disabled; production dual-core ownership remains disabled; no firmware was flashed and no hardware was operated.

### OSM tile cache policy review — 2026-12-06

- Rechecked the current [OSM Tile Usage Policy](https://operations.osmfoundation.org/policies/tiles/): it explicitly permits re-visits served from local cache when server caching headers are honored, while prohibiting prefetch and offline-map packaging.
- Corrected the over-restrictive behavior from `c02ada9378342fe4679d83828512c6698e5e85cc`. Explicit ONLINE may display a fresh cached tile for a previously requested viewport while connectivity is down; stale entries still require conditional revalidation. AUTO switches to the licensed/imported pack when the online path is unavailable; OFFLINE uses only that pack.
- Code correction `2d525252ae28474ed658f3f7ad4f0d387a491722` passed Remote host tests [47632890021](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47632890021), source inventory [47632889991](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47632889991), ZIP packaging [47632890005](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47632890005), and Boat + Remote no-flash PlatformIO builds [47632890019](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47632890019). Hardware hotspot, TLS, SD, PSRAM and display acceptance remain open.

### Remote startup control-readiness gate — 2026-12-06

- The startup status screen no longer leaves automatically after 2.6 seconds regardless of readiness. It auto-opens the main screen only after Remote ADC/buttons, authenticated primary link, confirmed manual mode, released STOP, Boat actuator interlocks, and no failsafe remain ready for 1 second after the minimum 2.6-second display interval.
- The touch button or physical OK opens controls at any time for setup and diagnosis; this does not change command interlocks. While startup is visible, the joystick path sends neutral mission-stick evidence and does not issue propulsion input; leaving the screen requires the existing neutral-stick handback before control can arm. GPS, sonar, temperature and SD/map status remain visible but optional.
- Removed the unreachable private release-status overlay identified by the target compiler's unused-function warning; its close path had no caller that could open the screen. Existing release guards and safety UI remain.
- Local Remote `remote_waveshare_43_diagnostic` PlatformIO build passed (RAM 68.6%, flash 53.3%; no upload). Exact commit `dfafa0e4e9c32d6433cfe4924a09388146c8ba59` passed Remote host [47638001443](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47638001443), source inventory [47638001390](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47638001390), ZIP packaging [47638001512](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47638001512), Boat + Remote no-flash PlatformIO [47638001574](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47638001574), and Sonar host/target [47638001649](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47638001649). No hardware was flashed or physically tested.
- Progress save: startup UI/source changes and this checkpoint are on `platformio-unified-r30h20`; local files are reconciled with `origin`, with no uncommitted or untracked project files. Boat VER014 and Remote VER028 remain unchanged; hardware, sensor, RF and production dual-core acceptance remain open.

### Remote mission UI compiler warning cleanup — 2026-12-06

- Split the storage-load early return and the mission-screen refresh early return from their following statements, removing misleading-indentation warnings without changing either branch's behavior.
- Replaced the mission screen's deprecated LVGL scroll-flag calls with `lv_obj_set_scrollable(..., false)` for the main, preparation, and execution panels.
- Local Remote `remote_waveshare_43_diagnostic` build passed (RAM 68.6%, flash 53.3%; no upload). Exact commit `2fc60cd20cb245bb5a78ea2d9277044870c9244e` passed Remote host [47693461659](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47693461659), source inventory [47693461598](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47693461598), ZIP packaging [47693461653](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47693461653), and Boat + Remote no-flash PlatformIO [47693461654](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47693461654). Physical mission storage, controls, and radio behavior were not exercised.

### Remote LVGL 9 API and warning cleanup — 2026-12-06

- Replaced deprecated `lv_obj_add_flag` / `remove_flag` / `clear_flag` and `lv_obj_has_flag` calls across the Remote boat UI, joystick calibration, lake, settings, and map renderer with LVGL 9 object setters and `lv_obj_is_hidden` checks. A source scan found no remaining deprecated calls under `Remote/source`.
- Clarified `mapRenderer_update` control flow, retained the existing follow-boat center reset, and split map projection declarations to remove misleading-indentation warnings without changing center-selection behavior.
- Local Remote `remote_waveshare_43_diagnostic` PlatformIO build passed (RAM 68.6%, flash 53.3%; no upload). Exact commit `af29f47a822167a9293e886e69fedd84f886a3ef` passed Remote host [47694418951](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47694418951), source inventory [47694418957](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47694418957), ZIP packaging [47694418956](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47694418956), Boat + Remote no-flash PlatformIO [47694418922](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47694418922), and sonar host/target [47694418948](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47694418948).
- Changes and checkpoint are synchronized to `platformio-unified-r30h20`; Boat VER014 and Remote VER028 remain unchanged. No firmware was flashed; physical validation and production dual-core acceptance remain open.

### Remote Settings UI source-audit follow-up — 2026-12-06

- Refreshed the read-only Boat/Remote source inventory on `64df7a7f839a7a1abc5f4fbbc390a26abc3790b8`: 332 endpoint sources, 46 canonical Common sources, 77 build roots, 299 include-reachable files, 21 test-only headers, zero milestone-named active sources, and one review-only header. `Common/stage.py --check` passed. The sole review candidate, `Boat/source/tracker_sensor_profile.example.h`, remains referenced by checks and hardware documentation; it is an unsigned example, not safe to delete. Identical endpoint copies are generated/shared mirrors and were retained.
- Completed another function-comment audit slice in `Remote/source/settings_ui.cpp`: documented the close/reuse lifecycle and category-button callback ownership more precisely. No executable behavior changed.
- Exact source commit `ccf88df237dde6487b1c75eb8cecc99012a1b5d2` is pushed to `platformio-unified-r30h20`; local and upstream HEAD match. `git diff --check` passes. No build, host test, flash or hardware check was run for this comment-only change; production worker ownership remains disabled.

### Remote main screen function-comment audit — 2026-12-06

- Added function-level contracts in `Remote/source/boat_ui.cpp` for the secondary joystick-navigation root, map zoom-in event, one-time main-screen construction, and STOP callback registration. No executable statements changed.
- `git -c core.whitespace=cr-at-eol diff --check` passes. Exact source commit `4b2b68e535cb40fb86a1632adbcb871ca00850ed` is pushed to `platformio-unified-r30h20`; no build, test, flash or hardware check was run for this comment-only change.

### Remote joystick control function-comment audit — 2026-12-06

- Added function-level contracts to `Remote/source/joystick.cpp` for single-axis normalization, control-layout changes, autopilot-override preference, and calibration entry/exit. The comments distinguish local preference/state changes from Boat mode commands and describe the neutral/confirmed-STOP preconditions. No executable statements changed.
- `git -c core.whitespace=cr-at-eol diff --check` passes. Exact source commit `493bb0d129cc8f48defaadacc0391c8ea356bc54` is pushed to `platformio-unified-r30h20`; no build, host test, flash or hardware check was run for this comment-only change.

### Remote joystick calibration persistence feedback correction — 2026-12-06

- Corrected `Remote/source/joystick_calibration_ui.cpp`: successful endpoint capture is now reported as persisted to NVS. The previous text said the values were not saved, although `joystick_endEndpointCapture()` writes the calibration record and only returns success when the NVS transaction succeeds. The failure text now covers either invalid endpoint travel or a persistence error instead of mislabeling both as bad travel.
- Added function-level contracts throughout the calibration screen for widget helpers, button/slider callbacks, axis display refresh, screen lifecycle and the explicit confirmed-STOP gate. No calibration or actuator-gating logic changed.
- Local Remote `remote_waveshare_43_diagnostic` build passed (RAM 68.6%, flash 53.3%; no upload). Exact commit `3ee1fce9c8c68a4160e53e67f3a28ef5c0351591` passed Remote host [47703210625](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47703210625), source inventory [47703210605](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47703210605), ZIP packaging [47703210597](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47703210597), and Boat + Remote no-flash PlatformIO [47703210588](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47703210588).
- Source and checkpoint are synchronized on `platformio-unified-r30h20`; no firmware was flashed and no hardware calibration was performed.

### Remote authority-status reconciliation — 2026-12-06

- Reviewed the Remote lake selector and offline-map manager against their active source paths; no additional safe behavior change was identified. Map import still validates complete packs, bounds the index to 6,000 tiles, copies in bounded chunks, and preserves the active map until staged validation/commit.
- Refreshed the current-facing Remote master-status heading: it now carries the 2026-12-06 verified joystick NVS-persistence correction and exact Remote host, inventory, package and Boat/Remote no-flash CI evidence. The 2026-12-05 feature summary is retained as a dated baseline.
- Documentation-only commit `adc3f3793eeaf780ef884a2d370823b3c23cce12` is pushed to `platformio-unified-r30h20`; `git diff --check` passes. No build, test, flash or hardware check was run for this documentation change.

### Boat authority-status reconciliation — 2026-12-06

- Refreshed the current-facing Boat + Sonar master-status date and linked the latest exact-source Boat + Remote no-flash PlatformIO result for commit `3ee1fce9c8c68a4160e53e67f3a28ef5c0351591` ([CI 47703210588](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47703210588)). The status explicitly limits this evidence to compilation; hardware, actuator, sonar and production dual-core acceptance remain open.
- Documentation-only reconciliation; no code build or tests were run. Boat VER014 and Remote VER028 remain unchanged.

### Production dual-core preflight audit — 2026-12-06

- Confirmed production radio workers remain disabled: Boat `BOAT_R30H121_PHYSICAL_OWNER=0` is statically enforced, and Remote production paths retain legacy ownership without a worker claim call site.
- Ownership review found the Boat worker would exclusively own nRF SPI and E22 UART, with no other Boat SPI call sites. Remote's worker seam currently schedules typed poll requests from Core 0, but its I²C task fence requires the application task to execute the physical SC18IS606/SC16IS750 transactions. Thus it does not yet move radio hardware ownership to a dedicated worker. Those two radios share `Wire` and are serialized; the optional I²C mutex is not wired into the clients. Remote TF uses a separate SPI bus. The Core-0 PNG decoder runs synchronously at the same nominal priority as the dormant radio worker, so timing under decode load remains unbounded.
- FreeRTOS handoff queues are fixed-depth, copied DTO channels; overflow is sticky and queue lifetime requires all workers stopped. The dormant STOP path uses a separate STOP slot and epoch latch, but queue acceptance is not delivery confirmation, and stale work already dequeued still needs final STOP/epoch enforcement. Boat STOP is prioritized within each PHY service; the primary and backup radios remain sequential and an in-flight driver call cannot be preempted.
- Reviewed `Remote/tests/r30h116_latency.cpp`: its 7/13 µs times are synthetic fixture increments, not measured bus or RF latency. Boat worker maximum-step timing is diagnostic only and has no accepted deadline. No simultaneous-radio, RF-airtime, hardware STOP or core-contention acceptance is established. Remote poll ages/timeouts (100/200 ms) remain provisional fail-closed bounds.
- Updated [core allocation and migration acceptance](CORE_ALLOCATION_R30H66.md) with the current preflight findings and next gates. Commit `c31e1f2cec724f2a599d09dfba515b4fb71a7227` is synchronized to `platformio-unified-r30h20`; ZIP packaging passed [CI 47705086364](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47705086364). No firmware, ownership flag, pin, version, or hardware state changed; no build/test was run for this static audit. Production dual-core activation remains blocked on the Remote ownership design plus measured target acceptance.

### Remote I2C owner boundary and dual-radio STOP regressions — 2026-12-07

- Added an explicit bound-task check to the E22 commissioning FIFO write before its direct `Wire` transaction. Extended the existing production worker-lock source test to enumerate every direct Remote `Wire.beginTransmission`/`requestFrom` entry point and require a local owner check; all Remote host tests passed on `fa247497a6b5f01d4f5d4b58f327f4f26f0e1084` ([CI 47754486423](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47754486423)).
- Extended the dual-core lifecycle host regression with simultaneous primary/backup queue producers, isolated ordinary/critical queue saturation, and STOP arriving while a TX-admission callback is in flight. It confirms STOP inhibition is published without waiting, caller retry admits STOP after the callback releases, previously admitted TX cannot be revoked, and later routine work is rejected. Corrected Remote runtime fixtures to wait for worker health before expecting owner-side I2C service or injected service faults.
- Dual-core lifecycle host passed [CI 47754486431](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47754486431), Boat + Remote no-flash PlatformIO passed [CI 47754486388](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47754486388), and ZIP packaging passed [CI 47754486445](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47754486445) at the same commit.
- These are software-only regressions. They do not measure RF/bus STOP latency or simultaneous physical radio operation, change the Remote application-task I2C ownership model, or enable production workers. Current branch `platformio-unified-r30h20`; Boat VER014 and Remote VER028 unchanged.

### Dual-PHY poll fairness regression — 2026-12-07

- Extended `Boat/tests/r30h109_dual_phy.cpp` to assert that each completed scheduler iteration polls both PHYs even when one reports failure, and that the first-serviced PHY alternates between primary and backup. This proves scheduler ordering only; it is not concurrent RF transmission or a latency measurement.
- Exact commit `5223617b4614d8020c2965efb68d4d6b0c96134a` passed Boat host tests [CI 47755768718](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47755768718), the dual-core lifecycle host [CI 47755768661](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47755768661), Boat + Remote no-flash PlatformIO builds [CI 47755768676](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47755768676), and ZIP packaging [CI 47755768674](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47755768674).
- The local workspace has no C++ compiler, so test/build execution was performed by hosted CI. No hardware was flashed or physically tested. Production radio-worker ownership remains disabled; physical STOP-latency, shared-bus, RF coexistence and dual-core acceptance remain open. Boat VER014 and Remote VER028 remain unchanged.

### Remote I2C owner-claim race regression — 2026-12-07

- Extended `Boat/tests/r30h110_i2c_owner.cpp` with two simultaneous first-claim attempts. The regression requires exactly one task identity to bind the fence and confirms that the losing identity cannot access or later claim the I2C owner slot.
- Exact commit `a0bab67d5f5736c4f5989666939b20677a9aca94` passed Boat host tests [CI 47756707910](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47756707910), the dual-core lifecycle host [CI 47756707782](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47756707782), Boat + Remote no-flash PlatformIO builds [CI 47756707816](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47756707816), and ZIP packaging [CI 47756707861](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47756707861).
- This verifies the software owner fence under a host thread race only. It does not confirm ESP32 task/core identity, production I2C migration, physical STOP timing or dual-core runtime. The production worker gates remain disabled; Boat VER014 and Remote VER028 unchanged.

### Bounded E22 setup drain and callback audit — 2026-12-07

- The radio callback audit found one unbounded `while (uart_.available())` in the E22 configuration command's stale-input drain. Replaced it with a 64-byte cap and fail-closed behavior if input remains. Normal finite stale input still proceeds; persistent UART noise prevents configuration before any radio-profile command is written. Runtime E22 parsing was already capped at 32 bytes per update, and the nRF poll drains at most its three-frame hardware FIFO.
- Added `tests/r30h117_e22_test.cpp` cases for continuous UART input (exactly 64 reads, no setup write, configuration fails) and finite stale input (configuration still succeeds). Locally passed `Common/stage.py --check`, the 7-case E22 mirror contract, the 23-case radio preflight audit and `git diff --check`.
- Exact commit `c3159b6ffdaa335ab2917994a260aa3f14a001c8` passed Remote host tests [CI 47759178737](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47759178737), Boat host tests [CI 47759178679](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47759178679), dual-core lifecycle [CI 47759178699](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47759178699), transport queue stress [CI 47759178608](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47759178608), R30H-118 mock [CI 47759178703](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47759178703), standalone dual-core bench compile [CI 47759178601](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47759178601), Boat + Remote no-flash PlatformIO builds [CI 47759178636](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47759178636), source inventory [CI 47759178726](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47759178726), Boat safety/interface gates [CI 47759178698](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47759178698), and ZIP packaging [CI 47759178619](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47759178619).
- The 64-byte cap bounds the setup drain only. It does not establish a physical upper bound for ESP32 UART writes, SPI calls, RF airtime or end-to-end STOP latency. Production worker ownership remains disabled; Boat VER014 and Remote VER028 unchanged.

### Nonblocking radio-worker stop request regression — 2026-12-07

- Extended `Boat/tests/r30h95_radio_worker.cpp` with a controlled in-flight callback. It verifies `requestStop()` returns while the callback remains held, the task is not reported exited early, and exit follows after the callback is released. This covers the software lifecycle request/join distinction; it is not an actuator STOP or RF quiet test.
- Exact commit `20c69e8d23924eb2273815a46be890deb31953e6` passed Boat host tests [CI 47760077123](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47760077123), the dual-core lifecycle host [CI 47760077006](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47760077006), Boat + Remote no-flash PlatformIO builds [CI 47760077154](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47760077154), and ZIP packaging [CI 47760077035](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47760077035).
- Production workers remain disabled. Hardware STOP latency, callback execution-time bounds, RF quiescence and dual-core runtime acceptance remain open. Boat VER014 and Remote VER028 unchanged.

### P1 software revalidation and D: toolchain setup — 2026-12-07

- Installed an isolated Python environment under `D:\FlytecTooling\venv` and set PlatformIO's package/cache root to `D:\FlytecTooling\platformio-core`. PlatformIO 6.2.0 and Pillow 13.0.0 are available there; no project or firmware files were installed outside the repository build directories.
- Updated `Remote/tools/mbtiles_area_export.py` to use Pillow's `get_flattened_data()` API. The full offline-map suite now passes locally (12 tests, no deprecation warning) and in [Offline Map Tool Tests CI 47761650005](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47761650005). Packaging passed [CI 47761649999](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47761649999).
- Local Sonar `devkitc_v4_compile` and `devkitc_v4_adc_api_compile` builds succeeded. Added `workflow_dispatch` support to the Sonar host/target workflow so the complete hardware-independent target set can be revalidated without editing sonar source to trigger it. Exact commit `86aa21ad599ad45d9d193543300023b551be0fd7` passed [Sonar host and target tests CI 47763450371](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47763450371), including all configured Sonar compile profiles and the Boat sonar UART compile target.
- Boat and Remote host tests, dual-core lifecycle and no-flash firmware builds passed on the same source state at exact commit `20c69e8d23924eb2273815a46be890deb31953e6`: [Boat host 47760077123](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47760077123), [Remote host 47759178737](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47759178737), [dual-core lifecycle 47760077006](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47760077006), and [Boat + Remote PlatformIO 47760077154](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47760077154). The intervening commits changed only the map exporter and CI triggers, not Boat/Remote firmware source.
- These are compile and deterministic software-test results, not flashed boards or physical readings. P2 remains open for measured RF/bus STOP latency and production ownership acceptance; sonar acquisition, Lucky D+T protocol, lighting wiring, electrical freeze, mechanics fit and system water trials remain hardware/prototype gates. Production radio-worker ownership stays disabled; Boat VER014 and Remote VER028 unchanged.

### Common-revision P1/P7 software regression set — 2026-12-07

- Revalidated Boat host, Remote host, offline-map tools, Sonar host/target profiles, and Boat + Remote no-flash builds together on commit `11390c91d3f225c433915b672721618d71af6417`: [Boat host 47764252722](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47764252722), [Remote host 47764252637](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47764252637), [offline map tools 47764252695](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47764252695), [Sonar host and targets 47764252680](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47764252680), and [Boat + Remote PlatformIO 47764252760](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47764252760). Each completed successfully. These suites cover the deterministic simulated mission/safety, STOP, radio-loss, battery/RTH, sonar simulation/acquisition, and map conversion paths available in software.
- P7's software simulation coverage is green across these suites, but it is not one physical end-to-end mission and does not qualify RF concurrency, actual sonar/temperature accuracy, low-voltage behavior, actuator timing, RF loss recovery or controller failover on assembled hardware.
- P2's remaining acceptance requires the identified boards to measure core/task ownership, per-link service and bus-blocking time, STOP-to-ACK latency, RF coexistence and stack margin. Until then production dual-core ownership remains disabled. P3–P6 hardware interface/electrical/mechanical fit gates and P8 prototype commissioning also remain pending; Boat VER014 and Remote VER028 unchanged.

### Sonar water-temperature transport envelope — 2026-12-07

- Added one shared `−5.00°C..50.00°C` sanity envelope in `sonar_data_protocol.h`. The Sonar UART transmitter now refuses out-of-envelope temperatures before serialization, and Boat applies the same check before publishing a received value. This is a conservative transport/display bound only; it is not a Lucky D+T probe specification or calibration.
- Added host regression assertions for both accepted endpoints, zero, and one centi-degree outside each endpoint. Local no-flash PlatformIO builds passed for Sonar `devkitc_v4_uart_api_compile` and Boat `boat_sonar_uart_compile`. Exact source commit `ea623a258c8aa2d22b8f6e3e0f9ca4d52c88d99e` passed Sonar host/targets [CI 47869394021](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47869394021), Boat host [CI 47869394175](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47869394175), Remote host [CI 47869394154](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47869394154), and Boat + Remote no-flash PlatformIO [CI 47869394216](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47869394216). Dual-core lifecycle [CI 47869393720](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47869393720), transport queue stress [CI 47869393966](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47869393966), and project packaging [CI 47869393838](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47869393838) also passed. No sensor interface was selected, no hardware was enabled, and no physical temperature was measured.
- Rechecked official Lucky documentation. The FF718LIC-T manual is listed publicly, but the official download page does not provide cable pinout or host protocol; the D+T cable-transducer listing requires a compatible monitor and does not specify a serial output. Updated [Lucky D+T interface review](LUCKY_DT_DIGITAL_TEMPERATURE_R1.md); digital centi-degree telemetry remains a software contract, with hardware decoding blocked on exact-model documentation.
- Audited the auxiliary-light software path and BOM against the DFRobot module documentation. The current Remote→Boat→Sonar transaction is a single correlated group ON/OFF; only GPIO4 is reserved, and both hard activation gates remain zero. DFR0457 is one switch channel, so the recorded candidate switches the two compatible lamps together; it does not satisfy independently controlled two-channel lighting. Clarified this in the [priced BOM](PROJECT_PRICED_BOM_VER002.md). No lamp, circuit, or GPIO was enabled; separate outputs would need a second reviewed driver path and protocol/UI behavior.
- Ran the Boat/Remote GPIO map consistency auditor and its five mutation tests successfully. `Common/stage.py --check` initially detected stale Remote shared-source copies; refreshed all 46 canonical shared files to Boat and Remote, and the staging check then passed. This is a source consistency result only; it does not validate physical pin routing or electrical signoff.
- Reconciled the owner-confirmed 38-pin, 4 MB Sonar DevKit clone across the active Sonar continuation and both current PCB preview labels; older 40-pin notes remain only in dated history or explicitly superseded drafts. Exact module/clone revision and physical footprint fit are still unverified.
- Re-ran the combined-carrier nominal fit generator and KiCad 10.0.8 DRC using the 38-pad Sonar reference. Geometry passed (2.43 mm module-courtyard gap; 1.83 mm AFE reserve gap; 0.93/8.17 mm USB edge margins) and DRC reported zero violations, unconnected pads or footprint errors. Updated [fit-trial notes](PCB_DESIGN/combined_fit_trial/README.md). This shell has no schematic, nets or production footprints; USB connector geometry, antenna keepouts, clone dimensions and hull fit remain unverified.
- Refreshed the auxiliary-light BOM quote against Farnell Bulgaria on 2026-12-07: DFR0457 remains €3.36 ex VAT, 205 shown in stock. Two modules for independent outputs would currently be €6.72 ex VAT, but the firmware/button path remains group ON/OFF and no second GPIO is assigned. BOM is marked as a time-sensitive quote, not purchasing approval.

### Remote R6.4 CAD render audit — 2026-12-07

- Confirmed branch `platformio-unified-r30h20` at `b7344f9f` had a clean local checkout and successful packaging workflow [CI 47873796926](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47873796926). The CAD workflow successfully generated a complete R6.4 artifact at parent source commit `d97f17db` [CI 47873568385](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47873568385); its ZIP contains front/rear STL, four fit-coupon STL and assembly/front/rear/internal PNG previews.
- Visual inspection of the assembly and front renders exposed a shallow screen cutout: the cutter centered at Z=-0.1 left about 1.75 mm of the 3.5 mm panel over the display aperture. Corrected the cutter center to `front_th/2`, which spans Z=-0.1..3.6 and makes a full through-cut.
- Hardened the CAD workflow's OpenSCAD installation with apt retry support, `--no-install-recommends`, and bounded job/step timeouts. The workflow run on documentation-only commit `b7344f9f` remained in the install step with no logs available; a corrected-source build will re-run after this source commit. The previous artifact is a verified render only of the pre-fix model.
- Exact components, screen retention, battery restraint, antenna/coax routing, printer envelope, mesh fit and physical assembly remain unverified. No print release or physical fit claim; no Remote version marker advanced.

### Project completion target — 2026-12-07

- The user set **2026-12-11** as the project finish target. Work through all software, deterministic test, reproducible build, documentation and design-review items that can be validated without the prototype; record any physical acceptance gate that remains blocked rather than marking it complete.
- Required closeout work: rerun Boat, Remote, Sonar, map and dual-core software checks from a common head; resolve any code/test failures; finalize documented interfaces and design tables without guessing unknown hardware facts; refresh the project dashboard and BOM notes; synchronize every change to `platformio-unified-r30h20`.
- Physical acceptance remains conditional on boards/sensors and measurements: actual sonar and Lucky D+T interface, live temperature/depth, standby/wake, radio throughput and STOP latency, production dual-core runtime, electrical/safety signoff, mechanical fit, dummy-load/actuator trials and controlled water acceptance. Do not enable output paths or production worker ownership to meet the date.
- At target assignment, head `49681f640099f68fdf370f37561bead6abe91e5f` had a passing package [CI 47876426323](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47876426323); corrected R6.4 CAD build [47876426336](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47876426336) later completed successfully.

### Common software verification sweep — 2026-12-07

- Local PlatformIO Core 6.2.0 on `D:\FlytecTooling` successfully built all **19** disarmed target profiles: Boat 9/9, Remote 4/4 and Sonar 6/6. The re-run after the Sonar host-portability fix also passed Sonar 6/6. Remote display firmware reported 224,756/327,680 bytes RAM (68.6%) and 1,675,547/3,145,728 bytes flash (53.3%); Boat diagnostic 27,784/327,680 RAM and 384,288/3,145,728 flash; Sonar baseline 22,116/327,680 RAM and 265,068/1,310,720 flash. These are compiler estimates only.
- Boat Python suite passed **249 tests**; Remote offline-map/tool suite passed **12 tests**. Existing Sonar acquisition/UART and lighting contract tests compiled and ran under MSVC C++17 `/W4 /WX` after replacing `uint32_t` bin indices with `size_t` in `echo_profile_envelope.h`; this removes host narrowing warnings without changing ESP32 sample-range semantics.
- Targeted P2 host tests also passed under MSVC: dual-core lifecycle (`r30h94`), nonblocking radio-worker stop (`r30h95`), bounded transport queue stress (`r30h73`, 1,000 STOP rounds / 400 delivered IDs / two concurrent STOP writers), bounded TX service (`r30h101`), queued-generation invalidation (`r30h103`) and nRF PHY adapter (`r30h106`). The Windows build suppressed only the mock test fixture's safe `uint32_t` to `uint16_t` sequence increment warning in `r30h101`; it did not alter tested firmware code.
- `Common/stage.py --check` verified all 46 canonical shared files are consistent in Boat and Remote; `git diff --check` passed. No firmware was flashed.
- Corrected R6.4 CAD workflow [run 47876426336](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47876426336) passed and uploaded front/rear STL, four fit coupons, and four PNG views. Visual review confirms the screen aperture now cuts through the front face. Actual part fit, 310 mm panel print-bed compatibility, board retention, radio clearance and battery fit remain unverified.
- Changes and evidence are synchronized at `d6b852e8bffbeaf64145ff4c6205fb9197387c8b`; common-head Sonar host/target CI [47881484930](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47881484930), CAD artifact CI [47881484709](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47881484709), and package CI [47881484982](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47881484982) passed. Production dual-core ownership stays disabled; Boat VER014 and Remote VER028 remain frozen. No physical RF/STOP, live sonar/temperature, circuit, enclosure-fit, dummy-load or water acceptance is claimed.

### Deadline closeout and sonar BOM refresh — 2026-12-08

- Confirmed the finish target remains **2026-12-11**. The project dashboard and priced BOM now reflect the 2026-12-08 status/price refresh.
- Updated current candidate entries U1/U2 using DigiKey Germany listing captures returned on 2026-12-08: TUSS4470 EUR 4.23 ex VAT / EUR 5.08 Bulgarian-VAT planning; TPS7B6933QDBVRQ1 EUR 1.26 ex VAT / EUR 1.51 planning. The pages report 3,366 and 2,622 shown in stock, but their crawl timestamps are about three weeks and one month old, so neither price nor availability is certified live. Combined estimate EUR 6.59 before delivery; base project BOM EUR 736.18 remains the historical 2026-11-23 subtotal and was not re-quoted.
- No electronics are approved for purchase from these estimates. The Lucky D+T electrical interface, full carrier BOM, assembly, and all physical acceptance gates remain open pending confirmed hardware and measurements. Keep production dual-core and actuator paths gated.

### P1–P8 closeout boundary — 2026-12-08

- **Software-closeout complete:** P1 common-revision firmware/map validation; P2 source/host audit for ownership, queue protection, STOP invalidation and radio-service contracts; P7 deterministic simulation/regression coverage; map module, Remote renderer and offline-map tooling; and the R6.4 CAD artifact workflow have passing evidence recorded above. The d6b852e common-head firmware and CAD CI passed. The two later commits only updated documentation/BOM and did not change firmware source; GitHub reported no push-triggered workflow runs for the documentation-only status commit.
- **Software-prepared, physically gated:** P3 sonar acquisition/TUSS4470 transport contracts and temperature envelope; P4 group lighting command/state path; P5 provisional pin/net tables and combined carrier concept; P6 Remote enclosure CAD. These are not electrically or mechanically accepted and must not be described as operational hardware.
- **Physical acceptance still open:** exact Lucky D+T output/protocol and probe drive; ADC/AFE calibration; actual sonar shutdown/wake; live sensor values; exact controller revisions and connector wiring; RF throughput and STOP latency; production dual-core task/core ownership; independent light-channel wiring; PCB stackup/clearance and component fit; dummy-load, actuator and controlled-water trials. Production workers and actuator paths remain gated. No hardware was flashed or physically tested.
- Deadline remains **2026-12-11** for software-verifiable work. Do not waive any physical acceptance gate to claim the deadline met; if the prototype remains unavailable, report hardware acceptance as pending at closeout.

### Dual-core production activation gate audit — 2026-12-08

- Boat's endpoint compile profile includes the dormant `PhysicalTask` storage and start/stop methods, but `BOAT_R30H121_PHYSICAL_OWNER` defaults to 0 and a compile-time assertion rejects any value other than 0. `beginAsyncRuntime()` also rejects unless that gate and explicit commissioning/legacy-owner checks pass. No production task launch is enabled by the diagnostic endpoint build.
- Remote worker/runtime types are exercised through compile and mock benches. A repository reference audit found no production `RemoteWorkerRuntime` instance or application call to its `begin()` path. Runtime start also checks the bound I²C task identity, commissioning, and absence of legacy ownership.
- This confirms source-level activation gating only. It does not establish correct pin ownership, bus/RF arbitration under live load, task stack margin, STOP latency, or safe worker shutdown on physical boards. Production dual-core acceptance remains **NOT RUN**; no firmware or hardware was exercised in this audit.
- Expanded the existing [R30H-97 ownership document](R30H97_RADIO_CORE_OWNERSHIP.md) with a six-gate, non-actuating board acceptance sequence and evidence requirements. Numeric limits must be approved against the real hardware before capture; there is still no production worker enable or accepted physical measurement.

### Expanded software sweep — 2026-12-08

- Boat Python safety/source suite: **249 passed**. Remote source-contract suite: **18 passed**. Remote map/tool suite: **12 passed** after fixing SQLite read-only URI construction to use `Path.as_uri()` and percent-encode special characters; regression fixtures now place MBTiles files under a path containing spaces and `#`. Shared project-tool tests: **8 passed**. The Boat/R30H-10 audit suite's seven focused provenance mutations passed; `tools/flytec.py audit` now passes all configured source locks, upload/version checks, Common staging checks and tool tests.
- The audit caught an obsolete filename in `Boat/tools/verify_r30h10_physical_lock.py` and `Boat/source/README.md`; corrected references to the actual `boat_platformio_entry.cpp` adapter. No safety gate or firmware behavior changed.
- Local PlatformIO target rebuild was attempted with the existing D: installation. The compiler launches are blocked by a Windows **Illegal System DLL Relocation** error; the default build directory also produced WinError 650 when SCons attempted to replace its signature cache through the workspace junction. Moving the build output to a direct D: directory did not bypass the compiler launch error. This is a local tool-runtime failure, not a firmware compile diagnostic. No native `cl`, `g++`, or `clang++` host compiler is available on PATH.
- PlatformIO device enumeration still shows only Bluetooth COM3/COM4; no Boat, Remote or Sonar ESP32 is connected. No upload or physical check was performed. Exact-head hosted target CI remains the available firmware-build route; physical dual-core, RF and STOP acceptance remains blocked on hardware.

- Exact software-fix commit `1bf39f6a020a5e349d8d925fefb40fb4632f8e86` passed GitHub Boat portable host [47997353250](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47997353250), Offline Map Tool Tests [47997353195](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47997353195), Boat/Remote source inventory [47997353219](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47997353219), no-flash Boat + Remote PlatformIO [47997353221](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47997353221), and project packaging [47997353248](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47997353248). Sonar source was unchanged; its latest common-head host/target run remains [47881484930](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47881484930).

### Dual-core diagnostic stack baseline — 2026-12-08

- Commit `78da9af6fbea350469a66647d51d71ec60070966` adds minimum observed `uxTaskGetStackHighWaterMark()` samples for the two isolated R30H-90 diagnostic tasks. Serial output labels them `stack0_raw` and `stack1_raw`; raw units are intentionally preserved and no arbitrary stack threshold is asserted. The R30H-94 host lifecycle mock verifies that the minimum survives a later larger sample and task shutdown. These are diagnostic-task samples only, not production Boat/Remote task stack-margin evidence.
- Exact-commit GitHub Actions passed: standalone dual-core bench builds [48141575132](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48141575132), dual-core lifecycle host [48141575202](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48141575202), Boat + Remote no-flash PlatformIO builds [48141575111](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48141575111), mock-target compile [48141575016](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48141575016), Boat host [48141575165](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48141575165), Remote host [48141575134](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48141575134), transport queue stress [48141575124](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48141575124), Boat safety/interface gates [48141574967](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48141574967), source inventory [48141575300](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48141575300), and ZIP packaging [48141575004](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48141575004).
- Local generated Boat/Remote shared-source copies were staged from canonical `Common/source` and the local Git checkout is synced to the published branch head. Local Python/C++ launchers were unavailable, so test execution is evidenced by the exact-head hosted runs. No board was connected or flashed. Production dual-core ownership, loaded stack margin, bus/RF arbitration, measured STOP latency, and shutdown behavior remain for the non-actuating board acceptance sequence.

### Source reachability refresh and dashboard reconciliation — 2026-12-08

- The read-only source inventory workflow [48141575300](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48141575300) passed at `78da9af6fbea350469a66647d51d71ec60070966`. Its source tree is unchanged through the later documentation/test-only heads, so the inventory still applies: 332 Boat/Remote endpoint source files, 46 canonical Common files, 77 compile roots, 299 include-reachable files, 21 test-only headers, and one review-only header (`Boat/source/tracker_sensor_profile.example.h`). This static graph is a review aid, not proof that any candidate is safe to delete.
- The review-only profile is intentionally unsigned and is referenced by source guards and hardware documentation; retain it as an example. No blind cleanup or activation is warranted. The dashboard now shows the current inventory, exact verified code revision, CI evidence, and hardware acceptance boundary.
- Local and GitHub remain synced on `platformio-unified-r30h20`; no firmware source changed after the passing inventory and PlatformIO runs. The dashboard remains a static summary rather than a live CI feed.

### Dual-core diagnostic function-comment pass — 2026-12-08

- Added lifecycle, snapshot, task-wrapper, low-water aggregation, worker-loop, and shutdown-wait explanations to `Common/source/dual_core_diagnostic.h`, plus setup/loop descriptions in the standalone bench. Runtime behavior and production ownership gates are unchanged.
- Exact commit `ff4d9b2ddad578f3f76bfbc5e87214d6fcf87bc4` passed Boat + Remote no-flash PlatformIO [48150558029](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48150558029), standalone dual-core benches [48150557993](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48150557993), dual-core lifecycle host [48150558068](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48150558068), Boat host [48150558252](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48150558252), Remote host [48150557899](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48150557899), R30H-118 mock [48150558038](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48150558038), transport queue stress [48150557919](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48150557919), Boat safety/interface gates [48150558149](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48150558149), source inventory [48150557900](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48150557900), and ZIP packaging [48150558110](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48150558110).
- No ESP32 board was connected or flashed. Current diagnostic stack readings still cover only the two isolated bench tasks; production task stack margin, bus/RF arbitration, loaded STOP latency, and shutdown behavior remain for board acceptance.

### Sonar detector contract comment audit — 2026-12-09

- Reviewed every function in the active Sonar ADC acquisition, temperature ADC, UART publisher, TUSS4470 SPI transport/codec, and echo detector implementation. Each function has an adjacent implementation summary or a header contract; no runtime or pin-gate change was needed.
- Expanded `EchoProfileDetector::detect()` documentation to state its measured-input requirement, threshold-run behavior, peak reporting, approximate 50 cm–100 m range gate, and the fact that its time-of-flight estimate still requires real transducer/front-end/water calibration.
- This was a documentation-only change. It does not activate ADC capture, TUSS4470 SPI, UART output, or any production sonar hardware path. Exact-head Sonar host and target CI passed at `30e439a46bab8723eb08191484849928d49a707e` ([run 48358155682](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48358155682)); project ZIP packaging also passed ([run 48358155683](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48358155683)). Physical acquisition and sensor calibration remain NOT RUN.
- Refreshed the bilingual [project dashboard](PROJECT_DASHBOARD.html): its sync date and latest verified Sonar commit/evidence now match the December 9 verification. Boat/Remote and dual-core evidence remains linked to its separately verified exact head.

### Sonar power-frame host coverage — 2026-12-09

- Extended the existing Sonar host contract test to round-trip correlated ON and OFF frames, confirm ACK type/state/command ID, reject single-bit corruption in every frame byte, and reject invalid state or reserved command ID zero. This exercises the wire codec/parser only; it does not claim that the ESP32 woke or entered deep sleep.
- Exact commit `840b3a9f75d66a56250a4e74103b22eb1e153e9a` passed Sonar host, all six Sonar PlatformIO compile profiles, and the isolated Boat UART target build ([CI run 48362323704](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48362323704)). No physical board was connected or tested.

### Remote Sonar power ACK recovery audit — 2026-12-09

- Confirmed the Remote UI begins with power state unknown, keeps the request pending through ACCEPTED, and clears back to unknown/retryable after DUPLICATE, REJECTED, or TIMEOUT. Sonar power remains primary-link only; the display does not claim that a software ACK proves actual AFE power or deep sleep.
- Extended `radio_ack_tracker_test.cpp` with Sonar power duplicate, rejection, timeout, and backup-link rejection cases. Corrected its test guide, which incorrectly said Boat ACK generation and UI display were still pending.
- Exact commit `59f542690bd51ecb54409dced3828a636184978b` passed Remote portable host tests [48363837378](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48363837378), Boat + Remote no-flash PlatformIO target builds [48363837763](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48363837763), and project packaging [48363837681](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48363837681). Actual wake, deep sleep, and AFE-off behavior remain NOT RUN on hardware.

### Sonar standby status wording — 2026-12-09

- Corrected the Remote status: a successful Sonar Off request ACK no longer displays “ESP32 DEEP SLEEP.” It now reports that the Off request was acknowledged while sleep entry and AFE shutdown remain unverified. Added a source comment to define the UI standby flag as acknowledged software state, not measured hardware state.
- Commit `7024d60f983bfaa55a77d5def8dcad072f9bc401` contains only this UI text/comment correction. Its push-triggered exact-head workflows completed successfully: Remote portable host tests [48365477951](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48365477951), Boat + Remote no-flash PlatformIO builds [48365477664](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48365477664), Sonar host and target tests [48365477741](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48365477741), source inventory [48365477701](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48365477701), and ZIP packaging [48365477718](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48365477718).
- The compile/test evidence validates source and test targets only. Sonar UART/pin audits are still unsigned, so deep sleep/wake and AFE power changes remain gated and are not proven by this CI run. Local branch `platformio-unified-r30h20` was clean and at documentation-only commit `5543a3dacb1bfb788ed7f7234716ce468771f537` when this update began.

### Exact-head Remote standby UI verification — 2026-12-09

- Reconciled the earlier unverified note above against GitHub Actions for source commit `7024d60f983bfaa55a77d5def8dcad072f9bc401`: Boat + Remote no-flash PlatformIO, Remote portable host, Sonar host/target profiles, conservative source inventory, and ZIP packaging all passed. The source change itself is wording/comment only; there is no hardware-state evidence.
- Updated the project dashboard's reconciled date, latest verified code link, and exact-head CI evidence. The local checkout remains on `platformio-unified-r30h20`; no firmware or release version changed.

### Sonar deep-sleep wake-line electrical audit — 2026-12-09

- Traced the Remote request through Boat `BoatSonarUartPort` to the Sonar power parser. Sonar deep sleep uses candidate RTC GPIO33 as active-low wake and GPIO17 as UART command RX; Boat currently pulses candidate GPIO47, then sends the framed ON request over the same configured TX signal. This requires an explicit fanout/wiring contract from Boat TX/wake to both Sonar inputs.
- The Boat pin contract identifies GPIO47/48 as 1.8 V-domain pins on the selected ESP32-S3-WROOM-2 `V` module. Boat and Sonar UART/wake pin audits are both still unsigned. Therefore GPIO47 must not be approved as a direct 3.3 V UART-high source without a reviewed level/interface circuit; deep-sleep wake and post-wake UART delivery remain unverified. Keep sonar runtime disabled until the electrical path, default levels, and boot timing are checked against the exact modules.
- No code, pin assignment, feature gate, or hardware state changed in this audit. Relevant sources: `Boat/source/boat_sonar_uart_port.cpp`, `Boat/source/boat_radio_hw_config.h`, `Boat/source/boat_gpio_connection_contract.h`, and `Sonar/src/sonar_pin_map.h`.

### Remote Sonar On acknowledgement wording — 2026-12-09

- Updated the Remote sonar screen so a successful Sonar On command ACK reports `SONAR ON REQUEST ACK • LIVE DATA UNVERIFIED` until a fresh depth reading or echo profile arrives. Simulation status retains priority and still identifies demo data. The existing Sonar Off acknowledgement continues to say that sleep/AFE shutdown are unverified.
- Exact source commit `acd31f065641d40595bd46ef47ef72ee28ec5026` passed Remote portable host tests [48367488226](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48367488226), Boat + Remote no-flash PlatformIO [48367488352](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48367488352), Sonar host/target tests and Boat sonar UART target [48367488341](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48367488341), conservative source inventory [48367488350](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48367488350), and packaging [48367488272](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48367488272).
- This is a UI provenance correction. A command ACK still does not prove that the sonar ESP32 woke, that its AFE rail is powered, or that live acquisition is commissioned. Local branch `platformio-unified-r30h20` was clean and synced at this commit when the CI results were recorded; Boat VER014 and Remote VER028 remain unchanged.

### Remote sonar live-data status ordering — 2026-12-09

- Adjusted the sonar status priority so a fresh measured depth or echo profile is shown even when the Remote has not yet received a power-command ACK after startup. If no live data exists, the UI distinguishes an acknowledged ON request from an unknown power state; demo profiles remain labeled as simulation.
- Exact source commit `d87ffaf40127a05180fba73906c612b5d1195818` passed Boat + Remote no-flash PlatformIO [48374684841](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48374684841), Remote host [48374684819](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48374684819), Sonar host and all target profiles including the Boat UART target [48374684801](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48374684801), source inventory [48374684804](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48374684804), and ZIP packaging [48374685075](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48374685075).
- The Sonar host and target jobs verify only their software contracts/build profiles. Physical GPIO47 level translation, wake fanout, AFE gate, actual wake, and live capture are still not verified. Production sonar and dual-core paths remain disabled.

### Host-tested sonar UI status policy — 2026-12-09

- Moved the sonar-screen status priority into the existing portable `sonar_display_model.h` and added cases to `sonar_simulation_e2e_test.cpp`. Coverage includes pending requests, replay/demo precedence, standby acknowledgement, live depth/profile with and without heading, ON ACK without live data, and unknown power before data. Fresh live sonar evidence now outranks an absent startup ACK.
- Exact source commit `583cd75c49562458c64e12a7c09c2bb7c6132fdf` passed Remote portable host tests [48376327488](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48376327488), Boat + Remote no-flash PlatformIO builds [48376327512](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48376327512), Sonar host/target tests and Boat UART target [48376327706](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48376327706), source inventory [48376327988](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48376327988), and packaging [48376328112](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48376328112).
- This verifies display-state selection and firmware compilation only. It does not enable sonar acquisition or confirm physical deep sleep, wake, AFE switching, or the GPIO47 interface. The local branch and GitHub source were synchronized at this commit before the documentation update.

### Measured sonar profile Boat-to-Remote end-to-end coverage — 2026-12-09

- Extended the existing deterministic sonar end-to-end host test to run a measured 128-bin echo envelope through Boat's stop-and-wait sender, the production payload encoder, authenticated radio-frame seal/verify, Remote payload decoder, primary-link gate, reassembly, BoatState, and the Remote measured-profile display selector. The same test now covers both synthetic demo profiles and measured profiles without adding another test file.
- Exact source commit `31ae34e1d3dce4d95a765a442c041f9d61dfc947` passed Remote portable host tests [48395034988](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48395034988), Boat + Remote no-flash PlatformIO builds [48395035153](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48395035153), and ZIP packaging [48395035068](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48395035068).
- This closes the software-level measured-profile transport/display regression. It does not establish real sonar acquisition, RF throughput, fragment loss behavior over physical radios, or calibrated fish detection. Production sonar and radio workers remain gated.

### Software deadline closeout check — 2026-12-10

- The latest firmware-source verification remains exact source commit `31ae34e1d3dce4d95a765a442c041f9d61dfc947`: Remote host regression [48395034988](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48395034988), Boat + Remote no-flash PlatformIO [48395035153](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48395035153), and packaging [48395035068](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48395035068) passed. The current branch commit `e245acd9902598f540c36f83790d9718b210f200` changes only this checkpoint and the dashboard; its packaging workflow [48396234436](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48396234436) passed. No source was changed after the exact-head firmware verification.
- The deadline dashboard and branch-sync date are reconciled to this documentation update. The software-closeout scope recorded in the 2026-12-08 P1–P8 boundary is complete for work that can be validated without boards. The remaining deadline risk is physical acceptance: real sonar/temperature and sleep-wake behavior, production dual-core task ownership and loaded timing, RF/STOP measurements, electrical interface confirmation, and actuator/field tests. These cannot be honestly marked complete from host tests or CI; keep production workers and outputs gated until accepted.

### Sonar profile authenticated ACK round trip — 2026-12-13

- Extended the existing measured-profile host scenario across both endpoints: Boat profile fragments are authenticated and accepted by Remote on the primary-link path; Remote's bounded receipt is snapshotted and encoded into a heartbeat; the heartbeat is authenticated, decoded by the Boat-side codec, and passed to the stop-and-wait sender. The test also rejects a tampered heartbeat and a duplicate ACK. No firmware runtime behavior or release marker changed.
- The first exact-head host run exposed a test-link configuration error: it linked Boat's telemetry encoder, which does not define Remote's heartbeat-with-profile-ACK encoder. Boat + Remote no-flash PlatformIO passed [49073095158](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49073095158) and packaging passed [49073094986](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49073094986), while the Remote host workflow failed at that link step [49073095168](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49073095168). Corrected the workflow to link Remote's encoder; the exact final workflow revision passed Remote host tests [49073533862](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49073533862).
- Test source commit is `4252c1b76286942b0ccdfe95e5ee99a770b80290`; the final workflow correction is on `2e085cf4599c4adf6c07f4e99d177b706f456854`. The branch and local checkout were reconciled at the latter commit on 2026-12-13. The 2026-12-11 software target was therefore met two days late for this final regression. This is host/CI evidence only; live sonar, physical radio ACK delivery, RF performance and hardware acceptance remain open. Production workers remain gated.

### Measured sonar retry after dropped ACK — 2026-12-13

- Extended the existing measured-profile host scenario to drop Remote's first authenticated heartbeat ACK, assert Boat waits until the 350 ms retry deadline, retransmit the same profile fragment with a fresh authenticated frame sequence, and verify Remote accepts and ACKs the repeated fragment before Boat advances. Tampered heartbeat and duplicate-ACK rejection remain covered. This is deterministic transport-policy coverage; it does not measure real RF loss or latency.
- Exact final head `f24cd25f7ab4b57608c53009062fdbae48759952` passed Remote host tests [49075102734](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49075102734), Boat + Remote no-flash PlatformIO builds [49075102692](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49075102692), and packaging [49075102735](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49075102735). The Boat and Remote target jobs both passed; nothing was flashed.
- Local and GitHub `platformio-unified-r30h20` now match cleanly at `f24cd25f`. No release marker or production-worker gate changed. Live sonar/RF behavior, hardware acceptance, and dual-core physical runtime acceptance remain open.

## 2026-12-15 — Sonar frozen, logic-carrier electrical review

- Freeze sonar development for a future upgrade. Preserve the existing sonar source, candidate netlist and combined mechanical trial. No sonar firmware or hardware activation was changed.
- Prepare separate [Boat and Remote logic-carrier drafts](PCB_DESIGN/logic_carriers/README.md). Each includes a KiCad schematic, routed four-layer PCB, assembly preview, candidate BOM, connector schedule and test points. Sonar and motor/solenoid interfaces are excluded.
- KiCad 10.0.8 review passed for both boards with zero ERC, DRC, unconnected and schematic-parity violations. The model-to-schematic comparison matched 106 Boat pins and 131 Remote pins. Run `review.py` as documented in the carrier README to repeat the checks.
- Next, confirm actual module pinouts and voltage domains, connector ratings, regulator capacity and sequencing, RF return paths, and enclosure fit. The Boat draft is 77 × 79 mm; Remote is 105 × 92 mm. Neither design is released for fabrication. No physical tests were performed.
- Boat VER014 and Remote VER028 remain unchanged. Production firmware gates and prior software CI evidence remain as recorded above.

### Carrier fit and connector review — 2026-12-15

- Reduced the Remote logic carrier to 100 × 75 mm and added a nominal display-stack placement study. The assumed stack places the display at 0–10 mm and the populated carrier at 15–34.6 mm behind the front panel, with 5.5 mm clearance to the power aperture. These are planning assumptions and require physical verification.
- Separated adjacent harness keys to reduce accidental swaps, moved the Boat H1 mounting hole clear of the reference DevKit body, and refreshed the schematics, routed boards, BOM and assembly previews.
- KiCad 10.0.8 reported zero ERC, DRC, unconnected and parity violations for both designs. The schematic comparison matched 106 Boat and 131 Remote pins. The independent firmware/geometry audit and eight fault-injection tests passed. A read-only CI workflow now checks the portable contracts and placement study.
- Next, verify exact module pinouts and voltage domains, connector and trace current ratings, regulator sequencing, RF return paths, and physical enclosure fit. Neither carrier is released for fabrication. Sonar remains frozen and firmware gates are unchanged.

### Carrier power, thermal and RF review — 2026-12-15

- Added a reproducible [provisional power budget and RF review](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md). Under assumed simultaneous loads, 85% converter efficiency and 25% reserve, Boat logic is 6.180 W and Remote logic is 4.350 W. These exclude actuator, charging and sonar loads. The Remote logic supply path is unverified.
- The initial boards had trace-only ground routing. Added interrupted In2 GND pours of 4,768.5 mm² on Boat and 5,977.4 mm² on Remote. Each fill has five outlines. The pour uses solid through-hole connections and thermal relief on SMD ground pads. The nominal Boat antenna reserve remains clear in the CAD audit.
- Power arithmetic and RF geometry tests passed locally. The read-only carrier CI workflow also runs the portable checks. No physical thermal, current, RF or fit measurements were made.
- Next, review return-path continuity and wider shared-power routing, then verify exact modules, regulator capacity and sequencing, connector ratings and enclosure clearances. Keep fabrication and commissioning pending. Sonar remains frozen and firmware gates are unchanged.

### Shared power paths and enclosure heat — 2026-12-15

- Widened 70 Boat and 77 Remote tracks from 0.50 to 0.80 mm where copper clearance permits. Refilled the interrupted In2 GND pours. Both boards pass KiCad ERC, DRC and parity with zero unconnected items. Remaining 0.50 mm segments and 0.25 mm fanouts need current and thermal review.
- Regenerated both boards in an isolated temporary directory using the updated generator. Both regenerated designs passed KiCad DRC and schematic parity with zero violations or unconnected items. The checked-in boards also passed the full review.
- The [shared-path model](PCB_DESIGN/logic_carriers/shared_path_review.py) estimates lower assigned trace-only drops for the Boat DevKit and Remote nRF paths. The model omits the ground pour and parallel current sharing. Its assumptions and before/after figures are recorded in the [power review](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md).
- Added a sensitivity study using the nominal Remote SCAD bounding box. The middle assumed case gives a 17.3 K lumped rise at 5.118 W, with large variation across assumptions. Battery, charging, solar heating and local hot spots remain unmodeled. No physical thermal or current tests were performed.
- Next, verify actual module power paths and connector ratings, review local heat transfer around the display, battery and converters, and validate antenna clearances. Physical measurements and fabrication release remain open. Sonar is frozen and firmware gates are unchanged.

### Module power and heat-clearance review — 2026-12-15

- Added a reproducible [contact and clearance screening](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md). The modeled JST contacts are within conditional series reference ratings. Socket and jumper ratings remain unverified.
- The proposed Remote 3.3 V logic feed depends on Waveshare H8 selection and at least 125 mA of verified spare capacity. Keep J1.1 disconnected until voltage, capacity and sequencing are confirmed.
- Moved the distribution placeholder to (−65, −50) mm. Its nominal carrier gap is now 9.5 mm and its battery gap is 8 mm. Actual depth and cable routing remain open. All clearances are planning distances only.
- Next, review RF and enclosure integration against the actual modules and connector drawings. Physical verification and fabrication release remain open. Sonar stays frozen.

### Remote RF corridor study — 2026-12-15

- Added nominal nRF and E22 coax routes around the joystick envelopes and showed them in the [placement preview](PCB_DESIGN/logic_carriers/remote/placement_study.svg). The center-to-opening planar paths measure 84.1 mm and 87.6 mm. These are planning distances.
- The portable check clears modeled obstacles with 2 mm padding and checks the antenna openings. Actual connector positions, cable bends, depth, antenna separation and RF coexistence remain unverified.
- Next, reconcile the purchased module drawings and harness geometry with the enclosure. Confirm the power-source hold before any assembly or fabrication release. Sonar and firmware remain unchanged.

### Module adapter endpoint review — 2026-12-15

- Extended the [harness schedule](PCB_DESIGN/logic_carriers/HARNESS.csv) with endpoint targets and evidence levels. E22-900T22S pad numbers and SC18IS606-EVB I²C header positions come from manufacturer documentation. Other module labels remain candidates.
- Verified the host/module UART direction and added regression tests for swapped E22 connections. The Remote SC18IS606 adapter uses separate I²C and SPI headers. The SC16IS750 breakout, oscillator and strap settings still need physical confirmation.
- Next, select the exact breakout revisions and confirm mating connectors, pin 1 orientation, voltage domains and cable lengths. The Waveshare 3.3 V hold and all physical acceptance gates remain open. Sonar and firmware remain unchanged.

### Session handoff — 2026-12-15

- Resume on `platformio-unified-r30h20`. The last engineering commit is [56665095](https://github.com/vankatad4-hue/BaitBoat-Update/commit/56665095b3b69cd0dc954245a9372ef5a28ec56e). The [carrier review](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49612680222) and [packaging](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49612680216) passed for that commit.
- The [harness schedule](PCB_DESIGN/logic_carriers/HARNESS.csv) records endpoint targets and evidence levels. Manufacturer pad/header references are limited to the documented E22-900T22S and SC18IS606-EVB positions. Other module labels and the DevKit crosswalk still need physical confirmation.
- Start with exact breakout revisions and mating connector drawings for the SC16IS750, nRF, sensors and power modules. Check pin 1, signal direction, voltage domains, address straps, oscillator and cable routing against the schedule. Keep Waveshare J1.1 disconnected until H8 selection, spare 3.3 V capacity and sequencing are verified.
- The carrier PCB checks, nominal placement and RF corridor studies are documented in the [carrier README](PCB_DESIGN/logic_carriers/README.md) and [power review](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md). Fabrication, physical fit and electrical acceptance remain open. Sonar is frozen. Boat VER014 and Remote VER028 remain unchanged.

### Carrier mating housings — 2026-12-17

- Generated candidate housings and cable labels for 23 JST headers. The [swap review](PCB_DESIGN/logic_carriers/README.md#cable-labels-and-mating-housings) records the six matching Boat/Remote plug pairs. Label both ends, especially E22, I²C and 5 V. Local contracts, placement and 29 tests passed.
- Next, check module-side connectors and SC16IS750 breakout clock and straps. Choose crimp contacts against wire gauge and insulation. Keep Remote J1.1 disconnected pending supply checks. No PCB or firmware changes. Sonar remains frozen.

### Wire and bridge review — 2026-12-17

- The [carrier BOM](PCB_DESIGN/logic_carriers/BOM.csv) lists 132 candidate crimps across 23 housings. Leave Remote J1.1 empty. The [schedule](PCB_DESIGN/logic_carriers/HARNESS.csv) now identifies GY-91 VIN, the Sirius radio reference pins and both SC18IS606-EVB headers. Confirm actual wire, pin orientation and loaded voltage drops before assembly.
- Remote SC16IS750 startup retains 9600 baud, with 1.8432 MHz as default and 14.7456 MHz as a [build option](PCB_DESIGN/logic_carriers/README.md#remote-j11-clock-and-address). Bank and divisor readback do not establish the fitted oscillator. The exact breakout remains open. All 32 local carrier tests, placement and unsigned radio preflight passed. No hardware was flashed or physically verified.
- Next, review module cable transitions and the shared I²C pull-up budget. Confirm J11 GPIO access, clock and 0x48 straps, J8 ADDR=SDA at 0x4A and H8 voltage, headroom and backfeed before power-up. Keep production workers gated and sonar frozen.
- [68deb1ce](https://github.com/vankatad4-hue/BaitBoat-Update/commit/68deb1ce028f2063951a375d0947e22f567dd583) passed [Boat and Remote PlatformIO](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49985897397), [Remote host tests at both clocks](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49985897378), [source inventory](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49985897421), [carrier contracts](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49985897325) and [packaging](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49985897344). The local default Remote diagnostic build passed without the optional generated Bulgarian font. CI compiled that font. The local radio preflight and worker activation suites passed 30 tests.

### Shared bus and adapter follow-up — 2026-12-17

- **Keep Remote J1 unplugged, including SDA and SCL.** H8 controls the external pull-up voltage even when J1.1 is empty. The [wiring schedule](PCB_DESIGN/logic_carriers/HARNESS.csv) now lists the Adafruit PCB header positions for J6–J8. Check the actual board revisions before making cables.
- The [I²C review](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#shared-i2c-lines) models SDA separately because the ADDR=SDA strap on the reference ADC adds a 10 kΩ pull-down. Keep both carriers' optional pull-ups empty. All 37 local carrier tests, generated tables and nominal placement passed. The calculations do not establish physical acceptance.
- [289cca36](https://github.com/vankatad4-hue/BaitBoat-Update/commit/289cca3696d4d39617f17a10a8bf027b76791223) passed [all 37 carrier tests, wiring contracts and nominal placement](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49987063776) and [packaging](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49987063735). This follow-up changed the harness review and documentation only. Firmware evidence remains at `68deb1ce`. No board was powered or flashed.
- Next, review Boat J3–J6 supply and bus loading against selected modules, then check transitions between the module pigtails and carrier terminals. Confirm J11 supply and oscillator, J10 JP4 links, J8 address and SDA hold time, and H8 voltage, spare capacity and sequencing before connection. Sonar remains frozen. Production workers and uploads remain locked.

### Carrier and Remote enclosure review — 2026-12-18

- Resume on `platformio-unified-r30h20`. Engineering revision [44df51dd](https://github.com/vankatad4-hue/BaitBoat-Update/commit/44df51dd1d6d03d6d0f29b350e5e805b8071d698) passed [carrier checks](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50342615047), [Remote CAD export and mesh checks](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50342615065) and [packaging](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50342615017). Use this CAD export instead of the earlier `06399446` export, which had a raised label across a screw opening.
- All 46 portable tests passed locally and in CI. KiCad 10.0.8 reported zero ERC, DRC, unconnected or parity findings across 106 Boat and 131 Remote pins. Local board inspection checked pad nets, values, library footprints, population and nominal placement. Fault tests changed each of 237 pins and 64 fit flags individually. The unsigned radio preflight passed. No hardware was flashed, powered or commissioned. Firmware sources are unchanged from the verified `68deb1ce` build and were not rebuilt in this mechanical and electrical review.
- The [Boat sensor review](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#boat-sensor-feeds-and-i2c) budgets 125 mA for J4–J6 including reserve. This is a planning allowance. Leave carrier pull-ups unpopulated pending the actual module inventory. The [wiring schedule](PCB_DESIGN/logic_carriers/HARNESS.csv) covers 23 cable transitions. Boat J6 maps to Waveshare H3/H4 in order 1, 2, 4, 3. **Keep the whole Remote J1 plug disconnected.**
- The [assembly layout](PCB_DESIGN/logic_carriers/remote/placement_study.svg) uses revised joysticks, radio and converter positions and one 84 × 42 × 42 mm battery placeholder. The shell has separate OK and Back openings, two rear antenna bores and one lower-wall USB slot. Six exported meshes passed connected-surface and aperture checks locally and in CI. The front and rear each span about 310 × 209 mm. The [CAD package](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50342615065/artifacts/17247466063) matched SHA-256 `ba523f13035cb98b349a7e087a43cfc907328a6255e075f7d157330e18339af8`. All dimensions are provisional.
- Next, prepare screen retention, carrier standoffs and a removable battery cradle around the actual board holes, flex, connector and pack envelopes. Confirm printer volume before choosing a split. Resolve the nine harnesses with project roles only, check the H8 supply, J8 timing, J10 jumpers and J11 oscillator, and verify loaded logic levels and sequencing before connection. Physical fit, power, temperature, RF and bench signoff remain open. Keep sonar frozen, production workers disabled and uploads locked. Boat VER014 and Remote VER028 remain unchanged.

### Removable Remote hardware and harness review — 2026-12-19

- Resume on `platformio-unified-r30h20`. [1bab77b0](https://github.com/vankatad4-hue/BaitBoat-Update/commit/1bab77b02ff7f61b429d13a0fdb90ef3cabc9a9f) passed [carrier checks](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50493640429), [CAD export](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50493640367) and [packaging](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50493640358). Use the [new CAD package](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50493640367/artifacts/17312460691) with the corrected exploded preview. Verified SHA-256 `b032d29ef42712a22975b9d0152ac9187b90f6642363946ab204ccfe4848a3da`. Its 16 meshes match the first export at `62ee3c75` and passed local geometry checks again.
- The [parts guide](../Remote/New_Handheld_Remote/MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md#prototype-parts-and-assembly) covers full shells or six split pieces with four bars, detachable bezel, four PCB standoffs and the single-pack 1S4P tray. The assumed bed is 220 × 220 mm with 5 mm per edge. A 209 mm wing leaves 1 mm total spare length. Use dummy blocks for the 106.1 × 67.8 × 10 mm display and 84 × 42 × 42 mm protected pack assumptions. Actual printer, connector access, straps, glass clearance, joint strength and weather resistance remain unverified.
- All 56 portable tests passed locally and in CI. Local KiCad 10.0.8 reported zero ERC, DRC, unconnected or parity findings across 237 pins. The [nine proposed inline service pairs](PCB_DESIGN/logic_carriers/README.md#inline-service-pairs) cover 34 circuits on the [23-cable schedule](PCB_DESIGN/logic_carriers/HARNESS.csv). Verify module ends, wire and crimp compatibility, original JST swaps and strain relief before ordering. Prices remain the earlier snapshot.
- **Keep Remote J1 and J14 unplugged.** The [supply review](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#feed-limits) found only 18 mA modeled J9 trip margin and about 4.66 V at the DevKit before external wiring losses. J14 needs 550 mA in the current study and its candidate switch cannot sustain a 1.5 A source advertisement. Keep the existing H8, J8, J10 and J11 checks open. No protection parts, wires, fuses or charger have been qualified.
- Next, compare lower-drop J9 alternatives and a compatible isolated USB-C source arrangement, then rerun the six-rail and return budgets. Obtain exact module drawings and trial the tray, joints and mounting patterns without power. Verify powered-off signal paths before any powered commissioning. The unsigned preflight still has 22 physical signoffs and 22 RF trials outstanding. No firmware changes since the verified `68deb1ce` source. Boat VER014 and Remote VER028 remain unchanged. Sonar stays frozen, production workers disabled and uploads locked.

### Boat power, Remote USB-C and manufacturer display fit — 2026-12-20

- Resume on `platformio-unified-r30h20`. Engineering [2025e8b8](https://github.com/vankatad4-hue/BaitBoat-Update/commit/2025e8b8dd49ac1b3586abecc5163ed7dfe74331) passed [all 70 portable tests](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50603311609), [CAD checks](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50603311630) and [packaging](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50603311674). All 70 tests passed locally. KiCad 10.0.8 matched 106 Boat and 131 Remote pins with zero ERC, DRC, unconnected or parity findings. The unsigned radio preflight passed. No firmware changes, rebuilds, hardware tests or uploads in this pass.
- The [revised Boat PCB](PCB_DESIGN/logic_carriers/boat/Boat_Logic_Carrier.kicad_pcb) widens clear 5 V and return segments up to 2 mm. Route centre lines, jumper and via positions are preserved. The [J9 study](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#boat-j9-margin-study) estimates 155.0 mV pair drop versus 208.3 mV previously. With the candidate TPS259474L the present routing gives 4.715 V nominal and 4.438 V at the low source with reserve. Do not treat the 4.812 V wide-pair study as routed copper. J9 remains on hold.
- **Keep Remote J1 and J14 disconnected.** The [local USB-C supply proposal](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#standalone-remote-usb-c-source) omits J13.2 and J14, adds a separate logic regulator and requires a redesigned isolated signal adapter. It models 4.7996 V at the source versus 4.5053 V via the carrier. The 40 mΩ contact case already misses the 4.75 V trial display target. The adapters, external shutdown latch, wiring, fuse and charger are unqualified. The [schedule](PCB_DESIGN/logic_carriers/HARNESS.csv) still describes the original held harness. It checks 133 positions on 23 plugs. The E22 pad 3 documentation conflict holds Boat J8 and Remote J12.
- **Use the [new CAD package](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50603311630/artifacts/17356158945) as a complete set.** SHA-256 `a7fdd0ea86f8e264e5d654961e877343d62bba20e724db31bb5f5d3459eeb556`. All 17 meshes passed the local recheck. Six previews and the parts guide are included. The [Waveshare STEP check](../Remote/New_Handheld_Remote/MECHANICAL/REMOTE_INTERNAL_LAYOUT_R6_3.md) found a 1.9 mm overlap with the old seat. Use four bridges at the factory mounting seats, the revised face and bezel and the 30 mm carrier seat. Locally checked 691 non-boss component bounds, four boss seats and 14 rear connector positions. The upper USB-C opening clears a trial 10 mm plug by 0.57 mm but a 12 mm plug interferes.
- Next, review a shorter isolated JP1 path, the loaded USB-C source and cable, cutoff tolerance and fault latch. Confirm the exact E22 breakout and display revision before wiring. Verify the cable turns, antenna clearance, battery restraint and control travel with unpowered samples. No assembly or fabrication release. Keep sonar frozen, production radio workers disabled, uploads locked and Boat VER014 / Remote VER028 unchanged. The 22 physical signoffs and 22 RF trials remain outstanding.

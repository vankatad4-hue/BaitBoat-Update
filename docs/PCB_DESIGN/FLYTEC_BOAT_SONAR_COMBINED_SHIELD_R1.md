# Flytec combined Boat + Sonar shield — R1

**Status:** concept and trial-fit preview only; not a schematic, verified fit, or fabrication design. Updated 2026-12-05.

## Decision and trial envelope

Combine the Boat ESP32-S3 carrier interface and independent 4 MB / 38-pin classic ESP32 Sonar coprocessor with the TUSS4470 front end on one custom PCB. Keep Remote on its own shield. The Open Echo shield is excluded; use the TUSS4470 circuit as the design reference. Keep motor drivers and solenoid drivers off this PCB.

Use the historical **77 × 79 mm** carrier outline as a trial target because the owner asked to explore the old free-space dimensions. This is not a measured hull opening or a currently validated mechanical limit. Board height, mounting holes, cover clearance, connector access and antenna keepouts are unknown. Archived project notes also disagree between a 14 mm carrier envelope and approximately 30 mm compartment height; neither is treated as verified.

The R1 concept SVG is illustrative. The current KiCad trial uses Espressif's published ESP32-S3-DevKitC-1 V1.1 and classic ESP32-DevKitC V4 outline references, arranges the boards lengthwise in two rows, and reserves a 71 × 10.5 mm lower band for placeholder TUSS/AFE and power blocks. Generic USB shapes fit in the trial, but exact board revisions, USB housings, antenna keepouts, enclosure clearance and the actual hull opening are not verified. See the [fit trial README](combined_fit_trial/README.md) and [SVG](combined_fit_trial/flytec_combined_fit_trial.svg).

## Electrical architecture

- Boat DevKitC-1 remains the Boat processor. Sonar DevKitC V4 remains an independent processor; the combined PCB is a shared carrier, not a single-CPU design.
- TUSS4470 receive/drive circuitry, probe connector, decoupling and pulse-current loop stay together in the AFE section. Keep the high-current burst return local to TUSS and separated from both MCU/RF returns.
- Boat GPIO47 on the S3 is a 1.8 V-domain candidate per the selected N32R16V variant. Do not route it directly to the Sonar ESP32's 3.3 V GPIO17/GPIO33. Route the command/wake return through a fixed-direction dual-supply translator or select a separately audited Boat pin; translator choice, default state, and power sequencing need schematic review.
- Sonar-to-Boat TX at candidate GPIO22 to Boat candidate GPIO21 is the separate candidate 3.3 V TTL data leg at 115200-8N1. Keep it DNI until the physical header mapping and levels are verified.
- J3 is Flytec's internal Boat↔Sonar UART/wake harness, not the Lucky probe interface. No RS-232 line driver or RS-485 differential transceiver is included because no such Lucky monitor/probe output is documented.
- Lucky D+T water-temperature input is kept as an isolated, uncommitted/DNI interface. Current documents do not establish that its cable carries a digital bus or specify a protocol. The existing normalized temperature packet is only the downstream software transport.
- Provide separated logic and TUSS supply domains, default-off AFE power control, test points, removable USB/power isolation, and edge connectors only after current, fuse, cable and connector requirements are known.
- Combined reference designators, exact socket footprints, board stack-up, trace widths, drill pattern and edge connector locations are not yet assigned.

## Lights auxiliary output — candidate 2026-12-04

Owner suggested putting light control on the Sonar ESP32. Candidate GPIO4 is unassigned in the current source, output/RTC capable on classic ESP32, and not a boot strap; actual clone pin/header availability and reset behavior require review. Reference: [Espressif GPIO guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/gpio.html).

- GPIO4 is a 3.3 V logic enable only, not a lamp power supply. Use a separate correctly rated default-off load switch or MOSFET stage, external default-off bias, appropriate supply/fuse and independent load return away from the echo analog path. Determine lamp type, voltage, current, common/isolated wiring and inrush from actual original lights first. Keep driver and connector DNI until review.
- No changes to Boat GPIO or MCP23017 port registers. Existing motor/release adapters own whole port latches; do not share them with lights.
- Proposed operation: independent AFE and light states; keep Sonar MCU awake with AFE off while lights are on. Deep sleep only when both are off, after correlated reply. Wake via existing audited Boat-to-Sonar path without enabling AFE automatically. No GPIO-hold or persistent ON behavior assumed; cold reset defaults off. Determine safe illumination behavior on RF loss/RTH before activating.
- Proposed transport: authenticated primary Remote→Boat explicit desired ON/OFF; Boat→Sonar UART distinct light request/result with correlated ID and state, bounded timeout, duplicate-safe behavior, no motor or release effects. Do not overload the Sonar power command. Distinguish queued, applied and unknown; an ACK does not prove emitted light. STOP/RTH processing must not wait on auxiliary UART or wake. Pin is compile-checked only; no live command, driver, runtime, electrical approval or fabrication.

### Two-LED switching module candidate — 2026-12-04

DFRobot Gravity DFR0457 is the preferred *candidate* for switching both lamps together: vendor lists 5–36 V load supply, 3.3–10 V logic and 44 × 32 mm dimensions. Farnell BG order 2946078 listed €3.36 ex VAT, 151 in stock when reviewed on 2026-12-04; verify before ordering. [Manufacturer specification](https://wiki.dfrobot.com/dfr0457/) · [Farnell](https://bg.farnell.com/dfrobot/dfr0457/mosfet-power-controller/dp/2946078). The published 20 A maximum is not an assembled thermal approval; no high-current operation intended.

Use one module only if both lamps share compatible voltage and simultaneous ON/OFF. GPIO4 connects only to logic input with appropriate default-off bias; connect logic supply/ground according to actual module pinout, verify 3.3 V high threshold and no backfeed. Fused load supply chosen from measured lamp requirements, not assumed 12 V. 3S pack is up to 12.6 V. Voltage-rated lamps may be wired as parallel load branches if rated for the supply; bare LEDs require separate calculated current limiters or constant-current drivers per branch. No bare LED directly on pack. Route load return outside the AFE analog ground loop; verify switching noise, boot/sleep output and fuse/current ratings. External module can sit beside the carrier, avoiding a forced 44 × 32 mm footprint inside the trial envelope. Actual lamp voltage/current and polarity unknown; keep DNI until measured. No manufacturing approval.

Manufacturer V1.0 [schematic](https://dfimg.dfrobot.com/wiki/17549/DFR0457_mosfet-power-control-module_schematics_V1.0.pdf) reviewed: optocoupler input driven from P1 signal relative to P1 GND, high-side MOSFET with gate pull-up and 12 V gate clamp. P1-1 is signal, P1-2 labelled VCC is unconnected in that drawing, P1-3 logic ground. P2-1 VIN, P2-2 load ground, P2-3 switched positive VOUT. Verify actual PCB revision and terminal markings before wiring. Do not rely on the module for system galvanic isolation: both domains are supplied from the same boat battery architecture. GPIO4→P1 signal with external default-off pull-down candidate; P1 GND→Sonar logic ground. Load rail→fuse→P2 VIN; P2 VOUT→both compatible lamp positives; each lamp return→P2 GND, with appropriate per-branch limiting if bare LEDs. No arbitrary fuse or resistance value without measuring the loads. Keep logic VCC connection as documented for actual revision, not inferred from wire color. High-side switching may suit original common-ground lamps, but verify there is no unintended shared return or other power path.

## What software simulation can validate

The LTspice behavioral model in [`simulation/`](simulation/README.md) verifies a candidate active-low wake pulse, boot-settle delay, UART start-bit width and idealized logic-level translation. Firmware host simulation can validate protocol, state machines, telemetry freshness and synthetic readings. Neither simulation can establish physical board fit, real translator behavior, sonar acquisition, sonar temperature, RF performance, thermal behavior, power integrity or actuator safety.

## KiCad nominal fit trial — 2026-12-02 (historical generic geometry)

Installed KiCad 10.0.8 and created a [mechanical fit-check project](combined_fit_trial/README.md). The first generic 77 × 79 mm model used a guessed 54.4 × 27.9 mm Sonar body and incorrect USB edge orientation. Those historical geometry results are superseded by the reference-dimension model below.

The model has no production electrical footprints, real schematic nets, detailed USB connector shapes, 3D module models, antenna copper keepouts, or enclosure cutouts; its zero-violation DRC does not cover those omissions. Treat the fit as a useful software geometry preview only. See [the generated KiCad SVG preview](combined_fit_trial/flytec_combined_fit_trial.svg).

## ESP32-DevKitC V4 reference geometry update — 2026-12-05

The owner linked the official ESP32-DevKitC guide and confirmed the 4 MB, 38-pin board. Espressif's guide lists the 4 MB ESP32-DevKitC-32E and -32UE variants, and its dimensions drawing specifies a 48.26 × 27.94 mm board with 25.40 mm header-row spacing and 2.54 mm pitch. The official ESP32-S3-DevKitC-1 V1.1 drawing specifies 62.74 × 25.40 mm, 22.86 mm row spacing (derived from 1.27 mm edge offsets), and 2.54 mm pitch. The model now uses both published board outlines and places the USB projections at opposite ends. Exact purchased-board revision, Sonar antenna variant, USB housings and genuine-vs-clone status remain unverified. [Classic ESP32 guide and variants](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html) · [classic dimensions](https://dl.espressif.com/dl/schematics/esp32_devkitc_v4_dimensions.pdf) · [ESP32-S3-DevKitC-1 V1.1 dimensions](https://dl.espressif.com/dl/schematics/PCB_ESP32-S3-DevKitC-1_V1.1_20220429.pdf).

KiCad 10.0.8 geometry checks pass in the 77 × 79 mm trial: 2.43 mm between module courtyards, 1.83 mm from the Sonar courtyard to the AFE reserve, and 0.93/8.17 mm USB projection margins to the carrier edges. DRC reports zero violations, unconnected pads, and footprint errors. This verifies only modeled rectangles and unnetted placeholders, not actual connector access, antenna clearance, enclosure fit, or fabrication readiness. The current model and limitations are documented in the [fit trial README](combined_fit_trial/README.md).

## Next design steps

1. Confirm whether the owner's 4 MB board is ESP32-DevKitC-32E, -32UE, or a clone, including antenna position; import variant-specific connector/PCB CAD.
2. Capture the integrated schematic from the TUSS4470 TI reference and audited controller pin map. Use globally unique reference designators and the correct 1.8↔3.3 V Boat/Sonar logic interface.
3. Perform ERC, footprints, 3D clearance and DRC against the 77 × 79 mm trial outline. The result only proves the modeled geometry; it cannot prove the hull opening.
4. If the modeled assembly does not leave adequate AFE, connector and antenna clearance, enlarge the PCB or move the DevKit modules; do not compress unsafe RF or pulse-current spacing to satisfy the old envelope.
5. Keep software-only commissioning profiles clearly labelled. Do not make a synthetic sonar or temperature reading appear live, and keep unverified power outputs fail-safe.

## References

- [ESP32-S3-DevKitC-1 v1.1 user guide and official dimensions source](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)
- [ESP32-DevKitC V4 user guide and official dimensions files](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html)
- [TI TUSS4470 datasheet](https://www.ti.com/lit/ds/symlink/tuss4470.pdf)
- [Lucky D+T digital temperature interface status](../LUCKY_DT_DIGITAL_TEMPERATURE_R1.md)
- [Combined carrier trial-fit preview](BOAT_SONAR_COMBINED_SHIELD_PREVIEW_R1.svg)

# Sonar ESP32 carrier / Open Echo shield adapter R1

**Status:** schematic-stage interface proposal, not fabrication-ready. This is the missing third controller carrier in the Boat / Remote / Sonar electronics set.

## What this board is

The sonar acquisition hardware is a two-board assembly:

1. The user's 4 MB, 40-pin classic ESP32 DevKitC V4, hosted by a custom low-voltage socket carrier.
2. The existing Open Echo TUSS4470 Shield 002, connected to that carrier through a keyed signal harness.

The Open Echo shield is an Arduino UNO-form-factor board and does not plug directly into the ESP32 DevKitC. The custom carrier adapts the candidate ESP32 GPIO/SPI/ADC/UART signals to a harness; it does **not** copy or replace the TUSS4470, transducer driver, or Open Echo circuit. Do not infer the shield-side connector order from this logical netlist.

## Proposed connector groups

| Ref | Purpose | Candidate signals | Default |
|---|---|---|---|
| P1/P2 | Matching sockets for the exact ESP32 DevKitC V4 | All signal paths terminate at current `Sonar/src/sonar_pin_map.h` candidates | Socket count, pitch, spacing, board outline and pin-1 must be measured |
| J1 | Open Echo shield signal harness | TUSS4470 CS/SPI, IO1/IO2, OUT3/OUT4, VOUT ADC and GND | All signal links DNI until shield revision, connector map, voltage levels and SPI timing are checked |
| J2 | Lucky D+T temperature sensor input | GND and GPIO35 ADC candidate through an unstuffed analog-conditioning area | DNI; sensor element, cable conductors, bias and transfer curve remain unknown |
| J3 | Boat serial link | Sonar GPIO22 TX → Boat GPIO21 RX; optional Boat GPIO47 TX → Sonar GPIO17 RX; GND | DNI pending both controller pin and voltage sign-off |
| J4 / JP_PWR | Optional DevKit 5 V feed and removable isolation link | External regulated 5 V to DevKit 5 V | Remove the link whenever USB powers the DevKit; current source path and fuse remain TBD |

The exact pin candidates and endpoint notes are in [`SONAR_ADAPTER_NETLIST_R1.csv`](SONAR_ADAPTER_NETLIST_R1.csv). The adapter should provide replaceable series/DNI footprints for GPIO signals and selectable, initially unstuffed attenuation/filter footprints for VOUT and temperature ADC paths. Component values are deliberately not selected until measurements are available.

## Power and layout boundaries

- The Open Echo shield's transducer-driver supply stays on its documented shield input and remains physically separate from the ESP32 carrier. Do not route that high-voltage/high-current path across the adapter PCB.
- Do not power the shield logic from the DevKit 3V3 output until the exact Open Echo revision's rail and load are confirmed. Keep the two boards' logic-ground connection as a measured, reviewed harness net.
- Keep VOUT and temperature analog paths short and away from SPI edges and the transducer-driver return. Add probe points at the shield-side signal and ESP32 ADC-side conditioning node.
- Keep the USB connector and reset/boot buttons accessible. Verify the exact 40-pin DevKit board geometry before making socket footprints.
- Keep all GPIO/SPI/UART paths unpopulated or open by DNI links until the physical pin audit is signed; software's compile-time candidate map is not hardware approval.

## Commissioning gates

1. Inspect and record the actual DevKitC V4 and Open Echo Shield 002 revisions, connector views, pin 1, signal references and transducer supply path.
2. With the transducer driver unpowered, measure shield logic and analog output levels during reset, idle and capture. Confirm the TUSS4470 SPI clock never exceeds 500 kHz.
3. Measure the temperature conductor interface independently; do not attach it to GPIO35 until a safe bias/conditioning circuit and calibration are known.
4. Verify the one-way UART first with current-limited supplies and common signal ground. Add the return path only after the Boat command/wake interface is signed.
5. Capture real ADC samples and check timing, clipping, channel identity, overflow and transducer noise before enabling acquisition.
6. Capture the schematic in KiCad, run ERC, create measured footprints/outline, run DRC, and only then release fabrication data.

## References

- [Sonar coprocessor firmware pin map](../../Sonar/src/sonar_pin_map.h)
- [Sonar target and hardware gates](../../Sonar/README.md)
- [ESP32 DevKitC V4 recommendation and candidate map](../../Boat/docs/BOAT_ESP32_SONAR_COPROCESSOR_RECOMMENDATION_R2.md)
- [Open Echo Shield 002 guide](https://github.com/Neumi/open_echo/blob/main/TUSS4470_shield_002/README.md)
- [TUSS4470 datasheet](https://www.ti.com/lit/ds/symlink/tuss4470.pdf)

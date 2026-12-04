# Boat, Remote and Sonar Carrier PCB Requirements R1

**Status:** architecture requirements only. This is not a schematic, released PCB, fabrication package, or authorization to energize actuators. The Boat motor bridge and all solenoid/release driver hardware are explicitly outside both carrier boards.

**Current design draft:** the pin-level carrier schedules are in [`PCB_DESIGN/FLYTEC_CARRIER_SHIELDS_DESIGN_R1.md`](PCB_DESIGN/FLYTEC_CARRIER_SHIELDS_DESIGN_R1.md). The [current three-board preview](PCB_DESIGN/BOAT_REMOTE_SONAR_SHIELDS_PREVIEW_R3.svg) shows the integrated ESP32/TUSS4470 Sonar shield; the separate Open Echo board has been dropped. The designs remain schematic-stage until physical sign-off.

## Scope and separation

Design three separate low-voltage carrier/interface boards:

1. **Boat module carrier:** mates to the selected ESP32-S3 DevKitC-1 and provides keyed interfaces for the reviewed sensor, GNSS, radio, expander and coprocessor modules.
2. **Remote module carrier:** connects to the Waveshare ESP32-S3-Touch-LCD-4.3 Standard board through documented board resources and provides keyed interfaces for its radio bridges, joystick ADC, button expanders and power distribution.
3. **Integrated Sonar shield:** hosts the user's 4 MB, 40-pin classic ESP32 DevKitC V4 alongside the custom TUSS4470 AFE/driver, receive conditioning, transducer interface, temperature-input footprints, and Boat UART. It replaces the Open Echo shield in the current design; use the TI TUSS4470 reference design as the circuit baseline.

None of these carriers carries motor current, solenoid current, a motor bridge, or a release/solenoid driver. The Boat and Remote carriers may expose only the existing low-voltage logical request and status signals required by firmware. Any actuator power stage and its independent safety cutoff remain a separately engineered assembly.

## Boat carrier boundaries

- Controller baseline: ESP32-S3 DevKitC-1 with N32R16V module. Confirm the purchased DevKit revision and header orientation against its schematic before footprint release.
- Preserve the canonical assignments in `Boat/source/boat_pin_assignments.h`; do not treat reserved GPIO1, GPIO2, GPIO41 or GPIO42 as spare pins.
- Candidate connectors: GNSS UART, GY-91/BMP280 I²C, INA231 I²C, MCP23017 I²C, nRF24 SPI/control, E22 UART/control and a separately keyed Sonar coprocessor UART.
- Boat GPIO21 RX and GPIO47 TX are still unsigned sonar-coprocessor candidates. Keep the corresponding carrier signals marked **DNP / NOT ROUTED** until the pin and voltage audit is signed. Do not silently route Open Echo analog/control pins: its direct GPIO map is unassigned.
- The MDD20A/EKM014 driver wiring, output connectors and their power rails are excluded. The carrier must not provide a path that can source motor or solenoid current.
- Separate quiet sensor/ADC return paths from radio burst currents; use one reviewed low-voltage ground reference, local decoupling and a documented power-entry fuse/connector selected from measured loads.

## Remote carrier boundaries

- Controller/display baseline: Waveshare ESP32-S3-Touch-LCD-4.3 Standard, SKU 25948. Keep it removable and do not duplicate its processor or RGB display circuitry.
- Preserve the board-owned RGB panel, touch, TF, USB, RS485/CAN, CH422G and I²C resources in `Remote/source/remote_pin_assignments.h`.
- Use keyed low-voltage connectors for nRF bridge/module, E22 UART bridge/module, ADS1115 joystick inputs, button expanders, and the verified regulated system input.
- Support the current 12-key panel proposal: four left utility inputs plus seven right-bank inputs on MCP23017 0x20, with OK on the separate MCP23017 0x21 GPA4 input. Keep unpopulated 0x20 pins as reserves; Lights candidate belongs to the Sonar coprocessor GPIO4 via a separate default-off driver; do not allocate a Boat expander bit or enable the Remote command until reviewed. Slow/Fast is a local joystick-profile candidate and adds no Boat output or carrier pin.
- Carry both joystick X/Y pairs through the ADS1115 0x4A input path; no extra native ESP32 GPIO is required for stick navigation. Touch remains the alternate menu control. Software must arbitrate left-stick menu focus against boat motion and require neutral on exit.
- Size a single keyed battery input for the selected one-piece 1S4P pack only after the actual pack, protection and charge design are measured. Keep all four cells in one removable bay; no cell modules distributed through the grips.
- No direct Remote GPIO is currently assigned to sonar or a piezo buzzer. Do not add a GPIO connector for either until an actual free pin, startup state and electrical interface have been reviewed.
- Do not parallel the carrier charger with the Waveshare battery charger. Battery chemistry, cell count, protection, charging, board input path and radio peak-current headroom need one reviewed power architecture before component selection.
- Keep both external radio feeds and the Waveshare PCB Wi-Fi antenna clear of battery metal, switching converter inductors, joystick wiring and the operator's hand.

## Requirements common to all three boards

- Each connector shall have a unique reference, pin-1 marking, explicit mating view, voltage domain, direction and keyed family. Different voltage domains must not use interchangeable connectors.
- Add labeled test points for ground, each regulated rail, reset/enable, and reviewed serial/I²C signals. Add accessible programming/debug access without taking over board-owned runtime pins.
- Specify connector current ratings, wire gauge, fuse/protection, regulator margins, local decoupling and reverse-polarity/ESD needs from actual modules and measured load data.
- Define safe power-up defaults with external pull resistors where a floating signal could enable a radio, release, bridge or high-energy subsystem.
- Place radio connectors near antenna exits; keep antenna feed and RF keep-out dimensions tied to the exact selected radio and enclosure geometry.
- Include mounting-hole coordinates and maximum component height in the mechanical drawing. Do not infer either from conceptual renders.
- Publish schematic PDF, source CAD, BOM with exact part numbers, connector crosswalk, board outline, stack-up, assembly drawing and ERC/DRC reports together as one revision.

## Release gates

1. Freeze exact controller, breakout, radio, sensor and connector part/revision list.
2. Sign the current GPIO and voltage audit; resolve sonar UART pins and leave unapproved sonar shield nets unconnected.
3. Measure peak and steady loads and approve power/ground domains for each board.
4. Confirm enclosure board outline, mounting pattern, connector access, antenna clearance, battery restraint and assembly sequence in CAD.
5. Review schematic/ERC before layout, then DRC, fabricated-board inspection, current-limited power-up and module-by-module commissioning.
6. Keep motor/solenoid power-stage design outside these carrier PCBs and maintain the existing actuator inhibit until its separate physical acceptance is complete.

## Source-of-truth references

- [Boat pin assignments](../Boat/source/boat_pin_assignments.h)
- [Boat firmware GPIO audit R31](../Boat/docs/BOAT_R31_ACTUAL_FIRMWARE_GPIO_AUDIT.md)
- [Remote pin assignments](../Remote/source/remote_pin_assignments.h)
- [Remote carrier connection plan](../Remote/docs/CARRIER_PCB_CONNECTION_PLAN_VER004.md)
- [Integrated Flytec Sonar shield design](PCB_DESIGN/FLYTEC_SONAR_SHIELD_DESIGN_R1.md)
- [Combined Boat, Remote and integrated Sonar shield preview](PCB_DESIGN/BOAT_REMOTE_SONAR_SHIELDS_PREVIEW_R3.svg)
- [Combined signal schematic](./BOAT_REMOTE_CONNECTION_SCHEMATIC_R30H.md)
- [Remote preliminary power architecture](../Remote/New_Handheld_Remote/ELECTRICAL/REMOTE_POWER_ARCHITECTURE_PRELIM_R6_3.md)


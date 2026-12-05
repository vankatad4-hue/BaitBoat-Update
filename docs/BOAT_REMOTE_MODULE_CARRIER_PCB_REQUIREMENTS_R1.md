# Boat + Sonar and Remote Carrier PCB Requirements R1

**Status:** architecture requirements only. This is not a schematic, released PCB, fabrication package, or authorization to energize actuators. The Boat motor bridge and all solenoid/release driver hardware are explicitly outside both carrier boards.

**Current design draft:** use the [combined Boat + Sonar carrier concept](PCB_DESIGN/FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md), its [two-controller fit trial](PCB_DESIGN/combined_fit_trial/README.md), and the [KiCad geometry preview](PCB_DESIGN/combined_fit_trial/flytec_combined_fit_trial.svg), plus the separate Remote carrier plans linked below. The older three-board preview is historical and does not represent the current board count. The current artifacts remain schematic-stage concepts, not fabrication designs.

## Scope and separation

Design two low-voltage carrier/interface boards:

1. **Combined Boat + Sonar carrier:** one PCB holds the Boat ESP32-S3 DevKitC-1 interface and the independent classic ESP32 Sonar coprocessor with the custom TUSS4470 AFE/driver, receive-conditioning footprints, transducer interface, DNI temperature input, and internal Boat UART/wake interface. The MCUs remain separate processors. This replaces the earlier separate Boat carrier plus Sonar shield topology.
2. **Remote carrier:** connects to the Waveshare ESP32-S3-Touch-LCD-4.3 Standard board through documented board resources and provides keyed interfaces for its radio bridges, joystick ADC, button expanders and power distribution.

Neither carrier carries motor current, solenoid current, a motor bridge, or a release/solenoid driver. Any actuator power stage and its independent safety cutoff remain a separately engineered assembly.

## Combined Boat + Sonar carrier boundaries

- Boat controller baseline: ESP32-S3 DevKitC-1 with N32R16V module. Sonar controller baseline: owner-confirmed 4 MB classic ESP32 board with 38 header pins (19 per row). Use Espressif's published ESP32-DevKitC V4 dimensions as the mechanical reference; exact board variant (ESP32-DevKitC-32E vs -32UE), antenna, and genuine-vs-clone status remain unverified, so keep its detailed socket/USB cutout provisional.
- Preserve the canonical assignments in `Boat/source/boat_pin_assignments.h`; do not treat reserved GPIO1, GPIO2, GPIO41 or GPIO42 as spare pins.
- Candidate external connectors: GNSS UART, GY-91/BMP280 I²C, INA231 I²C, MCP23017 I²C, nRF24 SPI/control, E22 UART/control, transducer connector, and separately keyed Sonar power/test interfaces. The Boat↔Sonar UART is an internal inter-controller path on this combined PCB, not a connector to a separate shield.
- Boat GPIO21 RX and GPIO47 TX, Sonar GPIO22 TX/GPIO17 RX/GPIO33 RTC wake, and candidate level translator remain unsigned. GPIO47 on the selected N32R16V is a 1.8 V domain; never connect it directly to the Sonar ESP32 3.3 V domain. Keep UART/wake series links DNP until pin, translator, default-state, and voltage audits are signed. The old Open Echo direct GPIO map is not used.
- The MDD20A/EKM014 driver wiring, output connectors and their power rails are excluded. The carrier must not provide a path that can source motor or solenoid current.
- Separate quiet sensor/ADC return paths from radio burst currents; use one reviewed low-voltage ground reference, local decoupling and a documented power-entry fuse/connector selected from measured loads.


## Sonar AFE and probe boundaries

- Place the classic ESP32 socket rows and the TUSS4470 receive/drive section on the same carrier while keeping their supply and return domains deliberately separated. Preserve the AFE burst-current loop locally around the TUSS4470 and transducer connector.
- Treat the TI TUSS4470 reference circuit as a starting point only. Component values, transducer drive topology, VOUT conditioning, ADC input range, thermal layout, supply voltage/current, and probe connector remain unselected until the exact transducer and electrical envelope are documented.
- Keep Lucky D+T temperature conductors and conditioning as an isolated DNI input. Do not assign digital, RS-232, RS-485, or NMEA without exact monitor/probe documentation.
- Sonar GPIO4 is only a candidate 3.3 V logic enable for a separately rated default-off lamp driver. Do not route lamp current through the MCU/carrier logic supply; keep the driver connector/pads DNI until actual lamp voltage, current, polarity, and fault behavior are known.
- Keep AFE supply switching independent from the ESP32 logic supply. The AFE switch, pulldown, and external power input remain candidate circuitry until the TUSS power design and transducer requirements are reviewed.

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

## Requirements common to both carriers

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
- [Combined Boat + Sonar shield design](PCB_DESIGN/FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md)
- [Combined Boat + Sonar fit-trial model](PCB_DESIGN/combined_fit_trial/README.md)
- [Illustrative combined Boat + Sonar concept preview](PCB_DESIGN/BOAT_SONAR_COMBINED_SHIELD_PREVIEW_R1.svg)
- [KiCad trial geometry preview](PCB_DESIGN/combined_fit_trial/flytec_combined_fit_trial.svg)
- [Remote carrier concept preview](../Remote/New_Handheld_Remote/CONCEPT/REMOTE_CARRIER_CONCEPT_R2.svg)
- [Combined signal schematic](./BOAT_REMOTE_CONNECTION_SCHEMATIC_R30H.md)
- [Remote preliminary power architecture](../Remote/New_Handheld_Remote/ELECTRICAL/REMOTE_POWER_ARCHITECTURE_PRELIM_R6_3.md)


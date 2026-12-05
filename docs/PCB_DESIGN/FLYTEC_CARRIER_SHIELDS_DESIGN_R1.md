# Flytec Boat, Remote and Sonar Carrier Shields — Design R1

**Status:** superseded architecture draft. The current owner request is one combined Boat + Sonar shield and a separate Remote shield. See [combined Boat/Sonar shield R1](FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md), its [concept preview](BOAT_SONAR_COMBINED_SHIELD_PREVIEW_R1.svg), and the [KiCad nominal fit trial](combined_fit_trial/README.md). The trial geometry fits the requested envelope on placeholder outlines but does not validate the exact owner-confirmed 38-pin board outline or hull. This document's separate Boat carrier and Sonar shield descriptions are historical; neither is fabrication-ready. Motor bridges, solenoid/release drivers, and their load connectors remain excluded.

## Design intent

The Boat board is a plug-under carrier for the selected ESP32-S3-DevKitC-1 N32R16V, with removable connectors for the GNSS, sensor bus, primary radio, backup radio, and sonar coprocessor UART. The Remote board is a removable module carrier for the Waveshare ESP32-S3-Touch-LCD-4.3 Standard; it connects through a short four-wire I²C/power harness until the exact PORT1 revision and orientation are physically confirmed. The integrated Sonar shield hosts the owner's 4 MB, 38-pin classic ESP32 board (exact model/revision unresolved) and the custom TUSS4470 AFE/driver circuit on one PCB.

The Boat and Remote carriers distribute low-voltage rails and signals. No board contains a charger, battery-protection circuit, motor bridge, solenoid driver, or external sonar power stage. The Sonar board keeps the TUSS4470 transducer pulse loop local to that PCB; its supply source and ratings remain TBD. Power-converter modules remain separate until their current and thermal requirements are measured.

## Visual previews

- [Combined Boat + Sonar shield R1](FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md) is the current concept; its 77 × 79 mm fit has not been validated in CAD or against the hull.
- [Boat, Remote and integrated Sonar shield preview R3](BOAT_REMOTE_SONAR_SHIELDS_PREVIEW_R3.svg) shows illustrative module/connector placement and the custom ESP32/TUSS4470 board.
- [Remote isometric controller concept R2](../../Remote/New_Handheld_Remote/CONCEPT/REMOTE_ISOMETRIC_CARRIER_CONCEPT_R2.svg) places the dual joysticks at the top, display in the middle, and the 1×4 / 2×4 button banks below their respective sticks.
- [Remote front and internal architecture R2](../../Remote/New_Handheld_Remote/CONCEPT/REMOTE_CARRIER_CONCEPT_R2.svg) shows the revised hand-control placement and the one-piece battery / carrier arrangement.
- [Carrier assembly BOM candidates](CARRIER_ASSEMBLY_BOM_CANDIDATES_R1.csv) lists candidate parts and unresolved selections; prices are intentionally TBD pending exact part numbers and sourcing.
- [Integrated Flytec Sonar shield design](FLYTEC_SONAR_SHIELD_DESIGN_R1.md) and [candidate netlist](SONAR_SHIELD_NETLIST_R1.csv) define the custom TUSS4470 board.
- These drawings are presentation concepts; they do not define board dimensions, component footprints, mounting points, antenna clearance, or 3D-print-ready geometry.

```mermaid
flowchart LR
  subgraph BOAT[Boat carrier — DevKitC-1]
    BCPU[ESP32-S3 DevKitC-1]
    BG[GNSS / GY-91 / INA231 / MCP23017]
    BR[ nRF24 PA/LNA + E22 module ]
    BS[Sonar ESP32 UART — data/control only]
    BCPU --- BG
    BCPU --- BR
    BCPU --- BS
  end
  subgraph REMOTE[Remote carrier — Waveshare 4.3 Standard]
    RCPU[Waveshare ESP32-S3 + display]
    RIO[MCP23017 buttons + CE/OK]
    RA[ADS1115 joysticks]
    RR[SC18IS606 → nRF24; SC16IS750 → E22]
    RCPU ---|4-wire I²C harness| RIO
    RCPU ---|4-wire I²C harness| RA
    RCPU ---|4-wire I²C harness| RR
  end
  subgraph SONAR[Integrated Sonar shield — classic ESP32 DevKitC V4]
    SCPU[ESP32 DevKitC V4 4 MB]
    SA[Custom onboard TUSS4470 AFE / driver]
    ST[ADC conditioning: DNI]
    SCPU ---|candidate SPI / GPIO traces| SA
    SCPU ---|VOUT / temp ADC, DNI| ST
  end
  BR <-. primary / backup radio .-> RR
  SA ---|transducer supply stays on shield| TRANSDUCER[Lucky D+T transducer]
```

## Boat carrier

### Board-level connection plan

| Ref | Interface | Carrier connection | Power / notes |
|---|---|---|---|
| P1/P2 | ESP32-S3 DevKitC-1 headers J1/J3 | Two 22-pin through-hole sockets; route only the project nets listed in `BOAT_CARRIER_NETLIST_R1.csv` | Exact board revision, row spacing, pin 1, keep-outs and USB access must be checked against the selected N32R16V board before footprint release. All unlisted GPIOs remain unconnected. |
| J2 | M100 PRO | VCC_5V, GND, ESP_TX/GPIO4→module RX, ESP_RX/GPIO5←module TX, I²C_SCL/GPIO7, I²C_SDA/GPIO8 | Module cable order and all signal highs must be measured; do not assume a 5 V powered module has 3.3 V outputs. |
| J3 | GY-91 | 3V3_SENSOR, GND, SCL/GPIO7, SDA/GPIO8 | No added pull-ups by default. Keep the BMP280 temperature distinct from water temperature. |
| J4 | INA231 module | 3V3_SENSOR, GND, SCL/GPIO7, SDA/GPIO8 | Address 0x40 candidate; sense high-current bus only through its reviewed module. No motor current trace on this carrier. |
| J5 | MCP23017 module | 3V3_SENSOR, GND, SCL/GPIO7, SDA/GPIO8 | Address 0x27 candidate. Carrier exposes only the low-voltage module connector; no MDD20A/EKM014 connector is fitted. |
| J6 | nRF24L01+ PA/LNA | 3V3_RF, GND_RF, SCK/GPIO12, MOSI/GPIO11, MISO/GPIO13, CSN/GPIO9, CE/GPIO10 | IRQ is not connected; current driver polls. Dedicated regulated RF supply and local module decoupling. Antenna and module keep-out at board edge. |
| J7 | E22-900T22S | 5V_E22, GND, UART_TX/GPIO17→RXD, UART_RX/GPIO18←TXD, NRST/GPIO6, AUX/GPIO14, M0/GPIO15, M1/GPIO16 | Check exact suffix, pad mapping, VCC and 3.3 V logic levels. Use a breakout/module carrier, not an unverified bare-module footprint. |
| J8 | Sonar coprocessor UART | GND, SONAR_TX→Boat RX/GPIO21, SONAR_RX←Boat TX/GPIO47 | Both candidate pins remain unsigned. Add 0 Ω DNI links in series with each signal so either direction stays physically open until signed. Do not power the Sonar ESP32 or TUSS driver from this connector. |
| J9–J11 | Regulated rail inputs | 5V_MAIN, 3V3_RF, 3V3_SENSOR, each with adjacent GND and test point | Rails enter from separately selected regulator modules; no regulator outputs are paralleled and no high-current motor/release load rail enters the PCB. Fuse/current rating follows measured module loads. J9→DevKit 5V uses a removable link; remove it whenever USB is powering the DevKit. |

### Boat physical layout

- DevKitC-1 headers sit centrally; maintain clearance for both USB connectors, buttons, module antenna and module-can keep-out.
- J2–J5 sit on the quiet sensor edge. Keep I²C traces short and away from E22/RF feeds and switching-regulator module areas.
- J6 and J7 sit on opposite board edges with antenna clearance. Do not route an RF antenna trace through this carrier; use the module’s specified antenna connector/feed.
- J8 remains DNI by default and has no power pin. The integrated Sonar shield has its own reviewed supply design.
- GPIO39/40 motor PWM and MCP output nets used by actuator software are deliberately not broken out to power connectors. No MDD20A or EKM014 headers, load pads, or copper paths are present.

## Remote carrier

### Board-level connection plan

| Ref | Interface | Carrier connection | Power / notes |
|---|---|---|---|
| J1 | Waveshare host harness | GND, 3V3_LOGIC, SDA/GPIO8, SCL/GPIO9 | Four-wire keyed cable to a verified Waveshare header. Header numbering stays unspecified until exact board revision/orientation is inspected. Do not take nRF PA/LNA current from 3V3_LOGIC. |
| U1 + J4/J5 | MCP23017 buttons, address 0x20 | GPA0–3 = Menu, Calibration, Home, STOP; GPB0–3 = Hopper L/R, Hook L/R; GPB4 = Lights; GPB5 = Speed mode; GPB6 = Back; GPB7 spare | Button harnesses switch inputs to GND; use defined pull-ups and scan/debounce. STOP is a command request, not the boat’s independent safety chain. |
| U2 | MCP23017 radio I/O, address 0x21 | GPA0 = nRF CE, GPA4 = separate OK input; all other bits reserved/DNI | Add a 47 kΩ CE pulldown so CE defaults inactive. OK is active-low with pull-up. No arbitrary GPIO allocation. |
| U3 + J2/J3 | ADS1115 joystick ADC, address 0x4A | AIN0 left X, AIN1 left Y, AIN2 right X, AIN3 right Y | Two five-wire joystick connectors: 3V3_LOGIC, GND, X, Y, switch NC. Add series/input filter footprints; final values follow measured stick output and ADC source impedance. |
| J6 | SC18IS606-EVB nRF SPI bridge module | I²C host side; bridge SPI to nRF module; EVB SS0→nRF CSN; U2 GPA0→nRF CE | Use the selected ready-made bridge module, not a bare IC footprint in R1. nRF PA/LNA uses separate 3V3_RF feed with local 100 nF + 10–47 µF footprints. Keep RF module at antenna edge and away from battery/converter. |
| J7 | SC16IS750 E22 UART bridge module | I²C host side; bridge UART to E22; bridge GPIO0–3→M0/M1/AUX/NRST | Use the selected bridge breakout/module. E22 VCC comes from a separate 5V_E22 input/module. Confirm exact bridge clock and E22 levels before stuffing. |
| J4 | Left 1×4 switch harness | GND, Menu, Calibration, Home, STOP | Four normally-open contacts to GND; connector pin 1 and switch wiring labeled. |
| J5 | Right 2×4 switch harness | GND, Hopper_L, Hopper_R, Hook_L, Hook_R, Lights, Speed, Back, OK | Eight positions: OK uses U2 GPA4; remaining seven use U1 GPB0–GPB6. Lights and Speed are UI commands only until Boat-side functions are reviewed. |
| J8 | One-piece 1S4P power-module input | GND, SYS_5V, 3V3_RF, 5V_E22, optional PGOOD | Input comes from a separately validated protected-pack/charging/regulator assembly. No charger or cell-parallel circuitry on this carrier; do not connect raw pack until the upstream power design and Waveshare input path are signed. |
| J9 | Piezo/status expansion | DNP / no MCU signal assigned | Leave unpopulated. No free Remote GPIO is approved for the buzzer. A future carrier revision may use a transistor driver once GPIO, current and startup state are audited. |
| J10 | Expansion | DNP / no GPIO or power assigned | Keep connector footprint unpopulated until a reviewed low-voltage interface is defined. |

### Remote physical layout

- The Waveshare board remains removable and connects by J1; the carrier does not duplicate RGB LCD, touch, TF, USB, CH422G, RS485/CAN, or ESP32 circuitry.
- Place J4 and J5 at opposite enclosure edges facing their button harnesses. Put joystick connectors near their physical stick locations and away from E22/nRF antenna feeds.
- Place the nRF module and antenna exit near one shoulder; the E22 module and antenna exit near the opposite shoulder. Keep antenna feed zones clear of the one-piece battery bay and switching converters.
- Keep U1–U3 and the J6/J7 bridge-module sockets around the shared I²C trunk; do not add another I²C pull-up set until the existing Waveshare pull-ups are measured.
- J8 is an interconnect from the separately validated power module, not a cell or charger footprint. The 1S4P pack remains one physical assembly in its single bay.
- The STOP input remains a Remote software command. It does not replace Boat-side STOP interlocks, watchdog, or actuator inhibit.

## Sonar ESP32 interface carrier

The Open Echo board proposal is discarded. The Sonar PCB is now one integrated custom shield: the ESP32 DevKitC sockets, TI-reference-based TUSS4470 AFE/driver, default-off switched AFE supply, deep-sleep wake/command interface, analog conditioning footprints, transducer interface, temperature input, and Boat UART connector are on the same PCB. No separate Open Echo board is in the current assembly.

| Ref | Interface | Carrier connection | Power / notes |
|---|---|---|---|
| P1/P2 | ESP32 DevKitC V4 | Matching sockets for exact user's 40-pin board | Confirm pin count, pitch, spacing, keep-outs and pin-1 before footprint release. |
| U1 | TUSS4470 | TI-reference-based AFE, receiver, integrated H-bridge and SPI interface | Component values follow TI design guidance but must be recalculated for the verified Lucky transducer; max SPI bit rate is 500 kHz. Maintain the datasheet VPWR/VDRV relationship, including VPWR > VDRV + 0.3 V when externally supplied. |
| J1 | Transducer | Differential OUTA/OUTB connection | Connector/current/drive mode TBD from the actual probe; keep pulse-current loop local. |
| J2 | Lucky D+T temperature input | GPIO35 ADC candidate through a DNI conditioner | Probe conductor, electrical type, bias and transfer curve remain unknown. |
| J3 | Boat serial / wake link | GND, Sonar GPIO22 TX to Boat GPIO21 RX, Boat GPIO47 TX to Sonar GPIO17 UART RX and GPIO33 RTC wake input | Candidate 115200-8N1 command path; active-low wake pulse on the shared command line before UART commands. Keep links DNI until timing, pin levels and reset states are audited. |
| J4 | AFE main input | External supply to default-off high-side gate U4; switched output feeds TUSS VPWR and the local 3V3 regulator | Input voltage, current, switch device, fuse, transient protection and ground topology TBD; no transducer supply value is assumed. |
| J5 / JP_PWR | Optional ESP32 DevKit 5V input | Regulated 5V through removable isolation link | Remove when USB powers the DevKit; prevent source contention. |
| U4 / R_AFE_EN_PD | AFE power gate | GPIO16 through level-safe enable; hardware pulldown defaults gate off | Candidate only. Select an input-rated switch and confirm leakage, discharge, thermal/current rating and startup sequencing. |

See `FLYTEC_SONAR_SHIELD_DESIGN_R1.md` for the integrated blocks, reference design, power constraints and release gates. VOUT and temperature ADC conditioning footprints default DNI. The standalone Sonar firmware remains disarmed and its compile-time GPIO candidates do not approve physical wiring.

## Shared design rules

- Three separate designs. Start with 4-layer FR-4, 1.6 mm, 1 oz copper and a continuous inner ground plane; only increase copper after measured current and fab capabilities are known.
- Use keyed locking connectors with clear pin-1 marks and non-interchangeable families for power, radio, sensors, buttons and joysticks. Final pitch, manufacturer part, pin numbers and footprint require mechanical review.
- Add test points for each rail, GND, I²C, UART, SPI and reset/enable signals. Add series-resistor/DNI footprints for unsigned interfaces; do not silently make them active by default.
- Keep ADC/sensor returns and analog traces away from radio burst currents and switching converters. Do not route motor or solenoid currents on a carrier. Keep sonar-transmit current local to the Sonar PCB and out of the ESP32 return path.
- No battery charger, BMS, USB-C charge path, high-current rail, or antenna feed geometry is released in R1. These remain separate design packages pending actual module/pack data.
- Do not order PCBs until the exact board revisions, dimensions, connector mating views, harness polarity, rail measurements, component footprints, and enclosure clearances are verified. Run schematic ERC and board DRC on the native CAD before release.

## Source-of-truth and conflict handling

The pin tables in this draft follow the active firmware maps `Boat/source/boat_pin_assignments.h`, `Remote/source/remote_pin_assignments.h`, and `Sonar/src/sonar_pin_map.h`, plus the user's latest one-piece battery and Remote control layout. Older Remote R4/R6 drafts assign direct nRF GPIO6/15, direct SPI, older ADC addresses and a different 16-key layout; those nets are not used here. The canonical Remote map uses the I²C SC18IS606/SC16IS750 bridges. Every board/header map remains a proposal, not wiring approval.

## Release checklist

1. Inspect the exact Boat DevKitC-1 N32R16V, Waveshare 4.3 Standard, and Sonar ESP32 DevKitC V4 revisions; verify mechanical dimensions, pin-1 orientation and board-owned nets.
2. Verify each module’s connector orientation, VCC, peak current and logic voltage; resolve E22 suffix and bridge clocks.
3. Freeze actual regulator modules, protected 1S4P power architecture, connector series/pinout and enclosure dimensions.
4. Capture each schematic in KiCad, run ERC, review all nets, create the PCB layouts, run DRC, and export fabrication/assembly previews.
5. Bench-test one subsystem at a time with current-limited supplies and no actuator connections; record radio, I²C, input, thermal and brownout results.

## References

- [Boat pin map used by the firmware](../../Boat/source/boat_pin_assignments.h)
- [Remote pin map used by the firmware](../../Remote/source/remote_pin_assignments.h)
- [Sonar ESP32 pin map used by firmware](../../Sonar/src/sonar_pin_map.h)
- [Boat module-only pin map and crosswalk](../../Boat/docs/BOAT_R30H_10_PIN_MAP.csv)
- [Remote resource map](../../Remote/docs/REMOTE_R30H_10_PIN_MAP.csv)
- [Espressif DevKitC-1 hardware guide and dimensions source](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/)
- [Waveshare 4.3 Standard board documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3)

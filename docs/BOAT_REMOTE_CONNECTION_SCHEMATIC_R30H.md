# Boat and Remote connection schematic — R30H

**Revision:** 1<br>
**Branch baseline:** `platformio-unified-r30h20`<br>
**Status:** software design reference and preview only. This is not a released harness or permission to energize hardware. No boards, connector orientations, signal levels, or power paths have been physically inspected and signed off.

This document combines the current Boat, Remote, radio, and sonar-coprocessor allocations into one readable connection reference. GPIO names describe firmware candidates. Connector names are omitted unless the current source map explicitly names them because several carrier and header pinouts are not finalized.

## Preview — complete system

```mermaid
flowchart LR
  subgraph REMOTE[Remote — Waveshare ESP32-S3 Touch LCD 4.3 Standard]
    RCPU[ESP32-S3 controller and RGB display]
    RI2C[I2C GPIO8 SDA / GPIO9 SCL]
    RBTN[MCP23017 0x20 buttons]
    RIO[MCP23017 0x21 controls and nRF CE]
    RADC[ADS1115 0x4A joystick axes]
    RNRF[SC18IS606 0x28 → nRF24 SPI]
    RE22[SC16IS750 0x48 → E22 UART and control]
    RBUZZ[Piezo / buzzer driver — GPIO and wiring unassigned]
    RCPU --- RI2C
    RI2C --- RBTN
    RI2C --- RIO
    RI2C --- RADC
    RI2C --- RNRF
    RI2C --- RE22
  end

  subgraph BOAT[Boat — ESP32-S3 DevKitC-1 N32R16V candidate]
    BCPU[ESP32-S3 controller]
    BI2C[I2C GPIO7 SCL / GPIO8 SDA]
    GPS[HGLRC M100 PRO UART GPIO4/5]
    GY[GY-91 MPU9250 0x68 + BMP280 0x76]
    INA[INA231 0x40]
    MCP[MCP23017 0x27 controls]
    BNRF[nRF24 GPIO9–13 SPI + CE10]
    BE22[E22 GPIO17/18 UART + GPIO6/14/15/16]
    BCPU --- BI2C
    BI2C --- GY
    BI2C --- INA
    BI2C --- MCP
    BCPU --- GPS
    BCPU --- BNRF
    BCPU --- BE22
  end

  subgraph SONAR[Sonar-only ESP32-DevKitC V4 candidate]
    SCPU[Classic ESP32 4 MB]
    SHIELD[Integrated custom TUSS4470 AFE / driver]
    SCPU ---|on-board traces: GPIO34 VOUT; GPIO25/26 IO; GPIO27/32 OUT; GPIO21 CS; SPI 18/19/23| SHIELD
  end

  RNRF <-. primary nRF24 link .-> BNRF
  RE22 <-. backup E22 link .-> BE22
  SCPU -. GPIO22 TX → Boat GPIO21 RX; Boat GPIO47 command/wake → Sonar GPIO17 UART RX + GPIO33 RTC wake; common logic GND .-> BCPU
```

Dashed links identify inter-controller links or uncommissioned sonar connections. Every external wire remains subject to board-revision, pin-orientation, voltage, and power checks.

## 1. Boat controller and module connections

Controller candidate: ESP32-S3-DevKitC-1 with N32R16V module. The R20/R23 maps and the canonical header in `Boat/source/boat_pin_assignments.h` define candidate signal ownership; the hardware register records which signals remain unsigned.

| Boat signal / pin | Connect to | Notes and status |
|---|---|---|
| GPIO4 TX / GPIO5 RX | HGLRC M100 PRO RX / TX | UART cross-connect. Connector orientation, baud/output profile, and logic level need physical verification. |
| GPIO7 SCL / GPIO8 SDA | Shared I²C devices | 3.3 V I²C candidate: GY-91, INA231, MCP23017, and M100 compass if the module exposes it on this bus. Scan addresses and check pull-ups before joining buses. |
| GPIO9 CSN, GPIO10 CE; GPIO11 MOSI, GPIO12 SCK, GPIO13 MISO | Boat nRF24L01+ PA/LNA | Explicit SPI mapping in source. GPIO21 is not nRF IRQ; firmware polls the radio. Dedicated, verified 3.3 V radio power and local decoupling are required. |
| GPIO6 NRST, GPIO14 AUX, GPIO15 M0, GPIO16 M1 | E22 control pins | Candidate 3.3 V control signals; check exact E22 suffix and active levels. |
| GPIO17 TX / GPIO18 RX | E22 RXD / TXD | Cross-connect UART. E22 VCC is a separate supply rail; never apply its supply voltage to logic pins. Verify module and carrier levels. |
| I²C `0x68`, `0x76` | GY-91 MPU9250 / BMP280 | Addresses are candidates; BMP280 can strap to `0x77`. The BMP reads atmospheric pressure and board/ambient temperature, not water temperature. |
| I²C `0x40` | INA231 | Selected battery BUS-voltage measurement path; physical commissioning remains locked. |
| I²C `0x27` GPA0–3 / GPB0–1 | EKM014 logical requests / MDD20A DIR1–DIR2 | MCP23017 logical allocation only. `GPA0–3` map to request inputs; `GPB0–1` map to bridge directions. They are not safety feedback or proof of actuator operation. |
| GPIO39 / GPIO40 | MDD20A PWM1 / PWM2 | Candidate PWM pins, runtime gate remains locked. They replace JTAG use on these pins. |
| GPIO21 RX | Sonar coprocessor GPIO22 TX | One-way depth/sonar telemetry candidate. The Boat UART audit is unsigned; native USB CDC owns `Serial` in the isolated compile profile. Header location listed as J3-18 by the candidate R20 map; verify actual board and connector before wiring. |
| GPIO47 TX | Sonar GPIO17 command RX + GPIO33 RTC wake | Candidate shared command/wake line. Use a deliberate active-low wake pulse to GPIO33, then send UART commands to GPIO17 after the ESP32 reboots. Both fanout links and line timing remain DNI pending audit. |
| GPIO1, 2, 41, 42; USB 19/20; console 43/44; memory/strap pins | Reserved | Do not repurpose these in this wiring plan. |

### Boat power and returns

- Treat battery/motor power, regulated controller supply, sensor/I²C supply, radio supply, and sonar transducer-driver supply as separate power domains until the final power schematic and return-current plan are verified.
- Tie low-voltage signal grounds only at the reviewed common reference. Keep motor and transducer transmit return currents out of quiet sensor/ADC paths.
- The sonar ESP32 and Boat UART need a shared logic ground for UART signaling; do not power the sonar transducer or shield from an ESP32 GPIO or 3.3 V pin.
- Exact regulator part numbers, current margins, fuses, connector pin numbers, and wire gauges must be taken from the released power/harness design, not inferred from this signal map.

## 2. Sonar coprocessor and shield connections

Controller candidate: the owner's classic ESP32 board with 4 MB flash and 38 header pins; exact 32E/32UE or clone revision and antenna variant remain unknown. It sits on the [combined Boat + Sonar carrier concept](PCB_DESIGN/FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md). The separate Open Echo Shield 002 is dropped from the current hardware proposal. The pin table below remains a candidate map only; schematic, signal/voltage audits and footprint fit remain unsigned.

| Shield signal | Classic ESP32 candidate | Direction / check |
|---|---:|---|
| VOUT | GPIO34 / ADC1_CH6 | Analog input. Measure VOUT maximum and startup/transient levels; add attenuation/protection if needed before connection. |
| IO1, IO2 | GPIO25, GPIO26 | ESP32 control outputs; verify logic and startup levels. |
| OUT3, OUT4 | GPIO27, GPIO32 | Shield-to-ESP32 digital inputs; verify shield output high voltage. |
| TUSS CS | GPIO21 | Dedicated chip select. |
| SPI SCK, MISO, MOSI | GPIO18, GPIO19, GPIO23 | Keep TUSS4470 SPI clock at or below 500 kHz; confirm shield voltage compatibility and SPI mode. |
| UART TX to Boat | GPIO22 → Boat GPIO21 RX | One-way candidate. Measure output level and verify the actual Boat header. Shared logic ground required. |
| Boat command / wake | GPIO17 UART RX + GPIO33 RTC wake | Shared J3 input: GPIO33 wakes the classic ESP32 from deep sleep; UART commands use GPIO17 after boot. AFE power gate is controlled separately by GPIO16. Keep all links open pending pin/level/timing signoff. |

Do not power the TUSS VPWR/drive path from an ESP32 GPIO or 3.3 V rail. The custom shield will use a separate, reviewed AFE supply path and TI-reference TUSS4470 power topology, but its input voltage/current and protection are still TBD from the actual transducer. Keep the high-current burst loop local to the sonar PCB and keep Wi-Fi disabled during ADC acquisition unless performance is later measured and accepted.

## 3. Remote controller and external modules

Controller/display candidate: Waveshare ESP32-S3 Touch LCD 4.3 Standard, SKU 25948. Its RGB panel, touch, TF, USB, and RS485/CAN resources own their mapped pins; external control/radio functions use I²C bridge/expander modules in the current software allocation.

| Remote connection | Connect to | Notes and status |
|---|---|---|
| GPIO8 SDA / GPIO9 SCL | Shared I²C bus | Board touch/CH422G resources and external modules share the bus. Check addresses, pull-ups, and voltage before connecting external breakouts. |
| I²C `0x20` | MCP23017 button expander | Current concept uses 11 inputs: left 1×4 Menu/Calibration/Home/STOP on GPA0–3; right 2×4 Hopper L/R and Hook L/R on GPB0–3, Lights and Slow/Fast on GPB4–5, Back on GPB6. Lights and speed functions remain inactive pending Boat-side interfaces. |
| I²C `0x21`, GPA0 | MCP23017 radio/control expander | nRF CE is mapped to GPA0; separate OK key is GPA4. Power is a separate circuit. Keep STOP logic independent of Remote software; Boat-side watchdog/interlock remains necessary. |
| I²C `0x4A`, AIN0–AIN3 | ADS1115 joystick axes | Candidate joystick ADC channels. Keep all analog inputs within the ADS1115 supply range; calibrate and verify the actual module address straps. |
| I²C `0x28` | SC18IS606 → nRF24 SPI | External nRF SPI bridge candidate. Bridge control and module header orientation must be checked; nRF direct ESP32 CE/CSN/IRQ are deliberately unassigned. |
| I²C `0x48` | SC16IS750 → E22 UART | UART bridge. Bridge GPIO0–3 map to E22 M0/M1/AUX/NRST; cross-connect bridge TX/RX to E22 RXD/TXD. Verify bridge breakout logic and E22 carrier. |
| CH422G EXIO1 / EXIO2 / EXIO4 / EXIO5 | Touch reset / backlight / TF CS / USB-CAN select | Onboard board-owned signals; do not treat as spare pins. |
| GPIO11/12/13; 19/20; 43/44; 4; 15/16 | TF SPI; USB; USB-UART console; touch IRQ; RS485/CAN | Board-owned resources; do not repurpose for radio or buzzer. |
| Piezo / sonar alert | No GPIO assignment | A buzzer driver and GPIO are not allocated in the canonical Remote map. Do not connect a buzzer directly to an arbitrary ESP32 pin. |
| Sonar data | Remote radio protocol | Remote has no direct sonar cable or pin; Boat forwards sonar data over the configured radio transport. |

### Remote power

The selected battery format is a single-piece, one-bay 1S4P pack; exact cells, pack dimensions, protection, charging and regulator wiring remain a design gate. Do not divide cells among the grips, infer the battery connector polarity or feed the proposed pack directly into the Waveshare board from this schematic. Use a reviewed, protected, regulated power module and verify the exact board input range and radio peak-current needs.

## 4. Radio and telemetry paths

```mermaid
flowchart LR
  subgraph B[Boat]
    BN[nRF24 GPIO SPI + CE/CSN]
    BE[E22 UART + M0/M1/AUX/NRST]
    APP[Boat protocol / telemetry]
    APP --- BN
    APP --- BE
  end
  subgraph R[Remote]
    RN[SC18IS606 0x28 → nRF24]
    RE[SC16IS750 0x48 → E22]
    UI[Remote telemetry / controls]
    RN --- UI
    RE --- UI
  end
  BN <-->|primary nRF24 radio| RN
  BE <-->|backup E22 radio| RE
  S[Sonar ESP32 GPIO22 TX] -. depth / sonar frames over Boat GPIO21 RX .-> APP
```

The exact packet set, full echo-profile fragmentation, measured throughput, retry policy, and STOP latency remain software/bench acceptance items. The sonar path in this diagram is a local UART into Boat first; it does not imply a direct sonar-to-Remote wire.

## 5. Unresolved interfaces and release checklist

- **Water temperature:** the Lucky D+T transducer/sensor interface is not identified or mapped here. Do not connect an assumed analog or digital temperature lead until its model, pinout, voltage, and protocol are confirmed. The BMP280 is atmospheric/board sensing, not water temperature.
- **Sonar standby/wake:** the current proposal adds GPIO33 RTC wake and a GPIO16-controlled, default-off AFE power gate. These are unsigned candidates; physical switch selection, command timing, GPIO levels and wake behavior must be verified before the Remote button is described as actually shutting down the Sonar hardware.
- **Remote sound:** piezo GPIO and driver are unassigned, so fish alert sound is not yet a physical wiring connection.
- **Connectors and power:** identify exact purchased board revisions/modules, inspect pin-1 orientation, check each supply and logic voltage, verify common-ground scheme, and record connector pin numbering before building a harness.
- **Preflight:** run the project GPIO/pin audit and I²C scan; measure rail polarity/voltage/current and UART/I²C/SPI logic levels with current-limited supplies; bench-test radios and sonar with motors/transducer power isolated; then sign off each physical gate before enabling outputs.

## Source maps used

- [Canonical GPIO hardware assignment register](GPIO_HARDWARE_ASSIGNMENT_R1.md)
- [Boat pin definitions](../Boat/source/boat_pin_assignments.h)
- [Boat R23 module connection matrix](../Boat/docs/BOAT_R23_MODULE_CONNECTION_MATRIX.csv)
- [Sonar ESP32 pin map](../Sonar/src/sonar_pin_map.h)
- [Combined Boat + Sonar carrier design](PCB_DESIGN/FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md)
- [Candidate Sonar shield netlist](PCB_DESIGN/SONAR_SHIELD_NETLIST_R1.csv)
- [Remote pin definitions](../Remote/source/remote_pin_assignments.h)
- [Remote carrier connection plan](../Remote/docs/CARRIER_PCB_CONNECTION_PLAN_VER004.md)


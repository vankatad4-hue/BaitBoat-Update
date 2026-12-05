# Flytec integrated Sonar shield R1

> Superseded mechanical architecture: the active concept now combines Boat + Sonar on a single carrier. See [combined shield R1](FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md) and its [KiCad nominal fit trial](combined_fit_trial/README.md). The TUSS4470 circuit notes remain reference material; this standalone carrier is not a separate board release.

**Status:** architecture and schematic-stage proposal. The Open Echo board is dropped. This custom PCB combines the owner-confirmed 4 MB, 38-pin classic ESP32 carrier (exact DevKit model/revision unresolved) with a TUSS4470 analog front-end and transducer interface. It is not fabrication-ready and the acquisition software remains disarmed.

## Architecture

The ESP32 DevKitC plugs into two measured socket rows on this custom shield. TUSS4470, the receiver/driver support parts, analog conditioning footprints, transducer connector, and a separate water-temperature input all live on the same custom PCB. There is no separate Open Echo board.

Use the TI TUSS4470 datasheet and the BOOSTXL-TUSS4470 EVM schematic/layout as the electrical reference, then adapt only the controller interface and transducer connector for this project. The TUSS4470 integrates a half-bridge driver and can alternatively be configured as a pre-driver for external FETs; do not populate the optional pre-driver stage until the Lucky transducer's drive requirement is known. The TI datasheet gives a 500 kHz maximum SPI bit rate and specifies supply sequencing/voltage constraints; these become schematic checks and firmware constants. [TI datasheet](https://www.ti.com/lit/ds/symlink/tuss4470.pdf) · [TI EVM guide and schematic/layout](https://www.ti.com/lit/ug/slau822a/slau822a.pdf) · [TI drive options](https://www.ti.com/document-viewer/lit/html/slaa910)

## Board blocks

1. **ESP32 host:** two socket rows matched to the actual DevKitC V4. Keep USB, EN, BOOT, and RF-free acquisition test access clear.
2. **TUSS4470 AFE:** U1 plus the VPWR/VDRV/VDD supplies, FLT/CINN network, receive inputs, and decoupling from the TI reference design. Set the receive and excitation capacitors for the selected 200 kHz transducer only after its impedance and vendor requirements are confirmed.
3. **Transducer drive:** direct U1 OUTA/OUTB connection by default architecture. Include optional external-FET pre-driver footprints as DNI only; leave their topology, FETs, and voltage unselected until probe characterization.
4. **Echo capture:** TUSS4470 VOUT to ESP32 GPIO34/ADC1 through selectable series/filter/attenuation footprints. OUT3/OUT4 and IO1/IO2 stay on the current candidate GPIO map.
5. **Water temperature:** separate probe connector to GPIO35/ADC1 through an unpopulated protection/bias/filter area. Lucky D+T's temperature element, conductors, and transfer function are still unknown; this path remains open.
6. **Boat link and wake:** 3-pin GND / Sonar-TX / Boat-TX connector. Sonar GPIO22 TX reports to Boat GPIO21 RX. Boat GPIO47 TX fans out to GPIO17 UART RX for commands after boot and GPIO33 RTC wake for deep-sleep recovery. The command/wake line and all UART links remain unsigned.
7. **Switched AFE power:** GPIO16 controls a default-off, high-side AFE supply switch through a level-safe enable interface. Its output feeds both TUSS VPWR and the local VDD regulator input. A hardware pulldown holds the switch off during reset/deep sleep. Switch part, voltage/current range, protection, grounding and transient handling remain TBD.
8. **Separated rails:** independent DevKit logic and TUSS VPWR/drive domains. Keep the high-current burst loop tight around TUSS4470 and the transducer connector; do not send pulse current through the ESP32 return or other carriers.

## Candidate host allocation

| Function | ESP32 GPIO | Direction | State |
|---|---:|---|---|
| TUSS CS / SCLK / MISO / MOSI | 21 / 18 / 19 / 23 | SPI | Candidate; 500 kHz maximum until datasheet/driver timing is verified |
| TUSS IO1 / IO2 | 25 / 26 | Output | Candidate; assign startup-safe levels |
| TUSS OUT3 / OUT4 | 27 / 32 | Input | Candidate; verify voltage domains |
| TUSS VOUT echo envelope | 34 / ADC1 | Input | Candidate; conditioning values TBD |
| D+T temperature input | 35 / ADC1 | Input | Candidate; probe interface unknown, DNI |
| AFE power-gate enable | 16 | Output | Candidate active-high; external level-safe switch interface and pulldown, audit unsigned |
| Deep-sleep wake | 33 / RTC GPIO | Input | Candidate active-low Boat command/wake line; RTC capability still requires on-board signoff |
| Sonar → Boat UART | 22 TX | Output | Candidate 115200-8N1; unsigned |
| Boat → Sonar command UART | 17 RX | Input | Boat GPIO47 TX; command-only after startup, not a deep-sleep wake source |

The exact connector nets are in [`SONAR_SHIELD_NETLIST_R1.csv`](SONAR_SHIELD_NETLIST_R1.csv). No resistor, capacitor, FET, regulator, transducer input voltage, or connector footprint is approved by that logical netlist.

## Power and layout gates

- Keep USB and any optional external ESP32 5 V feed mutually isolated with a removable link.
- `Sonar Off` shall stop acquisition, disable TUSS activity, drive GPIO16 low, verify the default-off gate state, then enter classic ESP32 deep sleep on GPIO33 active-low wake. The AFE power-gate pulldown must hold both TUSS VPWR and its VDD regulator input off while asleep.
- `Sonar On` shall use Boat GPIO47 to pulse the shared command/wake net low for a candidate 20 ms, restore UART idle-high, allow the ESP32 to reboot, wait a candidate 500 ms, then send the command over GPIO17 UART RX. The UART start bit by itself is not the wake event; deep-sleep UART wake is not assumed.
- Add series/DNI links so the command/wake fanout can be isolated during bring-up. Add a pull-up to the Sonar logic rail so an unpowered/reset Boat output leaves GPIO33 inactive-high. Confirm boot-time GPIO47 state and pulse duration before enabling this path.
- Design the TUSS VPWR, VDRV and VDD networks from the TI datasheet and reference schematic; when VPWR is externally supplied, maintain the datasheet's `VPWR > VDRV + 0.3 V` condition throughout startup, burst and shutdown. Never treat a TI EVM's input value as a confirmed Lucky transducer drive setting.
- The transducer connector pins are a placeholder for the TI-reviewed drive/receive topology. Final J1 routing and protection must follow the selected transducer's electrical data and reference circuit; do not assume OUTA/OUTB are safe to connect directly to an unknown probe.
- The TUSS4470 VOUT transfer depends on VDD and register settings. Keep the ESP32 ADC path disconnected until VOUT is measured and proven within ADC limits across startup and maximum echo.
- Keep receive input/FLT/CINN components adjacent to U1 and away from OUTA/OUTB, power switching, and the ESP32 clock edges. Use the TI reference layout guidance, ground-plane strategy, thermal pad vias, and short return paths.
- No optional transducer FET stage, boost converter, charger, battery protection, motor/solenoid circuit, or high-voltage output is released in R1. The AFE input switch is a control/power-isolation function and must be selected only after the external supply envelope is known.
- Stop hardware activation until the DevKitC socket footprint, Lucky probe interface, TUSS pin levels, analog full scale, transducer drive voltage, and ground return are measured and signed.

## Release gates

1. Freeze exact DevKitC and TUSS4470 package/assembly choices; capture a KiCad schematic from the TI reference design and this candidate pin map. KiCad CLI/GUI is not installed in the current workspace, so the existing artifact remains a logical netlist pending CAD capture.
2. Independently review every TI-derived component value and footprint against the current datasheet/reference design; select CINN/FLT capacitance only for the verified transducer frequency and impedance.
3. Measure Lucky D+T temperature interface, transducer requirements, and power-gate supply envelope. Keep those paths DNI until then.
4. Run ERC, review creepage/clearance, thermal and burst-current paths, then lay out and run DRC against the measured enclosure and board dimensions.
5. Bench-test with current-limited supplies, no Boat connection, and the transducer driver disabled; capture SPI, ADC range, and reset behavior before acoustic trials.

## References

- [TI TUSS4470 datasheet](https://www.ti.com/lit/ds/symlink/tuss4470.pdf)
- [TI BOOSTXL-TUSS4470 EVM guide, schematic, BOM and layout](https://www.ti.com/lit/ug/slau822a/slau822a.pdf)
- [TI ultrasonic drive application brief](https://www.ti.com/document-viewer/lit/html/slaa910)
- [TI BOOSTXL-TUSS4470 product page](https://www.ti.com/tool/BOOSTXL-TUSS4470) — documents direct-drive and external-FET pre-driver modes and modular receive filtering.
- [Espressif ESP32 sleep modes](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/sleep_modes.html) — GPIO33 is RTC-capable; deep-sleep wake uses the RTC pin, while UART2 is not a wake source on classic ESP32.
- [Current Sonar firmware pin map](../../Sonar/src/sonar_pin_map.h)
- [Lucky 718LIC D+T product page](https://www.luckylaker.com/products/luckylaker-sensor-718lic)

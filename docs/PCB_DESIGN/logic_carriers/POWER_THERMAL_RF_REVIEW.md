# Logic-carrier power, thermal and RF review

Review date 2026-12-19. These are planning calculations for the Boat and Remote logic carriers. Sonar remains frozen. Motor and solenoid loads, EKM014 logic, charging, and other off-carrier branches are excluded. The totals cannot size the full Boat battery or establish runtime.

## Power assumptions

The budget assumes simultaneous loads, 85% efficiency for each external conversion path and 25% planning reserve. These values are assumptions. Published values are reference points, not guaranteed peaks. Replace the assumed currents with measurements for the exact modules before selecting supplies.

| Board and rail | Planning load | 25% reserve target | Basis |
| --- | ---: | ---: | --- |
| Boat 5V_MAIN | 1.005 A | 1.2563 A | DevKit 0.750 A and M100 PRO 0.100 A assumed, E22 0.155 A published TX reference |
| Boat 3V3_RF | 0.250 A | 0.3125 A | Assumed allowance for an unidentified nRF PA/LNA module |
| Boat 3V3_SENSOR | 0.100 A | 0.1250 A | Assumed combined sensor and expander allowance |
| Remote SYS_5V | 0.550 A | 0.6875 A | Waveshare 0.450 A published reference plus 0.100 A assumed logic load |
| Remote 5V_E22 | 0.155 A | 0.1938 A | E22 published TX reference |
| Remote 3V3_RF | 0.250 A | 0.3125 A | Assumed nRF PA/LNA allowance |

The Remote model assumes the carrier's 3V3_LOGIC load is supplied through a linear path from SYS_5V. Verify the Waveshare board's actual 3.3 V output capacity and power path. If it cannot supply the bridges, expanders, ADC and controls, provide a separately regulated, reviewed supply and recalculate the budget. The 0.100 A allowance includes these loads. Do not feed two regulator outputs together. The separate 5V_E22 branch can share a qualified upstream 5 V source with SYS_5V only if the harness and protection are redesigned and reviewed for the combined load.

Boat logic output is 6.180 W. At an assumed 9.9 V input and 85% efficiency, external conversion loss is 1.091 W and input current is 0.734 A, or 0.918 A with reserve. Remote logic output is 4.350 W. At an assumed 3.2 V input, conversion loss is 0.768 W and input current is 1.599 A, or 2.00 A with reserve. These input voltages are calculation points. They do not set battery cutoff limits. The Remote internal linear path would dissipate approximately 0.170 W at 0.100 A if the assumed topology applies. This loss is already included in the 5 V load.

The Boat's selected Olimex main converter is listed at 5 V/2 A, and each selected Pololu buck is listed at 3.3 V/1 A. Their nominal ratings exceed the table's planning targets. Confirm sustained output at the actual input voltage, ambient temperature and enclosure conditions. The Remote converters are unselected. A converter switch-current rating does not establish available output current. Confirm startup, transients, dropout, low-battery input current and protection with the selected boards.

## External protection and wiring

**Design study only.** Neither carrier contains the proposed fuses, protection switches, source controller or converters. No physical pack, fuse, wiring or power path is approved. Keep both carriers unpowered.

### Distribution and fault containment

1. **Boat.** Retain [one protected 3S pack bus](../../../Boat/docs/BOAT_R30A_PROTOTYPE_ASSEMBLY_HANDOFF.md). Plan a DC main fuse near the protected positive terminal and a separately fused logic takeoff at distribution. Keep traction, EKM014 VL, solenoids and the switched INA231 sense branch outside this takeoff. Route load returns independently of the carrier to the power distribution reference. No actuator current through J9–J11 or the INA231 shunt.
2. **Remote.** Retain one protected 1S4P pack, a DC fuse close to positive and a keyed service disconnect. Keep a single reviewed charging path on the protected pack side of the discharge switch. Leave the display's battery input empty. The [older onboard boost proposal](../../../Remote/New_Handheld_Remote/PCB/5V_CONTROLLER_POWER_ARCHITECTURE_REVIEW_R1.md) is a different topology. Do not mix it with J14 power. Charging during operation is unresolved and excluded from this budget.
3. **Each logic takeoff.** Evaluate a [TI TPS259474L](https://www.ti.com/lit/ds/symlink/tps25947.pdf#page=4) with reverse-polarity and reverse-current blocking, controlled ramp, undervoltage and overvoltage cutoff, and latched breaker response before converter fanout. The device operates from 2.7–23 V. Verify 1S voltage under load and 3S spikes at the input, resistor tolerances, transients, fault clearing and thermal behavior. Limit the Boat input to the narrowest converter window, including the Olimex 16 V maximum. Keep the main fuse and protect any reduced-gauge branches at their split.
4. **Each regulated output.** Provide independent overvoltage cutoff rated for a failed converter and a normally disabled, latched overcurrent switch at the source before the cable. On a rail fault, the proposed external supervisor should inhibit the other interacting rails and hold the system off until deliberate recovery. Check inactive signal pins and provide powered-off isolation where needed. Review every downstream pigtail against the upstream fault energy and add local protection where it is weaker.

### Feed limits

The [calculation](power_budget.py) assumes 9.9 V Boat or 3.2 V Remote **at the converter inputs** and 85% efficiency. Input and output targets include 25% planning reserve. The switch drop uses the unreserved load and the 135 mΩ DBV hot resistance limit. Each candidate external switch uses [TI TPS2553-1 equations 1 and 3 and table 9-2](https://www.ti.com/lit/ds/symlink/tps2553.pdf#page=16) with 1% resistance corners. The thresholds are preliminary switch settings, **never fuse ratings or fault-current bounds**.

| Carrier feed / return | Regulator under review | Input target A | Output target A | ILIM kΩ | Threshold range A | Switch drop mV |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Boat J9.1 / J9.2 | [Olimex 5 V](https://www.olimex.com/Products/Power-Supply/Modules/DCDC6-16-TO5/) | 0.7464 | 1.25625 | 18.7 | 1.2745–1.4788 | 135.7 |
| Boat J10.1 / J10.2 | [Pololu D24V10F3](https://www.pololu.com/product/2830) RF | 0.1225 | 0.3125 | 66.5 | 0.3512–0.4487 | 33.8 |
| Boat J11.1 / J11.2 | Second D24V10F3 for sensors | 0.0490 | 0.1250 | 165 | 0.1395–0.1910 | 13.5 |
| Remote J13.2 / J13.1 | [TPS61023](https://www.ti.com/product/TPS61023) 5 V display study | 1.2638 | 0.6875 | 32.4 | 0.7291–0.8821 | 74.2 |
| Remote J13.3 / J13.1 | [TPS63070](https://www.ti.com/product/TPS63070) 3.3 V RF study | 0.3791 | 0.3125 | 66.5 | 0.3512–0.4487 | 33.8 |
| Remote J13.4 / J13.1 | Separate TPS61023 5 V E22 study | 0.3562 | 0.19375 | 110 | 0.2106–0.2796 | 20.9 |

Olimex supplies a USB-A output. Keep it separate from PC power. The Pololu boards lack reverse-voltage protection. The Remote converter ICs are candidate architectures only. Verify each design's input current, inductor saturation, ripple, dropout, protection and thermal performance at the lowest loaded pack voltage. Never bridge the two Remote 5 V outputs. The shared J13.1 return carries 1.19375 A with reserve. The three upper switch thresholds sum to 1.6105 A before transients. Loss of that one return can divert current into communication or USB wiring. Provide a continuous, unfused return and check its continuity before mating.

**J9 has little margin.** Its minimum modeled trip level is only 18 mA above the reserved load. The [switch current rating](https://www.ti.com/lit/ds/symlink/tps2553.pdf#page=5) falls to 1.2 A above 105 °C junction temperature. At nominal 5 V, subtracting 135.7 mV for the switch and 208.3 mV for the assigned DevKit trace pair below leaves about 4.66 V before cable, jumper and contact losses. Check the actual board input specification and inrush. Prefer a lower-resistance stage or revised routing if the available input margin cannot be demonstrated. Switch drop consumes part of the modeled converter output, so its heat is already included in the conservative enclosure total.

**J14 stays unplugged.** [Waveshare](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3) specifies a 5 V Type-C supply and lists 450 mA consumption. The J13.2 planning load includes a further 100 mA for the hypothetical H7 logic path. A [default USB 2.0 500 mA allowance](https://www.usb.org/sites/default/files/USB%20Type-C%20Spec%20R2.0%20-%20August%202019.pdf#page=34) is below that combined load, and the modeled switch cannot support a 1.5 A source advertisement. Select a compliant source adapter, resolve the port, CC signaling and available current, then rebudget the regulator, switch, return and wiring to cover the advertised capability. A two-wire 5 V lead alone does not provide that interface.

### Power-up and service holds

- **Fuse selection remains open.** Check [Littelfuse selection factors](https://www.littelfuse.com/assetdocs/fuseology-selection-guide?assetguid=fa4aa360-f6c4-4eec-88a6-3d7ec3fe57d5#page=6) against DC voltage, prospective fault current and interrupt rating, thermal derating, startup pulses and the time-current curve. Verify clearing energy against the weakest conductor, connector, trace and cell protection. A current-limited converter can prevent a fuse from opening. The 0.918 A and 2.00 A input estimates exclude startup and upstream losses. Neither figure selects a fuse.
- **Boat USB service.** With power removed, isolate the logic feeds and open JP1. [Espressif](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html) lists mutually exclusive power options. A disconnected jumper leaves GNSS, E22, nRF and I²C signals connected. Isolate those harnesses before USB-only service until powered-off behavior is established.
- **Remote USB service.** Isolate pack, J13, J14 and the complete H7/J1 connection before a single USB service source. Keep J5 on the display empty. Exclude a second USB source and any charger connection until power routing is reviewed. J1.1 empty alone cannot isolate the data pins.
- **Evidence still needed.** The [wiring check](module_power_review.py) finds 15 Boat and 13 Remote direct signal nets that cross supply domains. These are possible paths, not measured leakage. Check each partial-power state, input and rail sequencing, reverse current, voltage and ground drop at the farthest load, radio bursts, startup, fault shutdown and manual recovery under current-limited dummy loads before any assembly release. Include converter-failure overvoltage and source removal. Validate protection independently of firmware. No fault test on a live pack is implied.

## Copper and temperature

Both PCBs have four copper layers. The original trace-only ground routing has been supplemented with an In2 GND pour. Existing signal traces interrupt that layer, so it remains a partial ground reference. After widening, the filled areas are 4,761.9 mm² on Boat and 5,951.7 mm² on Remote, each with five outlines. KiCad reports no unconnected items or DRC violations. The pour uses solid connections for through-hole pads and thermal relief for SMD ground pads. Review solderability and the stackup with the assembler.

The layout pass widened 70 Boat and 77 Remote tracks from 0.50 to 0.80 mm where clearance allowed. Remaining tracks include 0.50 mm runs and 0.25 mm fanouts, up to 1.75 mm per narrow segment. The ground paths are branched, and the reported total lengths are not series path lengths. Check the current carried by each shared segment, via, connector contact and return path before release.

## Shared-path estimate

The [shared-path review](shared_path_review.py) reads the actual track centerlines and assigns each assumed load to one lowest-resistance path. It sums the currents on shared edges. It assumes 35 µm copper at 60 °C, 1.6 mm board thickness, 0.4 mm via drills and 25 µm plating. It excludes the GND pour, parallel current sharing, contact resistance and module copper. It is a routing diagnostic with uncertain results, not a network solution or a guaranteed bound. The Boat DevKit return is assigned to one header pin. Actual module current distribution is unknown.

| Example | Before widening | After widening |
| --- | ---: | ---: |
| Boat DevKit 5 V path, 0.750 A | 180.8 mV | 148.4 mV |
| Boat DevKit return path, 0.750 A | 86.0 mV | 59.9 mV |
| Remote nRF supply path, 0.250 A | 29.7 mV | 20.9 mV |
| Remote nRF return path, 0.250 A | 89.8 mV | 76.5 mV |

These are assigned trace-only drops under simultaneous planning loads. The GND pour can change return currents and drops substantially. The Boat main supply and Remote shared return deserve priority during measurement. Check connector and jumper drops, radio bursts, rail tolerance and actual source voltage at the load.

For illustration, a 100 mm one-way, 0.50 mm wide, 35 µm copper trace at 20 °C has about 0.0985 Ω resistance. An equally long and wide return doubles that to about 0.197 Ω. At 1 A the pair would drop about 0.197 V and dissipate about 0.197 W. A 0.25 mm trace has twice the resistance per unit length. These examples exclude vias, contacts and temperature rise. Actual copper thickness is unconfirmed. This calculation does not establish safe current or temperature rise.

Review return-path continuity and routing before fabrication. Consider a dedicated ground layer and wider shared supply paths, then rerun the routing and parity checks. Check heat sources and enclosure temperature at maximum realistic load, low battery, and the intended ambient range. Record input/output voltages, ripple, branch current, converter and connector temperatures, and the hottest accessible enclosure surface after thermal stabilization. Set acceptance limits from the exact component, battery and enclosure specifications. No temperatures have been measured.

## Enclosure heat sensitivity

If all logic input power becomes heat inside the enclosure, the planning totals are 7.271 W for Boat and 5.118 W for Remote. This assumes the converters are inside. Charging, battery losses, sun exposure and other branches are excluded. The Boat enclosure geometry and material remain unverified.

The Remote SCAD bounding box is approximately 310 × 209 × 70 mm. A rectangular approximation has 0.202 m² surface area. The following sensitivity study uses an assumed active fraction of that area, 3.25 mm plastic walls with conductivity 0.2 W/(m·K), and hypothetical internal/external heat-transfer coefficients. It treats convection and wall conduction as series resistances. Actual geometry, radiation, grip contact and local hot spots can change the result substantially.

| Scenario | Active area | Internal / external coefficient W/(m²·K) | Resistance | Rise at 5.118 W |
| --- | ---: | ---: | ---: | ---: |
| Restricted | 25% | 2 / 5 | 14.17 K/W | 72.5 K |
| Middle | 50% | 5 / 8 | 3.37 K/W | 17.3 K |
| Favorable | 100% | 8 / 12 | 1.11 K/W | 5.7 K |

These are sensitivity cases, not predicted operating temperatures. The linear model becomes especially unreliable at large rises. At an assumed 30 °C ambient the middle case gives about 47 °C lumped internal temperature. It cannot establish battery, display, converter or touch-surface temperature.

Keep the converter zone away from the battery bay and radio antennas, preserve the display flex clearance, and assess a nonconductive path to the shell before changing vents or adding metal. The current CAD does not validate these heat paths. Measure the assembled enclosure at representative ambient temperatures, backlight levels and radio activity. Check battery and charging temperatures separately against the exact pack and charger limits.

## RF layout

The Boat PCB has a nominal antenna rule area at x=59.5–70.0 mm and y=7.6–26.4 mm. The audit checks its tracks, vias and pads on the carrier. The DevKit socket and antenna orientation remain subject to exact module confirmation. Espressif recommends at least 15 mm housing clearance around the PCB antenna in all directions. The current CAD does not establish that clearance in the enclosure.

Remote radio modules and the Waveshare board are connected by harnesses. Their antenna locations and keepouts are outside the carrier's geometry. The carrier has no designed RF feedline. Verify the exact module antenna connectors, coax bend and strain relief, separation from batteries and switching converters, and the final ground return arrangement. Check Wi-Fi and nRF coexistence at 2.4 GHz and test both radio links in the assembled enclosure. Verify regional radio settings and antenna gain before transmitting. RF performance remains unmeasured.

The [Remote placement preview](remote/placement_study.svg) shows candidate coax corridors as cyan dashed lines. Direct center-to-exit lines cross the joystick envelopes, so the proposed routes pass along their inner sides. With waypoints at (−72, 26) and (72, 26), the nRF and E22 paths span 99.9 mm and 106.3 mm in plan from module centers to antenna openings. The audit checks 2 mm padding against the nominal obstacles and shell. Do not order cable to these lengths. Actual connector locations, depth, bend radius, antenna spacing, coax loss and strain relief remain unverified. Run `python -B rf_layout_audit.py --remote-plan` to repeat the check.

## Verification

Run `python -B power_budget.py` for the calculation and `python -B power_budget.py --test` for its tests. Run `python -B rf_layout_audit.py` and `python -B shared_path_review.py` with KiCad Python to inspect the actual boards. Use `shared_path_review.py --thermal-only` for the thermal sensitivity study. Both audit scripts support `--test` for portable checks. The CI workflow runs the portable tests. KiCad ERC, DRC and parity checks remain documented in the [carrier README](README.md).

Sources for published references and design guidance include [Waveshare display specifications](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3), [Ebyte E22-900T22S specifications](https://www.ebyte.com/product/1587.html), [Olimex DCDC6-16-TO5](https://www.olimex.com/Products/Power-Supply/Modules/DCDC6-16-TO5/), [Pololu D24V10F3](https://www.pololu.com/product/2830/specs), and [Espressif PCB layout guidance](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/pcb-layout-design.html).

The trace resistance calculation follows the [Polar Instruments resistance method](https://www.polarinstruments.com/support/cits/AP144.html). Copper thickness and via plating remain assumptions.

## Module power and contact review

The [module power review](module_power_review.py) assigns the assumed simultaneous loads to individual supply and return contacts. With the 25% planning reserve, Boat J9 carries 1.25625 A per supply and return contact. Boat JP1 and the assigned DevKit socket return each carry 0.9375 A. Their actual contact ratings are unverified. Remote J13.1 carries 1.19375 A, J14.1 and J14.2 each carry 0.6875 A, and the proposed J1.1 logic source carries 0.125 A. The allocation assigns each load to one return contact and assumes the logic share returns through J1.2 and J14.2. Signal currents and alternative return paths are excluded.

The following manufacturer series ratings are conditional reference values for genuine contacts with the indicated wire. They do not establish the rating of a purchased harness, PCB, jumper or clone. Verify the exact mating housings, contact part numbers, crimp tooling, wire gauge, ambient temperature and populated circuits.

| JST series | Reference current | Reference wire | Source |
| --- | ---: | --- | --- |
| VH | 10 A | AWG 16 | [JST VH](https://www.jst.com/wp-content/uploads/2021/08/eVH-new.pdf) |
| XH | 3 A | AWG 22 | [JST XH](https://www.jst.com/wp-content/uploads/2025/06/eXH.pdf) |
| PH | 2 A | AWG 24 | [JST PH](https://www.jst.com/products/crimp-style-connectors-wire-to-board-type/ph-connector/) |
| ZH | 1 A | AWG 26 | [JST ZH](https://www.jst.com/products/crimp-style-connectors-wire-to-board-type/zh-connector/) |

The [proposed wire sizes](README.md#candidate-crimp-contacts) differ from these reference gauges on VH, XH and PH. The report leaves those combinations unrated. Only ZH matches its reference gauge. Check the actual wire, terminal, bundling and temperature before assigning current capacity. The DevKit socket and JP1 also require part-specific ratings. The Waveshare H7 cable needs a verified adapter to the carrier's XH J1. Check pin order and mating geometry against the [Waveshare schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/ESP32-S3-Touch-LCD-4.3-Sch.pdf) and [FAQ](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3/FAQ). The modeled J1.1 load is a future scenario. That cavity stays empty for now. Prevent backfeed via SDA/SCL while the logic supply is absent.

### Remote logic supply hold

**Keep the entire Remote J1 plug disconnected.** H8 sets H7 VCC and the external SDA/SCL pull-up voltage in the [standard Waveshare schematic, sheet 1](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/ESP32-S3-Touch-LCD-4.3-Sch.pdf#page=1). Even with J1.1 empty, a 5 V selection could raise the data and clock lines above the intended 3.3 V domain. Verify the exact board, H8 at 3.3 V, polarity and startup/shutdown behavior before connection.

The reference board lists an 800 mA regulator. Its total rating does not establish available external current. The planning gate requires at least 125 mA of verified spare 3.3 V capacity after onboard loads, plus verified sequencing and backfeed behavior. Check the I²C voltage domains and pull-ups as well. If capacity is insufficient, review a separate regulated supply and an isolated J1.1 connection. Never join regulator outputs.

J14 must feed a verified 5 V input on the Waveshare board through an appropriate adapter. Do not connect 5 V to the single-cell battery connector. The 1S4P pack, charger and converters remain external and unselected. Confirm input protection, charging behavior and low-battery operation against the actual parts.

### Shared I2C lines

The [calculation](module_power_review.py) models the two Remote lines separately at nominal 3.3 V. These scenarios guide component selection. They do not establish the actual bus speed or capacitance.

- On the Waveshare reference, M1 separates the host and H7 segments. R99–R102 give one 4.7 kΩ pull-up per line per side. The estimate counts both sides when driven LOW and models only the external segment during rise.
- The [candidate Adafruit layouts](README.md#adapter-endpoint-evidence) add one 10 kΩ pull-up per line on each of J6, J7 and J8. The ADC's JP2.5 to JP2.4 strap also connects a 10 kΩ branch of R1 from SDA to ground. That reduces SDA's final HIGH voltage and slows its rise through the logic thresholds.
- The model assumes both [SC18IS606-EVB JP4 links](https://www.nxp.com/docs/en/user-manual/UM11666.pdf#page=5) removed, no J11 bus pull-ups and carrier R7/R8 empty. The fitted EVB jumper state and bridge revisions remain unknown. The two extra loads below are sensitivity examples, not JP4 values.

| External pull-ups per line | Parallel pull-up | LOW load at 0.4 V | SDA HIGH | SCL / SDA maximum local pF at 400 kHz |
| --- | ---: | ---: | ---: | ---: |
| H7 and J6–J8 only | 1950 Ω | 2.104 mA | 2.761 V | 181.6 / 134.5 |
| Add one 4.7 kΩ per line | 1378 Ω | 2.721 mA | 2.900 V | 256.9 / 210.9 |
| Add one 2.2 kΩ per line instead | 1034 Ω | **3.422 mA** | 2.991 V | 342.5 / 297.0 |

Using [TI SLVA689A, section 2](https://www.ti.com/lit/an/slva689/slva689.pdf#page=3), the screening limits are 3 mA at 0.4 V and 1000/300 ns rise for Standard/Fast mode, capped at 400 pF. The LOW estimate conservatively ignores the pull-down's assistance. The local rise uses the divider's Thévenin resistance and the time from 30% to 70% of supply. All three 100 kHz estimates reach the 400 pF cap. The 2.2 kΩ scenario exceeds the current reference at either rate.

Verify the weakest device's actual thresholds and sink limit, component tolerances, shifter behavior, other populated loads, wiring capacitance and the ADC hold time. Check both sides of M1 under load. Keep R7/R8 empty. On Boat, inventory the DevKit, J3 compass, J4 GY-91, J5 INA231 and J6 MCP pull-ups and their rails before choosing R3/R4. Leave those positions empty too. Do not infer compass logic voltage from J3's 5 V supply.

### Boat supply and USB

J9, J10 and J11 use separate regulated inputs. JP1 carries the DevKit's assumed 0.750 A load. Open JP1 before connecting USB to the DevKit and verify the full power sequence against the [Espressif guide](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/hw-reference/esp32s3/user-guide-devkitc-1.html). JP1 only opens the 5 V link. Radio, GNSS and I/O paths can still backfeed. Check those paths before powering either source. Confirm the exact socket and jumper ratings and converter protection.

### Boat sensor feeds and I2C

The [Boat sensor port](../../../Boat/source/tracker_sensor_port.cpp) requests 100 kHz after its pin gate. The [carrier model](carrier_model.py) connects SCL to J1.7 (GPIO7) and SDA to J1.12 (GPIO8). The four adapters share both lines, with no isolation on the carrier. The table uses 7-bit addresses. The load allowances come from [the path model](shared_path_review.py) and include no measured current data.

| Feed | Supply | Assumed mA / with reserve | Address and checks before connection |
| --- | --- | ---: | --- |
| J1.21 DevKit | 5V_MAIN via JP1 | 750 / 937.5 | Controller. Confirm the [exact socket revision](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html), pull-up settings and powered-off pin behavior. J1.1 and J1.2 stay unconnected. |
| J3.1 M100 PRO | 5V_MAIN | 100 / 125 | [HGLRC](https://www.hglrc.com/products/hglrc-m100-pro-gps) lists 3.6–5.5 V input and a [QMC5883L](https://www.qstcorp.com/upload/pdf/202512/13-52-04%20QMC5883L%20Datasheet%20Rev.%20B.pdf) at default 0x0D. Verify the compass variant, UART levels and I²C pulls before attaching any signal to the DevKit. |
| J4.1 GY-91 | 3V3_SENSOR to VIN | 60 / 75 | [Ardboard](https://www.ardboard.com/index.php?product_id=512&route=product/product) lists 3–5 V input and 3V3 as an output. Verify regulator dropout and logic levels. [MPU-9250](https://invensense.tdk.com/wp-content/uploads/2015/02/PS-MPU-9250A-01-v1.1.pdf) targets 0x68 with AD0 low. The sensor port accesses the AK8963 at 0x0C after bypass and probes the [BMP280](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf#page=28) at 0x76 then 0x77. |
| J5.1 Ardboard 1491 | 3V3_SENSOR | 20 / 25 | [INA231](https://www.ti.com/lit/ds/symlink/ina231.pdf#page=20) supports 2.7–5.5 V VS. A1 and A0 low select 0x40. Confirm module straps and pulls. J5 carries logic only. Leave the separate [BUS sense lead](../../../Boat/docs/BOAT_R27_INA231_SELECTED_VOLTAGE_ONLY.md) disconnected and keep traction current off the shunt. |
| J6.1 Waveshare 15391 | 3V3_SENSOR | 20 / 25 | [MCP23017](https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/MCP23017-Data-Sheet-DS20001952.pdf) uses 0x27 with A2–A0 high. On the [published board schematic](https://www.waveshare.com/w/upload/5/54/MCP23017-IO-Expansion-Board-Schematic.pdf), R5–R7 pull them high with JP1–JP3 open. Verify the actual jumpers and leave interrupts unused. |

The J4–J6 allowances total 100 mA, or 125 mA with reserve. J3 draws from the separate 5 V budget. The [Waveshare listing](https://www.waveshare.com/mcp23017-io-expansion-board.htm) mentions a voltage translator, but the schematic shows a direct bus and a 10 kΩ pull-up to VCC on each line (module R3/R4). Treat the board as direct 3.3 V until its revision is known. Keep **carrier R3/R4 empty**.

Run `python -B module_power_review.py` to reproduce these nominal cases at 3.3 V. Each case assumes the same pull-ups on both lines, with zero contribution from unlisted boards. That simplification applies only to the examples. The [calculation](module_power_review.py) requires a separate complete inventory per line for an actual design review.

| Per-line scenario | Parallel resistance | Load at 0.4 V | 100 / 400 kHz RC ceiling |
| --- | ---: | ---: | ---: |
| Only the J6 schematic pull-up | 10,000 Ω | 0.290 mA | 118.0 / 35.4 pF |
| J6 plus hypothetical 4.7 kΩ each on J4 and J5 | 1,903 Ω | 1.524 mA | 400.0 / 186.1 pF |
| J6 plus hypothetical 2.2 kΩ each on J3–J5 | 683 Ω | **4.245 mA** | 400.0 / 400.0 pF |

The [TI rise-time calculation](https://www.ti.com/lit/an/slva689/slva689.pdf#page=3) caps both columns at 400 pF. The strongest case exceeds the 3 mA reference even at 100 kHz. The [INA231 input LOW limit](https://www.ti.com/lit/ds/symlink/ina231.pdf#page=5) is 0.4 V. The [MCP23017 SDA output specifications](https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/MCP23017-Data-Sheet-DS20001952.pdf#page=4) do not guarantee that level at 3.3 V for the assembled load. Check each driver against all receivers, including ground offsets. Verify actual resistor values, voltages, line capacitance, rise times and backfeed with either rail off. No pull-up selection or hardware acceptance follows from the scenarios.

### Nominal Remote heat clearances

The tagged SCAD blocks are visual placeholders. The calculations use their front-view rectangles and the candidate 100 × 75 mm carrier at (0, +3) mm. They give minimum planar distances only.

| Pair | Nominal planar gap |
| --- | ---: |
| Carrier to battery | 5.5 mm |
| Carrier to charge/protection block | 29.7 mm |
| Carrier to converter block | 9.2 mm |
| Carrier to distribution block | 10.1 mm |
| Battery to charge/protection block | 11.5 mm |
| Battery to converter block | 11.5 mm |
| Battery to distribution block | 11.5 mm |

The rotated 24 × 38 mm converter at (65.5, −62) clears the lower keys in plan. The distribution and charge blocks are at (−68.5, −50) and (−68.5, −74). The assumed one-piece battery occupies 84 × 42 × 42 mm at Z = 7–49 mm on the [removable tray](../../../Remote/New_Handheld_Remote/MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md#prototype-parts-and-assembly). Its mounting ears leave only 2.5 mm to the adjacent blocks. The USB opening starts at Z = 52.25 mm, giving 3.25 mm of nominal vertical separation above the pack. Check plug overhang, cable bends, protection board, restraint, wiring and actual part heights. These envelope checks cannot establish airflow, insulation, hot spots or cell temperature.

Run `python -B module_power_review.py` for the screening report and `python -B module_power_review.py --test` for the portable tests. The default logic-source state remains unknown.

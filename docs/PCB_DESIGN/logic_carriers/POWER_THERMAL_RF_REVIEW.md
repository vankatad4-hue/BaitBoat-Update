# Logic-carrier power, thermal and RF review

Review date 2026-12-15. These are planning calculations for the Boat and Remote logic carriers. Sonar remains frozen. Motor and solenoid loads, EKM014 logic, charging, and other off-carrier branches are excluded. The totals cannot size the full Boat battery or establish runtime.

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

The [Remote placement preview](remote/placement_study.svg) shows candidate coax corridors as cyan dashed lines. Direct center-to-exit lines cross the joystick envelopes, so the proposed routes pass along their inner sides. The nRF and E22 routes are 84.1 mm and 87.6 mm in plan from module centers to antenna openings. The audit checks a 2 mm padding on each side against the nominal obstacles and shell. These lengths are not cable order lengths. Actual connector locations, depth, bend radius, antenna spacing, coax loss and strain relief remain unverified. Run `python -B rf_layout_audit.py --remote-plan` to repeat the check.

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

H7 VCC depends on the H8 selection in the reference schematic. Confirm the exact board revision and select and verify 3V3 before connecting H7 VCC to carrier J1.1. A 5 V selection could apply 5 V to the carrier's 3V3_LOGIC rail. Leave J1.1 disconnected until the selection, polarity, and spare capacity are established.

The reference board lists an 800 mA regulator. Its total rating does not establish available external current. The planning gate requires at least 125 mA of verified spare 3.3 V capacity after onboard loads, plus verified sequencing and backfeed behavior. Check the I²C voltage domains and pull-ups as well. If capacity is insufficient, review a separate regulated supply and an isolated J1.1 connection. Never join regulator outputs.

J14 must feed a verified 5 V input on the Waveshare board through an appropriate adapter. Do not connect 5 V to the single-cell battery connector. The 1S4P pack, charger and converters remain external and unselected. Confirm input protection, charging behavior and low-battery operation against the actual parts.

### Boat supply and USB

J9, J10 and J11 use separate regulated inputs. JP1 carries the DevKit's assumed 0.750 A load. Open JP1 before connecting USB to the DevKit and verify the full power sequence against the [Espressif guide](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/hw-reference/esp32s3/user-guide-devkitc-1.html). JP1 only opens the 5 V link. Radio, GNSS and I/O paths can still backfeed. Check those paths before powering either source. Confirm the exact socket and jumper ratings and converter protection.

### Nominal Remote heat clearances

The tagged SCAD blocks are visual placeholders. The calculations use their front-view rectangles and the candidate 100 × 75 mm carrier at (0, +3) mm. They give minimum planar distances only.

| Pair | Nominal planar gap |
| --- | ---: |
| Carrier to battery | 8.5 mm |
| Carrier to charge/protection block | 29.5 mm |
| Carrier to converter block | 24.6 mm |
| Carrier to distribution block | 9.5 mm |
| Battery to charge/protection block | 8 mm |
| Battery to converter block | 10 mm |
| Battery to distribution block | 8 mm |

Moved the distribution placeholder from (0, −35) to (−65, −50) mm to clear the carrier in plan. The placement check also screens the power blocks against the nominal shell and neighboring envelopes. Check the actual distribution board depth, wiring route and strain relief, especially where wiring crosses the battery zone. The SCAD blocks do not establish component heights, thermal contact, airflow, insulation or temperature limits. Verify the actual converter hot spots, battery separation, display flex and antenna clearances in the assembled enclosure. No physical thermal clearance or temperature has been validated.

Run `python -B module_power_review.py` for the screening report and `python -B module_power_review.py --test` for the portable tests. The default logic-source state remains unknown.

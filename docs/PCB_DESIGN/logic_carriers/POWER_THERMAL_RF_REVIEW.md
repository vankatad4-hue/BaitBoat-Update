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

Both PCBs have four copper layers. The original trace-only ground routing has been supplemented with an In2 GND pour. Existing signal traces interrupt that layer, so it remains a partial ground reference. The filled areas are 4,768.5 mm² on Boat and 5,977.4 mm² on Remote, each with five outlines. KiCad reports no unconnected items or DRC violations. The pour uses solid connections for through-hole pads and thermal relief for SMD ground pads. Review solderability and the stackup with the assembler.

The actual CAD includes 0.25 mm neck-down segments on supply and ground nets, up to 1.75 mm per segment in this revision. Most supply segments are 0.50 mm. The ground paths are branched, and the reported total lengths are not series path lengths. Check the current carried by each shared segment, via, connector contact and return path before release.

For illustration, a 100 mm one-way, 0.50 mm wide, 35 µm copper trace at 20 °C has about 0.0985 Ω resistance. An equally long and wide return doubles that to about 0.197 Ω. At 1 A the pair would drop about 0.197 V and dissipate about 0.197 W. A 0.25 mm trace has twice the resistance per unit length. These examples exclude vias, contacts and temperature rise. Actual copper thickness is unconfirmed. This calculation does not establish safe current or temperature rise.

Review return-path continuity and routing before fabrication. Consider a dedicated ground layer and wider shared supply paths, then rerun the routing and parity checks. Check heat sources and enclosure temperature at maximum realistic load, low battery, and the intended ambient range. Record input/output voltages, ripple, branch current, converter and connector temperatures, and the hottest accessible enclosure surface after thermal stabilization. Set acceptance limits from the exact component, battery and enclosure specifications. No temperatures have been measured.

## RF layout

The Boat PCB has a nominal antenna rule area at x=59.5–70.0 mm and y=7.6–26.4 mm. The audit checks its tracks, vias and pads on the carrier. The DevKit socket and antenna orientation remain subject to exact module confirmation. Espressif recommends at least 15 mm housing clearance around the PCB antenna in all directions. The current CAD does not establish that clearance in the enclosure.

Remote radio modules and the Waveshare board are connected by harnesses. Their antenna locations and keepouts are outside the carrier's geometry. The carrier has no designed RF feedline. Verify the exact module antenna connectors, coax bend and strain relief, separation from batteries and switching converters, and the final ground return arrangement. Check Wi-Fi and nRF coexistence at 2.4 GHz and test both radio links in the assembled enclosure. Verify regional radio settings and antenna gain before transmitting. RF performance remains unmeasured.

## Verification

Run `python -B power_budget.py` for the calculation and `python -B power_budget.py --test` for its tests. Run `python -B rf_layout_audit.py` with KiCad Python to inspect the actual boards. The `--test` option runs portable geometry tests. The CI workflow runs the portable tests. KiCad ERC, DRC and parity checks remain documented in the [carrier README](README.md).

Sources for published references and design guidance include [Waveshare display specifications](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3), [Ebyte E22-900T22S specifications](https://www.ebyte.com/product/1587.html), [Olimex DCDC6-16-TO5](https://www.olimex.com/Products/Power-Supply/Modules/DCDC6-16-TO5/), [Pololu D24V10F3](https://www.pololu.com/product/2830/specs), and [Espressif PCB layout guidance](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/pcb-layout-design.html).

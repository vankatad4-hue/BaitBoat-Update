# Flytec logic-carrier review drafts

Sonar development is frozen. The previous [combined Boat/Sonar concept](../FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md), [netlist](../SONAR_SHIELD_NETLIST_R1.csv) and [mechanical trial](../combined_fit_trial/README.md) remain available for a future upgrade. No sonar connections are included in these drafts. Motor and solenoid drivers and their load connectors are excluded.

## Files and scope

- [Boat KiCad project](boat/Boat_Logic_Carrier.kicad_pro), [schematic](boat/Boat_Logic_Carrier.kicad_sch), [PCB](boat/Boat_Logic_Carrier.kicad_pcb), [assembly preview](boat/assembly_preview.svg) — 77 × 79 mm provisional four-layer logic carrier with a nominal S3 DevKit socket pair.
- [Remote KiCad project](remote/Remote_Logic_Carrier.kicad_pro), [schematic](remote/Remote_Logic_Carrier.kicad_sch), [PCB](remote/Remote_Logic_Carrier.kicad_pcb), [assembly preview](remote/assembly_preview.svg) — 100 × 75 mm provisional four-layer carrier for cabled modules and controls.
- [BOM](BOM.csv) lists candidate PCB parts and DNP positions. [Harness schedule](HARNESS.csv) gives every carrier connector pin, its candidate endpoint and the evidence level. The [carrier model](carrier_model.py) and [endpoint review](engineering_audit.py) generate the tables.
- [Generator](generate.py) creates the draft CAD using KiCad Python and standard KiCad footprints. [Ground pour](ground_pour.py) adds the interrupted In2 GND reference. [Review tool](review.py) checks the tables, exports and compares schematic pin nets, and runs KiCad ERC, DRC and schematic parity. [Engineering audit](engineering_audit.py) checks firmware crosswalks, connector keying, defaults and nominal CAD geometry.
- [Remote placement study](remote/placement_study.svg) and [stack audit](remote_stack_audit.py) compare the carrier with the R6.4 face concept. The study assumes a stacked display and carrier.
- The [power, thermal and RF review](POWER_THERMAL_RF_REVIEW.md) records provisional budgets, copper observations and open release gates. [Power calculations](power_budget.py) and the [RF layout audit](rf_layout_audit.py) reproduce the findings.
- The [shared-path review](shared_path_review.py) checks the isolated 5 V branch with JP1 removed, then models the loaded paths with the link fitted. [Power routing](power_routing.py) reserves both Boat 5 V networks before routing other nets.
- The [module power review](module_power_review.py) screens contact currents, [Boat sensor supplies and pull-ups](POWER_THERMAL_RF_REVIEW.md#boat-sensor-feeds-and-i2c), [Remote I²C line loading](POWER_THERMAL_RF_REVIEW.md#shared-i2c-lines) and nominal power-zone clearances from the Remote SCAD.
- The [Remote RF plan](rf_layout_audit.py) checks provisional coax corridors against the enclosure envelopes. The [placement preview](remote/placement_study.svg) shows the proposed routes.

The schematics describe carrier interconnections. Module internals, power conversion, protection and charging are external. Header pin numbers are **carrier-side assignments**. Make and verify adapter harnesses against the purchased modules before connection. They do not assert that a module has the same pin order.

## Connections to review

### Boat

- J1 and J2 are the two DevKit socket rows. Carrier J1 corresponds to DevKit J1 and carrier J2 to DevKit J3 in the [R20 crosswalk](../../../Boat/docs/BOAT_R20_GPIO_RESOURCE_CROSSWALK.csv). Unused positions are explicitly unconnected. The EN position goes only to TP9.
- J3 is the M100 PRO adapter, J4 the GY-91, J5 the INA231 and J6 the MCP23017. The optional M100 compass bus requires confirmation on the actual module. All I²C devices share SDA/SCL. R3/R4 are unpopulated pull-up positions pending bus measurement.
- J7 is the nRF adapter and J8 the E22 adapter. R1 holds CE low and R2 pulls CSN high. The adapter cables must match the actual radio pinouts and voltage levels.
- J9, J10 and J11 accept separately regulated 5V_MAIN, 3V3_RF and 3V3_SENSOR. Their candidate keys are VH, XH and PH respectively. [JP1](POWER_THERMAL_RF_REVIEW.md#boat-j9-margin-study) now sits beside J9 with pad 1 at (10, 64.25) mm. KiCad shows 1.69 mm between their front courtyards. A trial 6 × 4 mm shunt centred on the pin pair leaves only 0.225 mm to the C1 courtyard. Verify shunt size, extraction clearance and the mated J9 cable before assembly. Disconnect power, open JP1 and isolate the signal harnesses before USB service.
- GPIO21, GPIO47 and all motor/solenoid signals remain unconnected here. GPIO47 must not be connected to 3.3 V peripherals without verifying its voltage domain. No Boat output is enabled by this design.

### Remote

- Keep J1 and J14 unplugged. The original J1 harness carries the Waveshare I²C bus with the supply cavity empty. J14 is reserved for a proposed USB-C adapter. The [standalone source alternative](POWER_THERMAL_RF_REVIEW.md#standalone-remote-usb-c-source) would require a new J1 adapter, separate power source and isolation review.
- J2/J3 carry joystick axes and use different PH/ZH keys to prevent left/right swaps. J8 carries the filtered ADS1115 inputs. R1–R4 and C1–C4 are provisional 1 kΩ / 100 nF filters. Strap ADS1115 ADDR to SDA for the firmware’s 0x4A address.
- J4/J5 carry the switch contacts to ground. J6 adapts the eleven button inputs to MCP23017 0x20, GPA0–3 for Menu/Calibration/Home/STOP and GPB0–6 for the seven right-bank inputs. J7 adapts MCP23017 0x21, GPA0 for nRF CE and GPA4 for OK. Configure addresses and internal pull-ups on the modules. Lights and Speed are input events only and have no Boat output on this carrier.
- J10 adapts SC18IS606 at 0x28 to the nRF SPI signals. Its PH key differs from the XH key on J8. SS0 is CSN, SS1 stays with the EVB EEPROM and SS2 stays unconnected. CE comes from J7, with R5 holding it low. R6 pulls CSN high.
- J11 adapts SC16IS750 at 0x48 to the E22. GPIO0/1/2/3 are M0/M1/AUX/NRST respectively. J12 is the E22 harness. TX names mean host transmit and connect to the E22 receive input. Verify the bridge clock, address straps, logic levels and reset defaults.
- J13 accepts regulated SYS_5V, 3V3_RF and 5V_E22 with common ground. The one-piece 1S4P pack, charger, protection and regulators remain external. R7/R8 are optional I²C pull-ups.

## Cable labels and mating housings

The [BOM](BOM.csv) lists one candidate cable housing for each of the 23 JST headers. The [harness schedule](HARNESS.csv) repeats the housing and label for each circuit. Mark both ends before routing. Use the PCB pin 1 marker and verify continuity to the intended endpoint with power disconnected. Mating-face and wire-entry views are mirrored.

| Housing | Boat | Remote | Why each cable needs a label |
| --- | --- | --- | --- |
| VHR-8N | J8 | J12 | Pins 5–8 are NRST, AUX, M0, M1 on Boat and M0, M1, AUX, NRST on Remote. Keep these E22 harnesses separate. |
| XHP-4 | J4, J5, J6 | J1 | Boat pins 3–4 are SCL, SDA. Remote uses SDA, SCL. Pin 1 connects different 3.3 V domains. Keep Remote J1.1 disconnected pending H8 and supply verification. |
| VHR-2N | J9 | J14 | Boat receives 5 V here. The original Remote proposal would feed a USB-C source adapter. Keep J14 unplugged. |
| VHR-7N | J7 | J9 | The nRF carrier pin order matches. Verify the module ends separately. |

### Wire directions and clearances

The [schedule](HARNESS.csv) records the intended flow and voltage domain at each carrier plug. For switch contacts, flow describes the logical input rather than the pull-up current. The signal peer is the pad at the other end of each point-to-point connection. The four joystick axes include their 1 kΩ series resistors. Supply rails, returns, the held J1.1 contact and the shared I²C bus have no single peer. The audit checks 13 Boat and 27 Remote signal paths. For example, Remote STOP at J4.5 runs to J6.8 and then the candidate expander GPA3. Verify with all sources disconnected.

Coordinates use the **PCB component-side view** in millimetres, with the origin at the upper left. X increases right and Y increases down. All 23 vertical JST headers have pin 1 on the left. The KiCad audit compares each pad to its scheduled position within 0.01 mm and checks the footprint side. This threshold compares design data only. When viewing the Remote from the display side, mirror X because the carrier components face the rear shell.

| JST vertical header | Pitch (mm) | Mated height above PCB (mm) | With trial wire exit (mm) |
|---|---:|---:|---:|
| [VH](https://www.jst.com/wp-content/uploads/2021/08/eVH.pdf#page=1) | 3.96 | 16.5 | 26.5 |
| [XH](https://www.jst.com/wp-content/uploads/2025/06/eXH.pdf#page=2) | 2.5 | 9.8 | 19.8 |
| [PH](https://www.jst.com/wp-content/uploads/2025/06/ePH.pdf#page=1) | 2.0 | 8.0 | 18.0 |
| [ZH](https://www.jst.com/wp-content/uploads/2021/01/eZH.pdf#page=1) | 1.5 | 5.6 | 15.6 |

The last column assumes 10 mm of straight wire beyond the housing. The [Remote study](remote_stack_audit.py) uses these heights to check the rear floor. Confirm actual wire bend radius, latch access, service slack, routing and strain relief separately. Carrier header height excludes the inline service pair and the far-end module connector.

### Candidate crimp contacts

The carrier ends have 133 cavities. The schedule allocates 132 contacts, leaving **Remote J1.1 empty** while the Waveshare supply remains unresolved. The count excludes spares, module ends, DevKit sockets and JP1. No carrier wiring is released for assembly.

| JST drawing | Contact | Qty | Allowed AWG | Allowed insulation OD (mm) | Proposed AWG / OD (mm) |
| --- | --- | ---: | --- | --- | --- |
| [VH](https://www.jst.com/wp-content/uploads/2021/08/eVH-new.pdf#page=2) | SVH-21T-P1.1 | 44 | 22–18 | 1.7–3.0 | 22 / 1.80 ±0.05 |
| [XH](https://www.jst.com/wp-content/uploads/2025/06/eXH.pdf#page=3) | SXH-001T-P0.6 | 70 | 28–22 | 0.9–1.9 | 26 / 1.00 ±0.05 |
| [PH](https://www.jst.com/wp-content/uploads/2021/08/ePH-new.pdf#page=2) | SPH-002T-P0.5S | 14 | 30–24 | 0.8–1.5 | 26 / 1.00 ±0.05 |
| [ZH](https://www.jst.com/wp-content/uploads/2021/01/eZH-new.pdf#page=2) | SZH-002T-P0.5 | 4 | 28–26 | 0.8–1.1 | 26 / 1.00 ±0.05 |

These two stranded-wire sizes are planning choices. Confirm conductor area, insulation tolerance, cable length, voltage drop and [tooling for the exact terminal packaging](https://www.jst.com/wp-content/uploads/2025/12/eCRIMPING_MACHINES_AND_TOOLS.pdf). Check crimp height, retention and continuity on samples. Do not crimp a thin factory pigtail into a VH terminal outside its range. Plan a separate transition where the module cable needs finer wire. Labels cannot physically prevent a swap.

### Module cable transitions

The [schedule](HARNESS.csv) gives a transition, a mating status and a check for each of the 133 positions on the 23 cables. **All plugs remain on hold.** The contact counts apply only to the carrier ends. Keep the 3.3 V cavity empty on Remote J1 and the whole plug disconnected, including its data lines.

| Cable | Proposed module end | Check before mating |
| --- | --- | --- |
| Boat J3 | Preserve the [M100 PRO six-pin SH1.0 cable](https://www.hglrc.com/products/hglrc-m100-pro-gps) and use a separate transition to VH | Identify the actual terminals and cable order. The [JST SH example](https://www.jst.com/wp-content/uploads/2025/06/eSH.pdf#page=2) accepts AWG 32–28 and 0.4–0.8 mm insulation, outside the selected VH range. Verify both sides of any transition. |
| Boat J4 and J5 | Separate XH leads to the GY-91 and INA231 | Match actual headers, supply input and bus levels. Keep the battery sense lead separate. |
| Boat J6 | Retain the six-wire PH2.0 lead for [Waveshare H3 or H4](https://files.waveshare.com/upload/5/54/MCP23017-IO-Expansion-Board-Schematic.pdf#page=1) | Map J6 pins 1, 2, 3, 4 to module pins **1, 2, 4, 3**. Pin 3 on J6 carries SCL. Insulate unused INTA and INTB individually. |
| Remote J6–J8 and J10 | Split each harness across the named headers | Check orientation on each branch and continuity through the STOP input and both ADC axes per stick. |
| Boat J9–J11, Remote J2–J5 and J13–J14 | Nine [inline service pairs](#inline-service-pairs) have candidate housings, contacts and circuit assignments | The exact regulator, control and display adapter terminations still require part drawings and fit checks. |

Use the per-pin schedule for radio adapters. Check pin orientation, module revision, wire size, polarity and continuity with all sources disconnected. The cable label cannot prevent a physically compatible swap.

### Inline service pairs

These are **unverified, internal wire-to-wire connections**. Each pair joins a short tail from the existing JST board plug to a separate lead for the control, regulator or display adapter. The proposal keeps the female contacts on the supplying side, including the carrier side of switch inputs with pull-ups. Label both halves with the cable ID. Use the vendor circuit 1 marks and connect carrier pin *n* through circuit *n* on both halves. Leave every listed spare empty on **both** halves.

| Cable | Carrier tail housing | Module tail housing | Circuits starting at 1 in order | Empty |
| --- | --- | --- | --- | --- |
| BOAT-J9 | 43020-0201 | 43025-0200 | 5V_MAIN, GND | None |
| BOAT-J10 | XARR-03VF | XAP-03V-1 | 3V3_RF, GND | 3 |
| BOAT-J11 | PNIRR-03VF | PNIRP-03V-S | 3V3_SENSOR, GND | 3 |
| REMOTE-J2 | PNIRP-05V-S | PNIRR-05VF | 3V3_LOGIC, GND, LX, LY | 5 |
| REMOTE-J3 | XAP-07V-1 | XARR-07V | 3V3_LOGIC, GND, RX, RY | 5–7 |
| REMOTE-J4 | PNIRP-10V-S | PNIRR-10VF | GND, Menu, Calibration, Home, STOP | 6–10 |
| REMOTE-J5 | XAP-11V-1 | XARR-11V | GND, left/right hopper, left/right hook, Lights, Speed, Back, OK | 10–11 |
| REMOTE-J13 | 43020-0401 | 43025-0400 | GND, SYS_5V, 3V3_RF, 5V_E22 | None |
| REMOTE-J14 | 43645-0200 | 43640-0201 | SYS_5V, GND | None |

The [schedule](HARNESS.csv) gives each contact by side. Its added 34 service circuits use **18 housings and 68 contacts** beyond the board-end BOM. The counts exclude spares, optional retainers and the module terminations. Each tail assumes the same proposed wire gauge and insulation tolerance through the service connection. Recheck both crimps if the actual wire differs.

| Drawing and housing family | Socket contact | Pin contact | Qty of each | Proposed wire | Screened insulation OD |
| --- | --- | --- | ---: | --- | --- |
| Molex Micro-Fit 3.0 [43025](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/salesdrawingpdf/430/43025/430250200_sd.pdf) / [43020](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/salesdrawingpdf/430/43020/430200201_sd.pdf) dual row and [43645](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/salesdrawingpdf/436/43645/436450200_sd.pdf) / [43640](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/salesdrawingpdf/436/43640/436400201_sd.pdf) single row | [43030-0007](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/salesdrawingpdf/430/43030/430300010_sd.pdf) | [43031-0007](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/salesdrawingpdf/430/43031/430310007_sd.pdf) | 8 | AWG 22 | [1.42–1.85 mm for tool 63819-0000](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/applicationtoolingspecificationpdf/638/63819/ATS-638190000-001.pdf#page=1) |
| [JST XA 2.5 mm XAP / XARR](https://www.jst.com/wp-content/uploads/2025/06/eXA-WW.pdf#page=2) | SXA-001T-P0.6 | SXAM-001T-P0.6 | 15 | AWG 26 | 0.8–1.9 mm |
| [JST PNI 2.0 mm PNIRP / PNIRR](https://www.jst.com/wp-content/uploads/2025/06/ePNI-WW.pdf#page=2) | SPND-002T-C0.5 | SPNI-002T-P0.5 | 11 | AWG 26 | 0.76–1.5 mm |

The new pairs each have a distinct combination of pitch, row count and total positions, including unfilled positions. The generator also checks these against the existing JST board plugs and the known six-pin SH and PH leads. This design trades extra housing width for separation. Check clearance for the XARR-07V and XARR-11V panel locks, routing and strain relief before freezing any cable length. Verify latch engagement and rejection of incorrect mates on unpowered samples. No seal, current capacity, moisture protection or physical fit has been qualified.

The original carrier plugs can still be interchanged as shown in the [swap table](#cable-labels-and-mating-housings), particularly the two VHR-2N ends on BOAT-J9 and REMOTE-J14. Plan to secure each board tail in its own enclosure and disconnect at the service pair. Keep the wiring on hold until the original plug risks, module ends and backfeed paths have been checked.

**Service clearance checks.** The [PNI receptacle drawing](https://www.jst.com/wp-content/uploads/2025/06/ePNI-WW.pdf#page=3) gives B widths of 8, 12 and 22 mm respectively for Boat J11 and Remote J2 and J4. The [mated PNI reference](https://www.jst.com/wp-content/uploads/2021/08/ePNI2.pdf#page=1) is 21.35 mm long. The [XA drawing](https://www.jst.com/wp-content/uploads/2025/06/eXA-WW.pdf#page=2) gives B widths of 10, 20 and 30 mm for Boat J10 and Remote J3 and J5. The latter two have panel-lock layout dimensions D of 23.7 and 33.7 mm. The largest mated XA reference length shown is 26.7 mm. For Boat J9 and Remote J13 the [dual-row Micro-Fit drawing](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/salesdrawingpdf/430/43025/430250200_sd.pdf) shows 24.77 mm mated length. These are individual reference dimensions. Check the actual mating and withdrawal envelopes before assigning locations. The single-row J14 needs its own wire-to-wire drawing check if retained.

**Keep the power options separate.** Counts above cover the original held harness. The [standalone USB-C study](POWER_THERMAL_RF_REVIEW.md#standalone-remote-usb-c-source) omits J14 entirely, leaves J13.2 empty on both tails and needs a redesigned J1 adapter. This would remove three service circuits from the original cable list. No adapter or revised purchasing list is released. Confirm source capacity, CC behavior, cable, backfeed isolation and the selected port against the [Waveshare standard board](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3). Never feed 5 V to the display's [J5 single-cell connector](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/ESP32-S3-Touch-LCD-4.3-Sch.pdf#page=1).

## Adapter endpoint evidence

The schedule uses carrier-side pin numbers. **Vendor pad**, **Vendor header** and **Vendor schematic** identify locations in the linked manufacturer documents. **Vendor PCB reference** gives the header and pad from the specific board layout linked below. **Seller drawing** applies only to the named listing. **Signal label** identifies a functional endpoint whose connector position remains unverified. **Project role only** describes the endpoint beyond a proposed service pair. Its final module contact and pin remain open. The project DevKit crosswalk remains a candidate pending board inspection.

- **Boat J8 and Remote J12 remain on hold.** The [E22-900T22S pad decision](#e22-900t22s-pad-decision) leaves **module pad 3 isolated**. Both **carrier pin 3** positions carry host TX to module RXD pad 22.
- Boat J7 and Remote J9 use the [Sirius i5344 / 11020025 seller drawing](https://www.sirius-pcb.com/download/YTozOntzOjY6Im9iamVjdCI7czo4OiJwcm9kdWN0cyI7czo5OiJmaWxlX3R5cGUiO3M6OToiZG9jdW1lbnRzIjtzOjc6ImZpbGVfaWQiO3M6NToiMjIxNjYiO30%3D#page=2). In the drawing's top view, carrier positions 1–7 go to 2, 1, 5, 6, 7, 4, 3 respectively. Leave IRQ 8 unused. Verify pin 1 and the antenna connector on each module.
- Remote J10 splits across two headers on the [NXP SC18IS606-EVB, UM11666 tables 1–4](https://www.nxp.com/docs/en/user-manual/UM11666.pdf#page=5). J10.1–4 go to JP2 pins 5, 4, 6, 3. J10.5–8 go to JP1 pins 2, 3, 4, 7. Confirm all three JP3 links before reset. [Figure 4 in the SC18IS606 datasheet](https://www.nxp.com/docs/en/data-sheet/SC18IS606.pdf#page=7) gives 7-bit 0x28 for A2–A0 low, with write byte 0x50. Review JP4 pull-ups against the complete bus and verify JP5 pins 1–2 are linked for normal operation. Exclude JP1.5 (CS2) and JP1.6 (CS1 for the onboard EEPROM).
- The [HGLRC M100 PRO](https://www.hglrc.com/products/hglrc-m100-pro-gps) lists a 3.6–5.5 V input, UBX at 115200 baud, a QMC5883L and a six-pin SH1.0 cable. Verify the cable order and I²C voltage before connecting it. Host GNSS TX connects to module RX.
- Boat J4.1 goes to **VIN** on the [Ardboard GY-91](https://www.ardboard.com/index.php?product_id=512&route=product/product). Its 3V3 pin is a regulator output. Check regulator headroom with the 3.3 V sensor supply. J5 targets an [INA231](https://www.ti.com/lit/ds/symlink/ina231.pdf#page=20) at 0x40 with A0/A1 low for voltage monitoring only. J6 targets the [Waveshare 15391](https://www.waveshare.com/mcp23017-io-expansion-board.htm) at 0x27. Adapt the four carrier wires by label to the six-pin PH2.0 lead, leaving INTA and INTB unused.
- Remote J6/J7 use the [Adafruit #5346 PCB](https://github.com/adafruit/Adafruit-MCP23017-PCB/blob/main/Adafruit%20MCP23017%20GPIO%20Expander.brd) as a reference. JP5 carries power and I²C. JP2 and JP6 carry GPA and GPB respectively. Use 3.3 V at VIN on both. The reviewed PCB connects SDA/SCL directly to IC1 despite the [guide's level shifting description](https://learn.adafruit.com/adafruit-mcp23017-i2c-gpio-expander/pinouts). Leave A0–A2 open for J6 at 0x20. Close only the lowest address bit on J7 for 0x21.
- Remote J8 references the [Adafruit #1085 STEMMA QT layout](https://github.com/adafruit/ADS1X15-Breakout-Board-PCBs/blob/master/Adafruit%20ADS1115%20ADC%20STEMMA%20QT.brd). The [default 0x48](https://learn.adafruit.com/adafruit-4-channel-adc-breakouts/pinouts) conflicts with J11. The proposed local link is JP2.5 ADDR to JP2.4 SDA for 0x4A. Leave SJ1 open. Verify the header revision and address in isolation. Keep A+ clear of VIN and all analog inputs within the supply limits even at ±4.096 V gain.
- For ADDR=SDA, [TI section 7.5.1.1 and table 7-2](https://www.ti.com/lit/ds/symlink/ads1115.pdf#page=20) require at least 100 ns of SDA low hold after SCL falls. Verify that separately from the [rise-time estimate](POWER_THERMAL_RF_REVIEW.md#shared-i2c-lines).
- **Keep Remote J1 unplugged.** The [Waveshare standard-board schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/ESP32-S3-Touch-LCD-4.3-Sch.pdf) and [FAQ](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3/FAQ) describe H7/H8. H8 also sets the external pull-up voltage on SDA and SCL. Leave J1.1 empty and verify 3.3 V, capacity, sequencing and backfeed before mating the cable.

### E22-900T22S pad decision

Use the [Ebyte E22-T manual, section 3.1, PDF pages 9–10](../../datasheets/PDF/EBYTE_E22-900T22S-V2_Manual.pdf#page=9) for the provisional UART T22S breakout. Its [revision log](../../datasheets/PDF/EBYTE_E22-900T22S-V2_Manual.pdf#page=50) identifies **document revision 2.0, 2026-11-11** and a dimensional drawing update. The [manufacturer download](https://www.cdebyte.com/pdf-down.aspx?id=4217) matched the checked-in PDF byte for byte. The document revision does not identify the hardware revision in hand.

The manual explicitly designates pad 3 NC. The [earlier T22S V2.2 reference](https://www.ebyte.com/Uploadfiles/Files/2024-1-19/20241191732171010.pdf#page=8) and [Ebyte product table](https://www.ebyte.com/product/1587.html) agree. The [global pin table](https://www.cdebyte.com/products/E22-900T22S/2) instead lists pad 3 as GND. Leave the land electrically isolated in the draft. Do not add a trace, via, ground fill connection, test lead or jumper to it.

| Module pad numbers | Provisional breakout treatment |
|---|---|
| 2, 8, 11, 13, 14, 15, 16, 19, 26 | Only these nine pads share the breakout ground. The cable return is carrier pin 2. |
| 3–7 | Leave unconnected. Pads 6 and 7 may be used for factory programming. |
| 9, 10, 17, 18 | Omitted from the T22S pin table. Do not infer extra connections from the numbering. |
| 12 | Antenna path only, excluded from the eight-wire harness. |
| 1, 20, 21, 22, 23, 24, 25 | RESET, M0, M1, RXD, TXD, AUX, VCC respectively. Check the different carrier orders in the [schedule](HARNESS.csv). |

The [vendor downloads](https://www.cdebyte.com/products/E22-900T22S/4) include a family [PCB library](https://www.cdebyte.com/pdf-down.aspx?id=2167) and a [3D reference](https://www.cdebyte.com/Uploadfiles/Files/2023-8-17/2023817940279734.zip). The STEP model spans 26 × 16 × 2.5 mm and dates to 2023-08-16. It predates the revised drawing and excludes a breakout and installed coax. Neither file establishes the electrical net on pad 3 of a purchased assembly.

Verify the exact UART T22S marking, revision and breakout schematic. Exclude T22D, T30S and SPI modules. With all supplies disconnected, check the unpopulated breakout for an isolated pad 3 and continuity of all nine ground lands to the return. If the breakout already ties pad 3 to ground or the module revision differs, keep it disconnected until the vendor confirms that combination. A continuity reading through a populated module cannot establish the bare board routing.

### Remote J11 clock and address

The [NXP SC16IS750](https://www.nxp.com/docs/en/data-sheet/SC16IS740_750_760.pdf#page=18) uses the oscillator divided by 16, the prescaler and the UART divisor. Startup verifies the divide-by-one setting, divisor bank, latch values and return to 8N1 before enabling the FIFO. Register readback cannot identify the oscillator.

| Oscillator | Divisor at 9600 baud | Build selection |
| --- | ---: | --- |
| 1.8432 MHz | 12 | Existing default |
| 14.7456 MHz | 96 | Add `-DFLYTEC_SC16IS750_XTAL_HZ=14745600UL` to the Remote build flags only for a matching board |

The [SparkFun BOB-09981 v1.3 design](https://github.com/sparkfun/SC16IS750_Breakout/tree/v_1.3/Hardware) is a 14.7456 MHz reference. Divisor 12 on that board gives 76,800 baud. The older 12.288 MHz version is outside the two supported clock profiles. Its VIN regulator path needs separate review. Do not assume J11.1 at 3.3 V can feed VIN and deliver 3.3 V at the IC. No breakout has been confirmed for assembly.

Verify 3.3 V supply and logic, I²C/SPI high and both address straps high for 7-bit 0x48 ([NXP address table](https://www.nxp.com/docs/en/user-manual/UM11988.pdf#page=8), write byte 0x90). Check the IC's IRQ pull-up to 3.3 V (1 kΩ per [NXP table 2](https://www.nxp.com/docs/en/data-sheet/SC16IS740_750_760.pdf#page=9)) even though J11 polls the bridge. Confirm exposed GPIO0–3 and reset defaults. UART TX goes to E22 RXD and UART RX receives E22 TXD. Confirm the actual header order before crimping the far end. The clock setting leaves the RF activation gates unchanged.

## Review and release gates

These are engineering drafts. Confirm the exact purchased boards, connector mating parts and pin 1 orientation, pin voltage domains, bus pull-ups, current/thermal margins and power sequencing. Verify the connector current ratings, trace widths, copper weight, wire gauge, protection and fuse with the selected loads. Supply and return traces include 0.80 mm and 0.50 mm runs and 0.25 mm neck-downs with no current rating assigned here. Check module heights, USB access, antenna clearances, mount holes and enclosure fit in 3D. The Boat body outline and antenna reserve are nominal. Remote modules are represented by harnesses.

The Boat H1 position was moved away from the nominal DevKit body. The geometry audit assumes a 6 mm screw head without a washer and checks the PCB courtyards. In the [Remote stack](../../../Remote/New_Handheld_Remote/MECHANICAL/REMOTE_INTERNAL_LAYOUT_R6_3.md), the Waveshare touch model extends 16.9 mm behind the glass. The carrier sits at (0, +3) mm and starts 30 mm inward from the panel. Its 1.6 mm board plus an 18 mm component allowance reach 49.6 mm. The tallest connector plus the trial wire exit reaches 58.1 mm, leaving 5.4 mm to the inner rear floor. The planar power-aperture gap is 5.5 mm. Verify the actual components, fasteners, cabling, antenna clearance and battery restraint before fabrication.

Reference dimensions come from the [Waveshare documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3), the [Espressif pin guide](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/hw-reference/esp32s3/user-guide-devkitc-1.html) and the [R6.4 concept review](../../../Remote/New_Handheld_Remote/MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md). Physical revisions and assumed clearances still need confirmation.

Both boards have routed copper on four layers and an interrupted In2 GND pour. Review return paths and RF/EMC behavior before fabrication. No battery, charger, switching regulator, actuator driver, sonar AFE or transducer circuit is included. Remote STOP remains a software request and does not provide an independent physical cutoff.

## Reproduce checks

Use KiCad 10. Run from the repository root in PowerShell, adjusting the installation path if necessary.

```powershell
$bin = "$env:LOCALAPPDATA\Programs\KiCad\10.0\bin"
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\review.py --cli "$bin\kicad-cli.exe"
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\engineering_audit.py
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\test_engineering_audit.py
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\remote_stack_audit.py
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\power_budget.py
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\power_budget.py --test
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\rf_layout_audit.py
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\rf_layout_audit.py --test
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\rf_layout_audit.py --remote-plan
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\shared_path_review.py
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\shared_path_review.py --test
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\module_power_review.py
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\module_power_review.py --test
```

The check uses temporary reports and leaves the designs unchanged. Add `--write-previews` to the KiCad review command to refresh the assembly SVGs after a successful check. Use `review.py --contracts-only` for the portable table and firmware checks without KiCad. To regenerate after editing the model, run `generate.py` with KiCad’s `python.exe`, then `review.py --write-tables`, then repeat the check. The generator replaces the generated CAD and project files, so retain any manual changes separately. Set `FLYTEC_KICAD_FOOTPRINTS` if the standard library is in a nonstandard location.

The KiCad 10.0.8 review checks 106 Boat and 131 Remote schematic/model pins. The engineering audit independently inspects board pad nets, values, library footprint IDs, population flags, BOM exclusions, copper layer count, board thickness, courtyards and nominal screw clearance. The portable tests change each pin and each population flag individually to verify detection. The [enclosure workflow](../../../.github/workflows/build-remote-cad-r6_4.yml) also runs `remote_stack_audit.py --mesh-dir <export directory>` on the exported ASCII STL files. These checks establish CAD consistency. Module fit, current capacity and electrical operation still need physical verification.

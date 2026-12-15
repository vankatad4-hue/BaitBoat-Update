# Flytec logic-carrier review drafts

Sonar development is frozen. The previous [combined Boat/Sonar concept](../FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md), [netlist](../SONAR_SHIELD_NETLIST_R1.csv) and [mechanical trial](../combined_fit_trial/README.md) remain available for a future upgrade. No sonar connections are included in these drafts. Motor and solenoid drivers and their load connectors are excluded.

## Files and scope

- [Boat KiCad project](boat/Boat_Logic_Carrier.kicad_pro), [schematic](boat/Boat_Logic_Carrier.kicad_sch), [PCB](boat/Boat_Logic_Carrier.kicad_pcb), [assembly preview](boat/assembly_preview.svg) — 77 × 79 mm provisional four-layer logic carrier with a nominal S3 DevKit socket pair.
- [Remote KiCad project](remote/Remote_Logic_Carrier.kicad_pro), [schematic](remote/Remote_Logic_Carrier.kicad_sch), [PCB](remote/Remote_Logic_Carrier.kicad_pcb), [assembly preview](remote/assembly_preview.svg) — 105 × 92 mm provisional four-layer carrier for cabled modules and controls.
- [BOM](BOM.csv) lists candidate PCB parts and DNP positions. [Harness schedule](HARNESS.csv) gives every carrier connector pin in numbered order. [Model](carrier_model.py) is the source for both tables and the CAD generator.
- [Generator](generate.py) creates the draft CAD using KiCad Python and standard KiCad footprints. [Review tool](review.py) checks the tables, exports and compares schematic pin nets, and runs KiCad ERC, DRC and schematic parity.

The schematics describe carrier interconnections. Module internals, power conversion, protection and charging are external. Header pin numbers are **carrier-side assignments**. Make and verify adapter harnesses against the purchased modules before connection. They do not assert that a module has the same pin order.

## Connections to review

### Boat

- J1 and J2 are the two DevKit socket rows. Carrier J1 corresponds to DevKit J1 and carrier J2 to DevKit J3 in the [R20 crosswalk](../../../Boat/docs/BOAT_R20_GPIO_RESOURCE_CROSSWALK.csv). Unused positions are explicitly unconnected. The EN position goes only to TP9.
- J3 is the M100 PRO adapter, J4 the GY-91, J5 the INA231 and J6 the MCP23017. The optional M100 compass bus requires confirmation on the actual module. All I²C devices share SDA/SCL. R3/R4 are unpopulated pull-up positions pending bus measurement.
- J7 is the nRF adapter and J8 the E22 adapter. R1 holds CE low and R2 pulls CSN high. The adapter cables must match the actual radio pinouts and voltage levels.
- J9, J10 and J11 accept separately regulated 5V_MAIN, 3V3_RF and 3V3_SENSOR. JP1 links 5V_MAIN to the DevKit 5 V pin. Open JP1 before connecting USB if the host or DevKit can also supply that rail. Check the actual board’s power path before powering either source.
- GPIO21, GPIO47 and all motor/solenoid signals remain unconnected here. GPIO47 must not be connected to 3.3 V peripherals without verifying its voltage domain. No Boat output is enabled by this design.

### Remote

- J1 carries the Waveshare I²C bus and its verified 3.3 V logic reference. J14 carries regulated system power to the verified Waveshare input. Do not feed both power paths until the exact board’s power architecture is checked.
- J2/J3 carry joystick axes. J8 carries the filtered ADS1115 inputs. R1–R4 and C1–C4 are provisional 1 kΩ / 100 nF filters. Strap ADS1115 ADDR to SDA for the firmware’s 0x4A address.
- J4/J5 carry the switch contacts to ground. J6 adapts the eleven button inputs to MCP23017 0x20, GPA0–3 for Menu/Calibration/Home/STOP and GPB0–6 for the seven right-bank inputs. J7 adapts MCP23017 0x21, GPA0 for nRF CE and GPA4 for OK. Configure addresses and internal pull-ups on the modules. Lights and Speed are input events only and have no Boat output on this carrier.
- J10 adapts SC18IS606 at 0x28 to the nRF SPI signals. SS0 is CSN, SS1 stays with the EVB EEPROM and SS2 stays unconnected. CE comes from J7, with R5 holding it low. R6 pulls CSN high.
- J11 adapts SC16IS750 at 0x48 to the E22. GPIO0/1/2/3 are M0/M1/AUX/NRST respectively. J12 is the E22 harness. TX names mean host transmit and connect to the E22 receive input. Verify the bridge clock, address straps, logic levels and reset defaults.
- J13 accepts regulated SYS_5V, 3V3_RF and 5V_E22 with common ground. J14 supplies only the verified Waveshare power input. The one-piece 1S4P pack, charger, protection and regulators remain external. R7/R8 are optional I²C pull-ups.

## Review and release gates

These are engineering drafts. Confirm the exact purchased boards, connector mating parts and pin 1 orientation, pin voltage domains, bus pull-ups, current/thermal margins and power sequencing. Verify the connector current ratings, trace widths, copper weight, wire gauge, protection and fuse with the selected loads. The 0.5 mm supply traces are provisional and have no current rating assigned here. Check module heights, USB access, antenna clearances, mount holes and enclosure fit in 3D. The Boat body outline and antenna reserve are nominal. Remote modules are represented by harnesses, so the 105 × 92 mm outline still needs an enclosure fit review.

The board has routed copper on four layers and no continuous ground planes. Review return paths and RF/EMC behavior before fabrication. No battery, charger, switching regulator, actuator driver, sonar AFE or transducer circuit is included. Remote STOP remains a software request and does not provide an independent physical cutoff.

## Reproduce checks

Use KiCad 10. Run from the repository root in PowerShell, adjusting the installation path if necessary.

```powershell
$bin = "$env:LOCALAPPDATA\Programs\KiCad\10.0\bin"
& "$bin\python.exe" -B .\docs\PCB_DESIGN\logic_carriers\review.py --cli "$bin\kicad-cli.exe"
```

The check uses temporary reports and leaves the designs unchanged. To regenerate after editing the model, run `generate.py` with KiCad’s `python.exe`, then `review.py --write-tables`, then repeat the check. The generator replaces the generated CAD and project files, so retain any manual changes separately. Set `FLYTEC_KICAD_FOOTPRINTS` if the standard library is in a nonstandard location.

The 2026-12-15 KiCad 10.0.8 review passed for both drafts. Boat had 106 matching schematic/model pins and Remote had 131. Each reported zero ERC, DRC, unconnected or schematic-parity violations. This establishes CAD consistency only. It does not validate the modules, physical fit, current capacity or electrical operation.

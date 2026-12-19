# Remote internal placement and display carrier

## Detachable display mount for the R6.4 layout

The [bezel and rear support](../CAD/Remote_Display_Carrier_Mount.scad) are separate fit-study parts. The front opening is larger than the touch module. A stepped bezel provides a front lip and a removable U-shaped support locates the module from behind. Four corner lands on this support carry the logic PCB. No holes are assumed in the display itself.

The [Waveshare standard 4.3-inch touch board](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3) measures 106.1 × 67.8 mm in plan. Use the touch version only. The 10 mm installed depth, glass edge, usable window, contact lands and port clearance are assumptions pending inspection. The [carrier model](../../../docs/PCB_DESIGN/logic_carriers/carrier_model.py) and [KiCad layout](../../../docs/PCB_DESIGN/logic_carriers/remote/Remote_Logic_Carrier.kicad_pcb) define the provisional PCB and its four M3 holes.

All coordinates below are in millimetres, viewed from the front. The standalone mount uses Z = 0 at the **inner face of the front panel**. Positive Z points toward the operator. Translate this datum to the panel's installed position in the main shell.

| Interface | Nominal geometry | Fit check |
|---|---|---|
| Window and bezel | Center (0, 7). The 107.2 × 71.2 insert enters the 108 × 72 panel opening. The clear aperture grows from 100 × 62 to about 105 × 67. | 0.4 clearance per straight side. The lip overlaps the assumed display outline by 3.05 on each side and 2.9 at top and bottom. Verify the visible image and edge touch response. |
| Glass and rear lands | Display occupies Z −10 to 0. Bezel contact plane +0.35. Support pads at −10.45. | Allow 0.35 front and 0.45 rear for compliant nonconductive pads at installed thickness. Check that they bear only on approved surfaces, clear of components, antenna, flex and glass edges. |
| Detachable anchors | Four Ø3.4 through holes at X ±58 and Y −23, +34. The columns span the 15 mm from the panel to the PCB seats. | Use separate M3 through bolts with washers and rear nuts. The nominal grip is 20.5 before hardware. Check thread engagement, tool access and RF clearance. The columns must carry the clamp load. |
| Carrier supports | PCB center (0, 3), outline 100 × 75. Mounting centers X ±46.5 and Y −31, +37 give a 93 × 68 pitch. The Ø2.5 printed pilots lie under the Ø3.2 board holes. | Fit-test M3 pilot preparation in the chosen material. A 5 mm under-head screw through a 1.6 mm board projects 3.4 into a 4.55 mm land. Check actual stack and stop short of the display side. No thread strength is assumed. |
| Installed stack | PCB base at −15 with populated envelope to −34.6, leaving nominally 5 between PCB and display outside the lands. | Check solder tails, insulation and fastener heads. The nearest numbered reverse-side pad bounding box in the current layout is TP1, about 1.14 from the projected support contact. This excludes solder, tolerances and hardware. |
| Enclosure and service | Combined X ±62 and Y −35 to +44. Power hole starts at Y +46. A cradle edge at Y −37.5 leaves 2.5 below the support. | The lower center stays open over X ±40. Side posts leave a window between Y −18 and +29 from the panel to the 10.45-deep spine. Verify both USB ports, plug shell, strain relief, SD access and cable bend before choosing a service route. |

### Fit and removal sequence

1. With the module and power disconnected, dry-fit the bezel and support against the bare panel. Check hole alignment and confirm that all four posts seat independently of the display. Start with a dummy display block.
2. Check the real board revision against the [manufacturer resources](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3/Resources-And-Documents). Confirm pad contact, glass height, Wi-Fi antenna region and service cable orientation. Change the lands or spacers if any component would carry pressure.
3. Fit the front and rear pads, then secure the retainer evenly. Confirm the module stays located without bowing. Route and strain-relieve cables while the carrier is removed. Keep the unverified J1 harness unplugged.
4. Fit the carrier with its connector side facing the rear shell. Verify access to every connector and check the gap to the battery cradle before closing the shell. Remove the carrier screws first to service the display without loosening the front anchors.

### Mesh checks

From the CAD directory, export `Remote_Display_Carrier_Mount.scad` with `part="bezel"` or `part="support"`. The bezel prints face down and the support prints with the four PCB lands down. The orientation preserves the X/Y hole pattern.

| Print | Bounds X × Y × Z | Expected mesh |
|---|---|---|
| Bezel | 124 × 74 × 5.15 | One closed surface with five openings, including the display aperture |
| Support | 124 × 79 × 15 | One closed surface with eight openings, four through bolts and four carrier pilots |

Check all centers and rim samples against the coordinates above. The open lower cable path must remain unobstructed. STL continuity and nominal CAD clearances do not validate print accuracy, display retention, protection against water, wiring or thermal performance.

## Historical R6.3 placement plan

**Historical coordinates below.** Use the [current placement drawing](../../../docs/PCB_DESIGN/logic_carriers/remote/placement_study.svg) and [R6.4 fit review](REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md) for updated dimensions. The main enclosure SCAD measures Z from the outer rear surface. Verify the actual components before assembly.

## Layout diagram and CAD view
- [R6.3 internal layout SVG](../CONCEPT/RENDER_R6_3/Remote_Internal_Layout_R6_3.svg)
- CAD source has an `internal` visualization mode showing provisional envelope blocks.

## Coordinate reference
Use the R6.3 CAD origin at the enclosure center; X is left/right, Y is up/down on the front view, Z is depth from the front face. Front controls are already placed in R6.3.

## Component zones
| Zone | Planned placement | Notes |
|---|---|---|
| Touch controller | Directly behind display, centered | Waveshare ESP32-S3-Touch-LCD-4.3; board/cable/connector clearance to be verified |
| Left joystick module | Behind left joystick opening, near (-108,+66) | Keep ADC wiring away from RF feed and switching-power traces |
| Right joystick module | Behind right joystick opening, near (+108,+66) | Same module type preferred |
| Primary radio | Upper-left interior, antenna feed to left/top exit | nRF24L01+ PA/LNA; SPI/control harness; keep coax short |
| Backup radio | Upper-right interior, antenna feed to right/top exit | E22-900T22S 868 MHz version; safety-only link; separated from primary |
| Battery | Lower-center compartment | 1S4P 18650 pack; exact holder/pack dimensions and protection arrangement TBD |
| Charging/protection | Lower bridge near USB-C | Pack BMS/protection is assumed external to carrier only after its exact pack is selected; charger must be specified separately |
| Power conversion | Lower-right or lower-center side zone | 1S input boost/regulation rails; converter thermal and current capability TBD |
| Button wiring | Side banks routed along side walls | Keyed connector harness; release controls use independent GPIO/logic lines |
| USB-C service | Lower bridge opening | Mechanical fit and cable strain relief must be checked |

## Preliminary zone coordinates and placeholder footprints
All values are CAD envelope estimates, in mm; center coordinates use the front-view X/Y convention.

| Module | Center (X,Y) | Placeholder envelope (W×H) |
|---|---:|---:|
| Waveshare touch display/controller board | (0, +7) | actual board 106.1×67.8; reserve envelope 108×72 (tight provisional) |
| Left joystick module | (-108, +66) | 36×36 |
| Right joystick module | (+108, +66) | 36×36 |
| nRF24 PA/LNA | (-123, +25) | 42×26 |
| E22-900T22S backup radio | (+126, +23) | 26×16 (module only; connectors/feed clearance additional) |
| 1S4P pack | (0, -61) | 84×36 |
| Charger/protection | (-65, -74) | 30×20 |
| DC/DC converter | (+71, -71) | 38×24 |
| Power distribution | (0, -35) | 30×12 |

The display and E22 module dimensions are from manufacturer documentation; other blocks remain **not measurements of selected products**. Some zones may overlap the display-board, battery or switch/connector envelopes; this layout is only a placement study. Full collision checks require exact parts and 3D dimensions.

## Power architecture and manufacturer references
- [Preliminary power architecture/load budget](../ELECTRICAL/REMOTE_POWER_ARCHITECTURE_PRELIM_R6_3.md)
- Waveshare official documentation lists the 4.3-inch touch board as 106.1×67.8 mm, 5V input and 450mA power draw; board includes a 1-cell battery interface and charge/boost manager. [Official documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3)
- Ebyte E22-900T22S module is 26×16 mm, 2.7–5.5V supply, 3.3V UART logic, and up to 150mA TX current at 22dBm. [Manufacturer manual](https://www.ebyte.com/Uploadfiles/Files/2024-4-12/2024412165254103.pdf)

## Preliminary stack-up strategy
- Touchscreen/controller PCB sits immediately behind the display window.
- Joystick assemblies are placed behind their apertures; provide fastener and stick travel clearance.
- Battery is retained in a removable cradle at the lower center, with cell insulation and mechanical restraint.
- Radio modules are kept near their antenna exits and away from converter inductors, battery-current wiring, and display flex cables.
- Power and high-current battery/charging paths remain on one side/lower zone; low-level ADC, SPI, and button signals route separately.
- Antennas and connectors must not be blocked by battery, metal fasteners, or grip structures.

## New fit risks from R6.4 component shortlist
- KY-023/HW-504-style joystick candidates are commonly 34–40 mm wide and 26–39 mm tall, with stick travel and wiring extending beyond the PCB. The 36×36 placeholder is undersized/unverified; use a minimum 40×40 mm envelope until exact part selected.
- The provisional antenna exits at X=±112, Y=82 overlap the upper area of the joystick-module envelopes centered at X=±108, Y=66. **Potential collision** between joystick body/fasteners and antenna hardware; reposition antenna exits or joystick assemblies after exact modules are chosen. Do not print the shell for assembly yet.
- New component shortlist: [R6.4 component shortlist](../ELECTRICAL/COMPONENT_SELECTION_SHORTLIST_R6_4.md).

## Electrical/mechanical checks before final CAD
- Decide the rail architecture from the 1S4P pack: boost/regulation, display-board input, RF supply filtering, and current capacity must be calculated before choosing converter footprints.
- The charge/protection block shown is not a finished charger or BMS design; the exact pack configuration and protection/charging solution remain open.

## Final fit-check list
1. Obtain exact dimensions, connector locations, and mounting patterns for the display board, joysticks, nRF PA/LNA, E22, USB-C/charger, converter, and battery pack.
2. Check both radio antennas' physical clearance and RF isolation. A single dual-band antenna is not assumed.
3. Confirm battery-cell configuration, pack protection, charging current/temperature sensing, and safe enclosure ventilation/thermal limits.
4. Confirm PCB/cable bend radii, connector access, joystick full travel, release-key guards, and assembly/service sequence.
5. Build an internal CAD layout with collision/clearance checks only after dimensions are confirmed.

**No internal components are considered fixed or manufacturing-ready in this revision.**

## R6.4 user layout update

- The [removable tray](REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md#prototype-parts-and-assembly) fits one provisional 84×42×42 mm 1S4P pack. Verify the actual protected pack, connector and strap clearances.
- The current face layout is a left 1×4 utility column (Menu, Calibration, Home, STOP), a right 2×4 action bank (four separate releases, Lights, Slow/Fast, OK, Back), central screen, upper-corner joysticks, top Power key and USB-C access.
- R6.4 antenna exits are at X=±70 mm, Y=+78 mm. The nominal cable routes in the placement study still require actual connector locations, bend radii and Waveshare Wi-Fi clearance.
- The [menu policy](../../source/menu_joystick_navigation.h) supports left-stick navigation. Check travel, touch, neutral handback and STOP together on the assembled Remote.
- See [R6.4 concept and fit review](./REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md) and [R6.4 concept preview](../CONCEPT/RENDER_R6_4/Remote_Front_Concept_R6_4.svg).


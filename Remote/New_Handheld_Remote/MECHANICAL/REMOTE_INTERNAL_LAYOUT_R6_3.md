# Remote internal placement and display carrier

## Detachable display mount for the R6.4 layout

Use the [standard Waveshare ESP32-S3-Touch-LCD-4.3, SKU 25948](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3) and its [manufacturer STEP archive](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/ESP32-S3-Touch-LCD-4in3_3D_Drawing.zip). The drawing is dated 2023-12-13. Compare it to the purchased revision before relying on a connector location. The other screen variants have different hardware.

**Use a matching face, bezel, four angled bridges and support frame from one export.** The [mount](../CAD/Remote_Display_Carrier_Mount.scad) places the carrier at depth 30. The earlier 15 mm seat overlaps the four-pin header by 1.9 mm. Earlier M3 anchor rows at Y +34 or +37 do not align with this frame.

Dimensions below are in millimetres, viewed from the front. X increases right and Y increases up. Depth increases toward the rear from the inside face of the panel. Convert model points as X = STEP X − 0.05, Y = STEP Y + 9.47 and depth = 4.8 − STEP Z. The main enclosure's rear-floor Z is 66.5 minus depth. The SCAD display mock shows selected feature envelopes for inspection.

| Interface | Geometry | Check |
|---|---|---|
| Display | Manufacturer's nominal touch outline 106.1 × 67.8. STEP assembly bounds 106.1 × 68.2613 × 16.9 including protrusions. | The 108 × 72 face window at (0, 7) clears the modeled outline. The separate 107.2 × 71.2 bezel step has 0.4 per edge and a 100 × 62 clear opening. Verify edge touch and the visible image. |
| Display bosses | Four SMTSO-M2_5-4ET seats at X ±49, Y −23 and +37, depth 12.5. | Fit four bridges through Ø2.9 holes. Each flange occupies depths 12.5–16.5. Verify the actual thread and usable engagement before choosing screw lengths. The 0.35 space ahead of the glass is provisional. No hard clamp on glass or components. |
| Face and frame | Four Ø3.4 anchors at X ±58, Y −26 and +40. Each bridge has a 5.7 wide web and Ø6.8 lands with a nominal 1.7 radial wall around the M3 bore. | M3 through bolts with nominal grip 35.5 before washers and nuts. Check the upper corner clearances. The frame runs from depth 16.5 to 30. Screw heads on the inner bosses must clear the frame. |
| [Logic carrier](../../../docs/PCB_DESIGN/logic_carriers/remote/Remote_Logic_Carrier.kicad_pcb) | 100 × 75 PCB at (0, 3), thickness 1.6. Four Ø3.2 holes at X ±46.5, Y −31 and +37 over Ø2.5 printed pilots. | Test M3 pilot preparation in the chosen material. A 5 mm screw through the board projects 3.4 into a 4.55 land before hardware tolerances. The projected land is about 1.14 from TP1 before solder and fastener allowances. |
| Rear wiring | 14 vertical JST positions, component face at depth 31.6. The tallest mated housings reach 48.1. | The trial straight 10 mm wire exit ends at 58.1. This leaves 5.4 to the floor at 63.5. Verify crimp tails, strain relief and actual bend radii. See the [pin schedule](../../../docs/PCB_DESIGN/logic_carriers/HARNESS.csv). |
| H7 four-pin header | Left edge X −52.473 to −47.473, Y +3.732 to +13.732. Rear depth 16.9. | A centered trial plug and lead envelope 6 across X, 10 along Y and 10 rearward leaves 3.1 to the carrier and just 0.527 to the left spine at X −53.5. A 7-wide housing with the same reach fails the 0.5 minimum. Confirm the HY2.0 4P plug, adapter, release access and solder tails. Keep Remote J1 and J14 unplugged. |
| USB-C | Right-side TYPE_C1 and TYPE_C2 near Y +8.064 and +28.034, envelope mid-depth 9.72. | The upper trial plug clears the sloping web by 1.04 and the outer column by 2.39. On a split face the lower plug leaves 0.97 behind a 3 thick bar with a trial Ø6 fastener envelope projecting 2.5. A 3 projection would leave only 0.47. |
| SD and Wi-Fi | MicroSD socket at X −36.855 to −20.755, Y +23.514 to +38.517. U9 occupies X +14.823 to +32.823 and Y +15.474 to +40.974. | Check card ejection and removal with the lid open. Verify the antenna keep-out with the real PCB, cables and screen. The depth test cannot establish RF performance. |

The [USB-IF Type-C Compliance Document, revision 2.0, Table B-1](https://www.usb.org/sites/default/files/USB%20Type-C_Compliance%20Document_rev_2_0.pdf#page=52) gives the full-featured plug overmold cross-section used here, 12.35 wide × 6.50 high. The [placement study](../../../docs/PCB_DESIGN/logic_carriers/remote/placement_study.svg) reserves this full section over a trial 16 mm projection from each socket face when checking printed parts, joysticks and coax. The upper envelope leaves about 8.07 mm to the right joystick. The checks reserve 0.5 local clearance and 2 mm around planned coax centerlines.

**A flush full-size overmold would hit the display PCB.** The socket faces at X +52.805 and +52.934 sit behind the PCB edge at +53.009. A solid intersection of the flush trial rectangles with the STEP board gives 3.94 and 1.33 mm³ of overlap respectively. For the trial fit, allow 0.75 of exposed mating shell before the shoulder, within the 16 total projection. This leaves at least 0.50 to the full display bound at X +53.05. Confirm actual insertion depth, boot, bend radius, nut and thread projection. The lower-wall service slot needs a separate cable route. Port names in the STEP do not determine the powered port.

### Assembly and service

1. Start with an unpowered mock-up. Face the bezel outward, check all anchors and keep pressure off the glass. Fit each short end over a factory seat. Rotate its long column 9 mm outboard and 3 mm toward the nearest top or bottom edge, about 18.4° from horizontal. The screw pitch is 9.487 mm.
2. Secure the display to the bridges first. Dry-fit the frame against the bridges with all four columns seated. Check the display cable, SD card and USB plug with the carrier removed. The [power review](../../../docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#standalone-remote-usb-c-source) describes a separate external source candidate. Its converter and isolator have no approved enclosure placement.
3. Secure the face stack with the four through bolts. Then attach the logic carrier with the JST connectors facing the rear shell. Check the cradle gap, cable exit, tools and button travel before closing. For removal, isolate power, support the display and reverse the sequence.

### Reproduce the fit checks

The [geometry audit](../../../docs/PCB_DESIGN/logic_carriers/remote_stack_audit.py) uses the recorded STEP dimensions without external dependencies in CI. For a fresh extraction, unpack the manufacturer's archive outside the checkout. Use Python 3.11 with `cadquery-ocp-novtk==8.0.1.1.0` on its import path. From the repository root run

```text
python -B docs/PCB_DESIGN/logic_carriers/remote_stack_audit.py --waveshare-step <path-to-esp32-s3-touch-lcd-4_3.stp> --mesh-dir <extracted-CAD-package>
```

The STEP SHA-256 is `d535d0e3b561c8f3d45a39f51eb2f1210d5e1d4875d104c339eb33e190a161c2`. The reader checks the transformed assembly, sockets, module, battery connector, four boss seats and the bounds of 691 other component instances against the four bridge flanges. It rejects a different STEP revision for review. These are geometric checks on the manufacturer's reference, with no manufactured tolerances, flex deformation, electrical validation or waterproofing claim.

| Print | Bounds X × Y × height | Quantity |
|---|---|---|
| Bezel | 124 × 74 × 5.15 | 1, outer face down |
| Bridge | 16.29 × 6.8 × 16.5 | 4, rear bearing face down |
| Carrier support | 124 × 79 × 13.5 | 1, PCB seats down |

The packaged exploded rear view separates the parts for clarity. Blue is the bare carrier outline, amber is the support frame, turquoise marks the four bridges and green is the simplified display module. Fasteners, wiring and pads are excluded.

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
- The Ebyte E22-900T22S reference body is 26 × 16 mm. Allow additional space for the actual breakout, antenna and cable. Use the [current 155 mA TX planning figure](../../../docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#power-assumptions) and [leave module pad 3 isolated](../../../docs/PCB_DESIGN/logic_carriers/README.md#e22-900t22s-pad-decision).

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


# Remote Concept and Fit Review R6.4

**Design review only.** Use the [current SCAD](../CAD/Flytec_Remote_Enclosure_R6_3.scad) and [placement study](../../../docs/PCB_DESIGN/logic_carriers/remote/placement_study.svg) for dimensions. The older [display-aperture run](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47876426336) predates the rear and control corrections. CAD checks do not approve a full enclosure print.

## Concept comparison

The original `CONCEPT/Flytec_Remote_Concept_Reference.jpg` is a useful ergonomic direction: wide landscape body, raised screen bezel, corner joystick pods, a distinct power key above the screen, side button banks, upper antenna mounts, USB-C at the lower bridge and shaped hand grips. It is an illustration, not a dimensioned part drawing. Its stated 480×272 screen and battery details do not describe the selected Waveshare 800×480 controller, so those callouts must not carry forward as hardware specifications.

The selected R6.4 concept keeps the 4.3-inch landscape screen, two joysticks, central top power key, revised physical banks, lower USB access and separate antennas. The single-piece 1S4P pack is assigned to one lower/central removable bay, not the grips. This arrangement is viable as a concept, but the current shell parameters do not yet support a fit or print decision.

## User-selected control layout and current CAD revision

- The user has now specified a left **1×4** utility column (Menu, Calibration, Home, STOP) and a right **2×4** action bank (four separate releases, Lights, Slow/Fast speed, OK, Back). This supersedes older sketches showing either two 2×4 banks or two 4×2 banks. CAD, electrical crosswalk and button map have been updated to this 12-key proposal; touch input remains available.
- STOP is kept as an immediate dedicated action; Back handles navigation/release cancel. This avoids making an emergency STOP conditional on a UI state. The right-bank top 2×2 retains the four independently guarded release controls and OK stays a separate MCP input.
- The [left-stick policy](../../source/menu_joystick_navigation.h) and [LVGL focus group](../../source/boat_ui.cpp) support menu navigation. Verify physical travel, neutral handback, STOP priority and touch operation with the assembled controls.
- Lights and Slow/Fast are connector/input positions only. Boat light outputs and an acknowledged, safe speed-profile command are not yet implemented; keep these actions unavailable until the separate Boat-side interface and safety policy exist.
- The full 310×209 mm face has a split alternative. The display, PCB and power button stay together on the central section. Both bulkheads are on the shoulder wings.

## Geometry findings from the R6.4 SCAD source

| Feature | Source dimensions / coordinates | Review |
|---|---|---|
| Outer face | W=310, H=209 mm | Too wide for a common 220 mm bed as one part; printer/build plate is not yet known. |
| Display opening | 108×72 mm centered at Y=+7 mm | A [removable bezel and support](REMOTE_INTERNAL_LAYOUT_R6_3.md) fit the 106.1 × 68.2613 × 16.9 mm vendor STEP envelope. Check the 100×62 clear window against the active area, ribbon, ports and edge touch. |
| Power aperture | Ø18 mm at (0,+55) | With the screen opening top at Y=+43 and the power radius 9 mm, the nearest edge gap is only about 3 mm. Increase the bridge or shift the power key after checking the actual switch body and finger clearance. |
| Joystick placeholder | 40×40×24 mm at X=±97, Y=+53 with Ø25 openings | The former centers at ±108, +66 put the outer body corners beyond the shell. Verify shaft travel, mounting screws, connector clearance and thumb reach. |
| Rear antenna exits | Ø8.6 mm at X=±70, Y=+78 | Both openings now cut through the 3 mm rear floor. The nearest joystick corner is about 4.3 mm beyond the aperture edge. Check the full washer, nut, connector and tool envelopes. |
| USB service slot | 15.5×8.5 mm at X=0, Z=56.5 | Bottom of opening at Z=52.25 leaves 3.25 mm above the nominal pack. Check the plug body and cable in the support's open lower passage. |
| Lower action keys | Ø16 OK and Ø14.2 Back | The earlier geometry repeated OK and omitted Back. The two openings are independent. Power and other moving caps appear only in the assembly visualization. |
| Release collars | R6.4 candidate OD=20 mm; pitch=22.5×22.5 mm | Adjacent decorative/guard rings have about 2.5 mm nominal spacing in the right 2×2 cluster. Switch-body dimensions and fingertip clearance still need measurement. |
| Body depth | Rear 66.5 mm + front 3.5 mm | Placeholder only. Battery, switches, SD/display connectors, board headers, joystick travel, USB-C plug, antenna bulkheads and screw heads need full-height envelopes. |
| Battery | One-piece 1S4P placeholder, 84×42×42 mm | This assumes a compact pack. Confirm the protected pack dimensions, insulation, connector exit and restraint before sizing the bay. |

## Prototype parts and assembly

**Unpowered fit study only.** Use dummy blocks for the display and battery. No approval for live wiring, charging, sealing or a production print. Keep Remote J1 and J14 unplugged. Dimensions are millimetres. Left and right are viewed from the front. The shell's Z origin is the outside rear surface.

| Option | STL parts and quantities | Flat footprint |
|---|---|---|
| Large printer | One each of `Front_Panel_R6_4` and `Rear_Shell_R6_4` | 310 × 209 each |
| Split alternative | One each of `front_left`, `front_centre`, `front_right`, `rear_left`, `rear_centre`, `rear_right` and **four** copies of `join_bar` | Wings 94.85 × 209, centres 139.7 × 197.65, bars 14 × 52 |
| Both options | One each of `bezel`, `support` and `tray`, plus **four** copies of `bridge` | 124 × 74, 124 × 79, 102 × 47 and 16.29 × 6.8 |
| Fit trials | Four `Fit_Coupon_*` files for buttons, joysticks, release guards, USB and clearance holes | Test these before the shells. Make separate pilot and strap trials for the chosen material. |

1. Choose one shell option. Centre each part individually on the bed at 100% scale in the supplied orientation. Preserve handedness. A 220 × 220 bed with a 5 mm border leaves only 1 mm total spare length for a wing. Check usable bed space, brim, supports, warping and clips in the slicer. Maximum part height is 66.5. Inspect overhangs at the USB slot, bezel lip and strap channels.
2. For the split version align the stepped edges at X ±70, stepping to ±60 above the joysticks. Leave a 0.30 joint gap. Fit two bars against the inside of each shell half at X ±70, Y −7.5. Trial sixteen M2.5 through bolts and nuts in Ø2.9 holes across the four bars. Check the 1 mm nominal gap between the front bars and display support. Test grip twist and shoulder flex before relying on the joints.
3. Use a matching bezel, face, support and **four** identical bridges from this export. The vendor model is 16.9 deep, with M2.5 seats at X ±49, Y −23 and +37, depth 12.5. Fit the inner holes to those seats. Angle each long column 9 outboard and 3 toward the nearest top or bottom edge, about 18.4° from horizontal. Align the four M3 through bolts at X ±58, Y −26 and +40. The nominal grip is 35.5 before washers and nuts. Verify thread engagement, the 0.35 front gap and the absence of pressure on glass and components. Seat the carrier 30 behind the panel with connectors toward the rear. Check the four Ø2.5 pilots at X ±46.5, Y −31 and +37.
4. The tray takes a single 84 × 42 × 42 dummy pack with 0.6 side allowance. Thread two trial 12 × 1 insulating straps through the 13 × 1.5 underside channels at X ±26 before fitting the tray at (0, −61). Allow 0.5 on each side and 0.5 in thickness. Keep folds and closures outside the channels. Trial four M2.5 fasteners through the external ears and floor at X ±47.5, Y −75 and −47. Keep metal outside the pack footprint. Seat the dummy at Z 7–49. Route a mock lead through the left relief. Check the protection board, insulation, strap closure, edge radii and cable movement. The nearest ear is only 2.5 from the power blocks.
5. Trial six lid screws through the Ø3.4 face holes into Ø2.5 blind pilots, 12 deep. Check material, thread engagement, tool access and bottoming before tightening. Check control travel and cables with the shell closed. For service, isolate all power, remove the lid, support the display assembly, disconnect the pack lead and release the straps. The four ear fasteners allow the entire tray to lift out.

Fasteners, pads, electronics, straps and moving controls are separate. The exploded rear view shows the carrier in blue, the U-shaped support in amber and the bridges in turquoise. The previews are illustrative.

Trial a straight USB-C plug with a 12.35 wide × 6.5 high overmold and 16 total projection from the socket. Allow 0.75 of exposed mating shell before the overmold begins. A flush shoulder would hit the display PCB. The upper plug leaves at least 1.04 to the angled bridge. The lower plug leaves 0.97 behind a split-panel bar with a Ø6 nut and thread envelope projecting 2.5. The lower-wall slot needs a separate cable route. A trial 6 × 10 H7 cable envelope projecting 10 behind the header leaves only 0.527 to the support spine. Check actual lead size, insertion, exit direction, strain relief and bend radius before closing. Keep Remote J1 and J14 unplugged.

## Export checks

The [CAD workflow](../../../.github/workflows/build-remote-cad-r6_4.yml) renders the triggering revision. It checks all 17 meshes for connected surfaces, paired triangle edges and through-opening counts. The probes check the 26 full face openings, seven rear openings, blind pilot floors, split panel seams, join bars, bezel, bridge land and web widths, support, both tray strap channels and return slots, bed spans and 23 coupon apertures. The joystick coupon uses a 32 mm pitch. The face has a 17.6 mm clear bore through each 18 mm release cutout due to the raised collar.

## Antenna and radio placement

- Keep the Waveshare board's onboard Wi-Fi antenna region clear of metalized coatings, conductive shielding, battery/cell ends, fasteners and crowded wiring; use the official board antenna keep-out and actual board orientation in CAD.
- Keep nRF24 2.4 GHz and E22 868 MHz feedlines short and mechanically strain-relieved. The enclosure must not force coax across joystick travel, the display flex cable or DC/DC inductors.
- The radio blocks are still approximate. Repositioning only the outer antenna hole without moving the matching radio block is not a complete routing solution.
- Use separate antenna connectors/bulkheads and label their bands. Verify approved antenna gain and the legal RF configuration for the operating region before release.

## Recommended next enclosure iteration

1. Retain the current user-selected one-column left utility group and 2×4 right action bank. Confirm the paper mock-up, including STOP reach and lower-row Back/OK separation.
2. Keep the two joysticks at the upper corners and central display/power arrangement, use the candidate shoulder antenna exits in CAD, and rework radio module locations/coax routes with the actual purchased radios.
3. Compare bezel and support contact points to the exact board revision. Check the visible screen and flex routing.
4. Validate joint stiffness with dummy loads. Inspect fastener heads and nut access at the base of each grip.
5. Add realistic internal envelopes for connectors, USB cable insertion, SD access, battery retention/protection, switch bodies, screw heads and joystick full travel.
6. Use the same-revision coupon set and verify the actual parts and printer before a full-size print.

## Inputs needed before manufacturing CAD can be signed

- Printer model and usable build volume, including bed clips and preferred print orientation.
- Exact Waveshare board revision, bezel/glass dimensions, hole pattern and USB/SD connector positions.
- Exact joystick assemblies, tactile/release switches, antenna bulkheads, radio breakouts, battery pack and USB-C cable dimensions.
- Exact 1×4/2×4 switch/legend hardware and confirmation of menu focus behavior against the existing physical scanner IDs.
- Exact 1S4P pack outer dimensions, connector exit, protection/BMS location and restraint needs. Treat it as one removable pack in a single battery bay; do not distribute cells among the grips.
- Material, nozzle, layer height, minimum wall/clearance and selected fasteners/inserts.

Until those inputs are measured and the conflicts above are corrected, treat R6.3 and the existing preview PNGs as concept assets only. Do not use the shell for a full enclosure print or claim antenna, hand-fit, button or board-clearance acceptance.


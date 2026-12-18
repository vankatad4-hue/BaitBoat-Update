# Remote Concept and Fit Review R6.4

**Design review only.** Use the [current SCAD](../CAD/Flytec_Remote_Enclosure_R6_3.scad) and [placement study](../../../docs/PCB_DESIGN/logic_carriers/remote/placement_study.svg) for dimensions. The older [display-aperture run](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47876426336) predates the rear and control corrections. CAD checks do not approve a full enclosure print.

## Concept comparison

The original `CONCEPT/Flytec_Remote_Concept_Reference.jpg` is a useful ergonomic direction: wide landscape body, raised screen bezel, corner joystick pods, a distinct power key above the screen, side button banks, upper antenna mounts, USB-C at the lower bridge and shaped hand grips. It is an illustration, not a dimensioned part drawing. Its stated 480×272 screen and battery details do not describe the selected Waveshare 800×480 controller, so those callouts must not carry forward as hardware specifications.

The selected R6.4 concept keeps the 4.3-inch landscape screen, two joysticks, central top power key, revised physical banks, lower USB access and separate antennas. The single-piece 1S4P pack is assigned to one lower/central removable bay, not the grips. This arrangement is viable as a concept, but the current shell parameters do not yet support a fit or print decision.

## User-selected control layout and current CAD revision

- The user has now specified a left **1×4** utility column (Menu, Calibration, Home, STOP) and a right **2×4** action bank (four separate releases, Lights, Slow/Fast speed, OK, Back). This supersedes older sketches showing either two 2×4 banks or two 4×2 banks. CAD, electrical crosswalk and button map have been updated to this 12-key proposal; touch input remains available.
- STOP is kept as an immediate dedicated action; Back handles navigation/release cancel. This avoids making an emergency STOP conditional on a UI state. The right-bank top 2×2 retains the four independently guarded release controls and OK stays a separate MCP input.
- Left-stick menu focus navigation is a required software feature, not yet implemented. In a menu, left-stick axes must be diverted from boat motion; on closing, require a neutral stick before drive control resumes. The touchscreen remains a full navigation alternative.
- Lights and Slow/Fast are connector/input positions only. Boat light outputs and an acknowledged, safe speed-profile command are not yet implemented; keep these actions unavailable until the separate Boat-side interface and safety policy exist.
- The source says the current face is 310×209 mm. A one-piece 310 mm-wide panel cannot fit a typical 220×220 mm printer bed. The next revision needs either a larger printer envelope or a deliberately split center panel and two grip/side parts with positive alignment and mechanical fasteners. The split must not load the display PCB or antenna connectors.

## Geometry findings from the R6.4 SCAD source

| Feature | Source dimensions / coordinates | Review |
|---|---|---|
| Outer face | W=310, H=209 mm | Too wide for a common 220 mm bed as one part; printer/build plate is not yet known. |
| Display opening | 108×72 mm centered at Y=+7 mm | The controller PCB envelope is 106.1×67.8 mm. The cutout is larger than the board outline, leaving no board-retaining lip in the current layout. Verify the real active glass/window, bezel and connector/flex clearance; add a separate bezel or rear support ledge. |
| Power aperture | Ø18 mm at (0,+55) | With the screen opening top at Y=+43 and the power radius 9 mm, the nearest edge gap is only about 3 mm. Increase the bridge or shift the power key after checking the actual switch body and finger clearance. |
| Joystick placeholder | 40×40×24 mm at X=±97, Y=+53 with Ø25 openings | The former centers at ±108, +66 put the outer body corners beyond the shell. Verify shaft travel, mounting screws, connector clearance and thumb reach. |
| Rear antenna exits | Ø8.6 mm at X=±70, Y=+78 | Both openings now cut through the 3 mm rear floor. The nearest joystick corner is about 4.3 mm beyond the aperture edge. Check the full washer, nut, connector and tool envelopes. |
| USB service slot | 15.5×8.5 mm at X=0, Z=54 | One lower sidewall opening replaces the front cutout and the cutter inside the hollow rear. Allow for the plug body, cable strain relief and the one-piece pack. |
| Lower action keys | Ø16 OK and Ø14.2 Back | The earlier geometry repeated OK and omitted Back. The two openings are independent. Power and other moving caps appear only in the assembly visualization. |
| Release collars | R6.4 candidate OD=20 mm; pitch=22.5×22.5 mm | Adjacent decorative/guard rings have about 2.5 mm nominal spacing in the right 2×2 cluster. Switch-body dimensions and fingertip clearance still need measurement. |
| Body depth | Rear 66.5 mm + front 3.5 mm | Placeholder only. Battery, switches, SD/display connectors, board headers, joystick travel, USB-C plug, antenna bulkheads and screw heads need full-height envelopes. |
| Battery | One-piece 1S4P placeholder, 84×42×42 mm | This assumes a compact pack. Confirm the protected pack dimensions, insulation, connector exit and restraint before sizing the bay. |

## Export checks

The [CAD workflow](../../../.github/workflows/build-remote-cad-r6_4.yml) renders the triggering revision. It checks the front, rear and all four fit coupons for connected surfaces, paired triangle edges and through-opening counts. Center and rim probes sample 16 face openings, both rear antenna bores, the bottom USB slot and 23 coupon openings. The joystick coupon uses a 32 mm pitch so the trials stay separate. The face has a 17.6 mm clear bore through each 18 mm release cutout due to the raised collar. These checks cover geometry only. Screen support, flex space, service access and actual component clearances remain open.

## Antenna and radio placement

- Keep the Waveshare board's onboard Wi-Fi antenna region clear of metalized coatings, conductive shielding, battery/cell ends, fasteners and crowded wiring; use the official board antenna keep-out and actual board orientation in CAD.
- Keep nRF24 2.4 GHz and E22 868 MHz feedlines short and mechanically strain-relieved. The enclosure must not force coax across joystick travel, the display flex cable or DC/DC inductors.
- The radio blocks are still approximate. Repositioning only the outer antenna hole without moving the matching radio block is not a complete routing solution.
- Use separate antenna connectors/bulkheads and label their bands. Verify approved antenna gain and the legal RF configuration for the operating region before release.

## Recommended next enclosure iteration

1. Retain the current user-selected one-column left utility group and 2×4 right action bank. Confirm the paper mock-up, including STOP reach and lower-row Back/OK separation.
2. Keep the two joysticks at the upper corners and central display/power arrangement, use the candidate shoulder antenna exits in CAD, and rework radio module locations/coax routes with the actual purchased radios.
3. Design a supported screen bezel and removable display retention that references the Waveshare board's measured PCB holes and visible glass, not a single oversized rectangular cutout.
4. Split the shell into print-bed-sized pieces if the printer is under 310 mm wide. Use alignment keys, captured inserts/bolts and load-bearing grip joins; keep the screen and controller on a rigid central section.
5. Add realistic internal envelopes for connectors, USB cable insertion, SD access, battery retention/protection, switch bodies, screw heads and joystick full travel.
6. Generate fresh front/rear/assembly/internal renders and fit coupons from the same SCAD revision. Check mesh closure and collisions, then verify dimensions against the purchased parts before a full-size print.

## Inputs needed before manufacturing CAD can be signed

- Printer model and usable build volume, including bed clips and preferred print orientation.
- Exact Waveshare board revision, bezel/glass dimensions, hole pattern and USB/SD connector positions.
- Exact joystick assemblies, tactile/release switches, antenna bulkheads, radio breakouts, battery pack and USB-C cable dimensions.
- Exact 1×4/2×4 switch/legend hardware and confirmation of menu focus behavior against the existing physical scanner IDs.
- Exact 1S4P pack outer dimensions, connector exit, protection/BMS location and restraint needs. Treat it as one removable pack in a single battery bay; do not distribute cells among the grips.
- Material, nozzle, layer height, minimum wall/clearance and selected fasteners/inserts.

Until those inputs are measured and the conflicts above are corrected, treat R6.3 and the existing preview PNGs as concept assets only. Do not use the shell for a full enclosure print or claim antenna, hand-fit, button or board-clearance acceptance.


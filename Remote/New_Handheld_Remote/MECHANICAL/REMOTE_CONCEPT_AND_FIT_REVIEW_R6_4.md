# Remote Concept and Fit Review R6.4

**Status:** design review; no print release. Hosted CAD workflow run [47873568385](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47873568385) successfully generated front/rear meshes, fit coupons and four previews from commit `d97f17db`. Inspecting that preview exposed a display-aperture bug: its centered cutter was positioned at Z=-0.1 instead of the front panel midpoint, leaving about 1.75 mm of material over the opening. The cutter has now been recentered through the full 3.5 mm panel; a fresh hosted render is pending. OpenSCAD is not installed locally. This result is a render/mesh generation check only, not a component-fit or print-release validation.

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
| Joystick placeholder | 40×40 mm centered at X=±108,Y=+66; front aperture Ø25 | Keep the 40 mm provisional body and add actual shaft travel, mounting screws, connector and cable-bend envelopes before finalizing. |
| Rear antenna exits | R6.3 source had Ø8.6 mm at X=±112,Y=+82; R6.4 candidate is X=±70,Y=+78 | The R6.3 holes were inside 40×40 mm joystick envelopes (X=±88..128,Y=46..86). The candidate shoulder exits clear the joystick block by about 13.7 mm from the nearest hole edge. This resolves the direct envelope collision, but the RF modules and coax routes still need re-placement and board Wi-Fi antenna keep-out review. |
| Release collars | R6.4 candidate OD=20 mm; pitch=22.5×22.5 mm | Adjacent decorative/guard rings have about 2.5 mm nominal spacing in the right 2×2 cluster. Switch-body dimensions and fingertip clearance still need measurement. |
| Body depth | Rear 66.5 mm + front 3.5 mm | Placeholder only. Battery, switches, SD/display connectors, board headers, joystick travel, USB-C plug, antenna bulkheads and screw heads need full-height envelopes. |
| Battery | One-piece 1S4P assembly in one lower/central bay | The 84×36 mm CAD block is only a placeholder. Measure the actual protected pack, connector exit and restraint/BMS before sizing the bay; never split this pack between grips. |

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


# Remote R6 CAD source and print package

- `Flytec_Remote_Enclosure_R6_3.scad`: R6.4 candidate face source. The older `Flytec_Remote_Enclosure_R6.scad` is historical.
- Current R6.4 proposal: left 1×4 utility column, right 2×4 action bank, separate top Power key, OK bottom-left / Back bottom-right, USB-C access and two candidate shoulder antenna exits.
- OK is a physical key within the bank but has a separate MCP23017 0x21 GPA4 input. Eleven other panel keys are scanned on MCP23017 0x20. The separate Power key is outside this count.
- Four right-bank top keys have preliminary guard collars and are independent hopper-left/right and hook-left/right controls.
- `part` modes: front, rear, buttons, assembly, internal.
- Current face requires 7 utility caps, 4 release caps, 1 OK cap and a separate Power key. Existing cap meshes may reflect older layouts.
- The [carrier placement study](../../../docs/PCB_DESIGN/logic_carriers/remote/placement_study.svg) shows the proposed 100 × 75 mm board behind the display. Depth and hardware clearances remain provisional.

**Not manufacturing-ready:** exact board/switch/joystick/one-piece 1S4P pack/radio dimensions, connector access, PCB mounting, RF clearance, battery restraint, charging/thermal design, CAD fit, tolerance, print bed, print orientation and STL export remain unvalidated. R6.4 source and concept preview do not replace a rendered/fit-checked enclosure. The source has not been validated with OpenSCAD in this workspace.


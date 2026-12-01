# Remote R6 CAD source and print package

- `Flytec_Remote_Enclosure_R6.scad`: parametric source.
- Current R6.4 proposal: left 1×4 utility column, right 2×4 action bank, separate top Power key, OK bottom-left / Back bottom-right, USB-C access and two candidate shoulder antenna exits.
- OK is a physical key within the bank but has a separate MCP23017 0x21 GPA4 input. Fifteen other keys are scanned on MCP23017 0x20.
- Four right-bank top keys have preliminary guard collars and are independent hopper-left/right and hook-left/right controls.
- `part` modes: front, rear, buttons, assembly, internal.
- Button cap plate: 11 utility caps + 4 release caps + 1 OK cap.

**Not manufacturing-ready:** exact board/switch/joystick/one-piece 1S4P pack/radio dimensions, connector access, PCB mounting, RF clearance, battery restraint, charging/thermal design, CAD fit, tolerance, print bed, print orientation and STL export remain unvalidated. R6.4 source and concept preview do not replace a rendered/fit-checked enclosure. The source has not been validated with OpenSCAD in this workspace.


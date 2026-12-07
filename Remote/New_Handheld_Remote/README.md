# Flytec Handheld Remote Design

This folder contains the current Remote enclosure, control-layout, electrical and module-carrier design work. The concept remains a prototype specification; it is not a fabrication or battery-charge release.

## Current concept

- Waveshare ESP32-S3-Touch-LCD-4.3 Standard, 800×480 touchscreen, two joysticks, center Power key, lower USB-C access and separate nRF24/E22 antennas.
- Left 1×4 keys: Menu, Calibration, Home and dedicated STOP.
- Right 2×4 keys: left/right hopper, left/right hook, Lights, Slow/Fast, OK and Back.
- Touch remains available. Left-joystick menu navigation is required but not yet implemented; when implemented it must suspend drive-axis interpretation while the menu owns focus and require neutral stick before handback.
- Battery: one removable one-piece 1S4P pack in one central/lower bay. Do not distribute cells among the grips.
- Motor and solenoid driver/power stages are outside the Remote carrier board and outside this enclosure electronics scope.

## Current review and preview

- [R6.4 front concept preview](CONCEPT/RENDER_R6_4/Remote_Front_Concept_R6_4.svg)
- [R6.4 isometric enclosure preview](CONCEPT/RENDER_R6_4/Remote_Isometric_Concept_R6_4.svg)
- [R6.4 concept and fit review](MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md)
- [R6.4 physical button map](MECHANICAL/REMOTE_BUTTON_MAP_R6.md)
- [Button/expander crosswalk](ELECTRICAL/REMOTE_BUTTON_IO_CROSSWALK_R6_6.md)
- [Preliminary Remote module-carrier requirements](../../docs/BOAT_REMOTE_MODULE_CARRIER_PCB_REQUIREMENTS_R1.md)
- [Remote carrier connector/power plan](../docs/CARRIER_PCB_CONNECTION_PLAN_VER004.md)

## Current status

The R6.4 SCAD source updates the button layout and proposes shoulder antenna exits that clear the joystick envelopes. Exact radio placement/coax routing, screen retention, battery restraint, switch/connector dimensions, printer-bed size and full-shell segmentation remain open. OpenSCAD is unavailable locally. The artifact-only [R6.4 CAD workflow](../../.github/workflows/build-remote-cad-r6_4.yml) generated meshes, fit coupons and previews in [run 47873568385](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47873568385) without committing generated files or changing Remote release versions. Reviewing that preview found a shallow screen cutout; its source fix is committed for the next render. No fit or print-release validation is claimed.

Lights and Slow/Fast are physical inputs only. They remain inactive until the Boat firmware has safe, acknowledged output interfaces. The custom Remote carrier must preserve Waveshare-owned display/touch/TF/USB resources and provide connectors for the button expanders, joystick ADC and radio bridges.

Older R1–R6 design and BOM files remain as historical engineering records. Where they conflict with the current layout, battery format or pin mapping above, the R6.4 concept and current electrical crosswalk take precedence.


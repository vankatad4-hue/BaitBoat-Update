# Flytec Handheld Remote Design

This folder contains the current Remote enclosure, control-layout, electrical and module-carrier design work. The concept remains a prototype specification; it is not a fabrication or battery-charge release.

## Current concept

- Waveshare ESP32-S3-Touch-LCD-4.3 Standard, 800×480 touchscreen, two joysticks, center Power key, lower USB-C access and separate nRF24/E22 antennas.
- Left 1×4 keys: Menu, Calibration, Home and dedicated STOP.
- Right 2×4 keys: left/right hopper, left/right hook, Lights, Slow/Fast, OK and Back.
- Touch and [left-joystick menu navigation](../source/menu_joystick_navigation.h) are available in software. Verify neutral handback and STOP with assembled controls.
- Battery: one removable one-piece 1S4P pack in one central/lower bay. Do not distribute cells among the grips.
- Motor and solenoid driver/power stages are outside the Remote carrier board and outside this enclosure electronics scope.

## Current review and preview

- [Current placement and cable preview](../../docs/PCB_DESIGN/logic_carriers/remote/placement_study.svg)
- [R6.4 front concept preview, before the joystick move](CONCEPT/RENDER_R6_4/Remote_Front_Concept_R6_4.svg)
- [R6.4 isometric enclosure preview](CONCEPT/RENDER_R6_4/Remote_Isometric_Concept_R6_4.svg)
- [R6.4 concept and fit review](MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md)
- [R6.4 physical button map](MECHANICAL/REMOTE_BUTTON_MAP_R6.md)
- [Button/expander crosswalk](ELECTRICAL/REMOTE_BUTTON_IO_CROSSWALK_R6_6.md)
- [Preliminary Remote module-carrier requirements](../../docs/BOAT_REMOTE_MODULE_CARRIER_PCB_REQUIREMENTS_R1.md)
- [Remote carrier connector/power plan](../docs/CARRIER_PCB_CONNECTION_PLAN_VER004.md)

## Current status

The [R6.4 CAD workflow](../../.github/workflows/build-remote-cad-r6_4.yml) exports 17 checked meshes, six previews and the [assembly guide](MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md#prototype-parts-and-assembly). Choose full shells or the six-piece split option with four joining bars. Both use a removable bezel, four [angled display bridges and a PCB support](MECHANICAL/REMOTE_INTERNAL_LAYOUT_R6_3.md), and a single-pack tray. Use the complete set from the same export. M3 anchors now sit at Y −26 and +40 for USB-C clearance. The display seats and carrier pilots stay in place.

The [placement study](../../docs/PCB_DESIGN/logic_carriers/remote/placement_study.svg) shows the trial USB-C and H7 cable envelopes. Check the actual printer, parts, fasteners, wiring and restraint before fabrication. The [carrier review](../../docs/PCB_DESIGN/logic_carriers/README.md) covers the provisional power, radio and cable placement. Keep J1 and J14 unplugged.

Lights and Slow/Fast are physical inputs only. They remain inactive until the Boat firmware has safe, acknowledged output interfaces. The custom Remote carrier must preserve Waveshare-owned display/touch/TF/USB resources and provide connectors for the button expanders, joystick ADC and radio bridges.

Older R1–R6 design and BOM files remain as historical engineering records. Where they conflict with the current layout, battery format or pin mapping above, the R6.4 concept and current electrical crosswalk take precedence.


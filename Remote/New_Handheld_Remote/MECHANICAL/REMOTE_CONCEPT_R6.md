# Flytec Remote — Concept Direction R6.4

**Status:** concept and input-layout specification; the shell is not manufacturing-ready.

## Visual direction from the original reference

Preserve the wide landscape form, raised central screen bezel, upper-corner joysticks, center power key, lower USB-C access and ergonomic grips from `CONCEPT/Flytec_Remote_Concept_Reference.jpg`. The image is visual inspiration only; its 480×272 display callout differs from the selected Waveshare ESP32-S3-Touch-LCD-4.3 Standard, which is 800×480.

## User-selected control layout

- Left side: one column of four keys, top-to-bottom: **Menu**, **Calibration**, **Home**, **STOP**.
- Right side: two columns × four rows: row 1 **left hopper / right hopper**; row 2 **left hook / right hook**; row 3 **Lights / Slow-Fast speed**; row 4 **OK / Back**.
- One separate Power key above the display.
- The four release actions remain independent and guarded; OK stays a separate MCP input. STOP always requests STOP; Back handles UI/release cancellation.
- Menu navigation must work through the touchscreen and with the left joystick. While a menu owns the left stick, its axes cannot produce boat motion. Require neutral stick when leaving the menu. OK selects and Back returns.
- Lights and speed controls are reserved until Boat firmware has a reviewed, acknowledged output interface. The speed profile should offer Slow scanning and Fast transit/return, with a conservative default; it must not directly map a front key to motor power.

## Battery and enclosure concept

- Battery is one removable, one-piece **1S4P** assembly in a single central/lower bay. Do not divide cells among the grips.
- Keep both joystick modules at the upper corners and the screen/controller centered. Move the provisional external antenna exits to the upper shoulders so they clear the 40×40 mm joystick envelopes; radio block positions and coax paths remain provisional.
- R6.3 face envelope is 310×209 mm. If the printer's usable bed is below 310 mm, redesign the shell as aligned, mechanically fastened pieces while keeping the display carrier supported by one rigid central section.

## Engineering limits

- Waveshare board, glass/window, flex, SD/USB access, joystick bodies, switch bodies, antennas, radio modules, cell pack and charger still need exact measurements.
- The 108×72 mm opening and existing board-retention arrangement require review against the real active display area and PCB mounting pattern.
- The enclosure and carrier PCB must keep battery charging/protection separate from motor and solenoid driver/power stages. The Remote carrier does not include either boat actuator driver.
- No battery charging, RF, thermal, grip, button reach, collision or print acceptance is claimed.

See [R6.4 physical button map](REMOTE_BUTTON_MAP_R6.md), [R6.4 concept/fit review](REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md), [R6.4 preview SVG](../CONCEPT/RENDER_R6_4/Remote_Front_Concept_R6_4.svg), and [Remote carrier plan](../ELECTRICAL/REMOTE_BUTTON_IO_CROSSWALK_R6_6.md).


# Remote physical button and input crosswalk R6.6

**Current user layout:** left utility column **1×4**; right action bank **2 columns × 4 rows**. This 12-key proposal supersedes earlier concept drawings showing two 2×4 banks or two 4×2 banks. One central Power key is separate from these 12 controls.

## Physical arrangement

| Side / row | Column 1 | Column 2 |
|---|---|---|
| Left side, top → bottom | Menu; Calibration; Home / Return Home; dedicated STOP | — |
| Right row 1 | Left hopper | Right hopper |
| Right row 2 | Left hook | Right hook |
| Right row 3 | Lights (Sonar coprocessor output candidate; inactive) | Speed: local Slow / Fast stick profile (physical acceptance pending) |
| Right row 4 | OK / confirm | Back / cancel |

STOP has one unambiguous immediate action. Back cancels the current UI/release gesture; it does not replace STOP. OK remains a separate MCP input for the staged release gesture. Touch input remains active on every touchscreen page.

## Input crosswalk

| Physical key | Scanner ID | Electrical input | Software allocation |
|---|---:|---|---|
| Left Menu | 0 | MCP23017 0x20 GPA0 | Open the top-level menu |
| Left Calibration | 1 | MCP23017 0x20 GPA1 | Open joystick calibration; keep motor command inhibited until confirmed calibration |
| Left Home | 2 | MCP23017 0x20 GPA2 | Request Return Home and show its status |
| Left STOP | 3 | MCP23017 0x20 GPA3 | Immediate STOP request; STOP remains available regardless of menu navigation |
| Right Hopper L/R | 8/9 | MCP23017 0x20 GPB0/GPB1 | First two guarded release channels |
| Right Hook L/R | 10/11 | MCP23017 0x20 GPB2/GPB3 | Next two guarded release channels |
| Right Lights | 12 | MCP23017 0x20 GPB4 | Inactive; candidate path is authenticated Remote→Boat→Sonar UART→GPIO4 external light driver; no runtime binding until electrical and command review. |
| Right Speed | 13 | MCP23017 0x20 GPB5 | Local signed stick scaling; no new Boat command or electrical output. Toggle requires neutral, confirmed primary manual status and inactive motor reports. Physical acceptance pending. |
| Right Back | 14 | MCP23017 0x20 GPB6 | Back/cancel; also cancels a pending staged release |
| Right OK | 15 | MCP23017 0x21 GPA4 | Separate second-stage release confirmation and focused-menu Select |
| Power | — | Separate power circuit | Remote power; not scanned by MCU |

MCP23017 0x20 GPA4–GPA7 and GPB7 are unpopulated/reserved in this layout. Existing scanner bit positions 0–3 and 8–14 therefore remain stable; bits 4–7 must be treated as unused. The MCP23017 0x21 allocation for radio I/O/OK remains as in `Remote/source/remote_pin_assignments.h`.

## Joystick and touchscreen menu navigation

- Touchscreen taps remain a complete way to open, navigate and select menu controls.
- In a menu, the **left joystick** should move the focused item vertically/horizontally using a calibrated deadband; OK selects, Back returns. The right joystick remains boat-control input when no menu overlay owns focus.
- While a menu/calibration overlay owns the left joystick, those axes must not generate boat motion commands. STOP remains active and independent. On closing the overlay, require neutral stick before restoring drive input.
- Use the existing ADS1115 0x4A axes; no new native ESP32 GPIO is required. Add switch contacts only if the purchased joystick module exposes a real, measured switch and the carrier connector has spare conductors.
- Joystick focus behavior is a UI/software item and is **not yet implemented or accepted** by this crosswalk. Do not claim joystick navigation works until menu and boat-control focus arbitration is coded and tested.

## Release safety gesture

For Hopper/Hook keys R1–R4: hold the selected key ≥1200 ms, release it, then hold OK ≥800 ms within 4000 ms. The primary authenticated Boat link and fresh safety/STOP telemetry remain required. STOP, Back/cancel, stale safety state, primary-link loss or timeout aborts. Backup LoRa cannot release. No combined hopper/hook action is permitted.

## Mechanical/CAD status

R6.4 CAD changes the left bank to one column and keeps the right bank at two columns × four rows. Key pitch is increased to reduce collar collisions. The previous 16-key sketches are obsolete for this user-selected layout. Exact switch bodies, labels, fingertip reach, screen bezel and printer-bed fit still need verification against purchased hardware and a full-size paper mock-up.


# Physical Button Map R6.4

Front-facing view. The current proposed physical controls are a left **1×4** utility column and a right **2×4** action bank, plus a separate power key.

## Left utility column (top to bottom)

| Position | Key | Function |
|---|---|---|
| L1 | MENU | Open the top-level menu |
| L2 | CAL | Joystick calibration |
| L3 | HOME | Request Return Home |
| L4 | STOP | Immediate STOP request |

## Right action bank (two columns)

| Row | Left | Right |
|---|---|---|
| 1 | Left hopper | Right hopper |
| 2 | Left hook | Right hook |
| 3 | Lights (reserved) | Speed Slow/Fast (reserved) |
| 4 | OK / confirm | Back / cancel |

The order preserves the existing four guarded release inputs at scanner IDs 8–11 and keeps OK on its separate MCP input. STOP never means menu cancel; Back cancels the current screen or staged release gesture.

## Joystick and touch input

Touchscreen controls remain available. While a menu is open, the left joystick should navigate focus; OK selects and Back returns. The right joystick remains boat control outside menu ownership. Closing a menu requires a neutral stick before boat motion resumes. This joystick-focus software is not yet implemented.

## Release confirmation

Hold one Hopper/Hook key ≥1200 ms, release, then hold OK ≥800 ms within 4000 ms. STOP, Back/cancel, stale safety telemetry, primary-link loss and timeout abort the sequence. Boat-side actuator execution and telemetry interlocks remain incomplete, so releases remain fail-closed.

Preview: [R6.4 concept SVG](../CONCEPT/RENDER_R6_4/Remote_Front_Concept_R6_4.svg). The SVG is a design preview, not a dimensioned manufacturing drawing.


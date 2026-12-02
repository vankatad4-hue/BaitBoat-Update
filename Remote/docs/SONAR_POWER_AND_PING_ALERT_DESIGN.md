# Sonar power control and ping alert

## Power command and button

The Remote **Sonar Off / Sonar On** button now sends authenticated command 11
over the primary radio link. Boat forwards a compact, checksummed request to
the Sonar ESP32 and returns the Remote command result only after the Sonar ACK
matches the command ID and requested state. Backup-radio routing is rejected.
Missing UART configuration, an unsigned pin audit, timeout, or a mismatched ACK
leaves the UI unconfirmed and the Sonar power action rejected.

The current hardware/firmware proposal uses classic ESP32 **deep sleep**. Boat
GPIO47 sends a nonblocking, 20 ms active-low pulse to the shared Sonar GPIO17
command and GPIO33 RTC-wake line; GPIO33 wakes the ESP32, then Boat waits
500 ms after releasing the line before sending the framed request on UART RX.
The sleep handler lowers the GPIO16 AFE
power-gate control before sleeping. A hardware pulldown must keep the TUSS VPWR
and AFE logic-regulator input off while asleep. The 500 ms settle, wake pulse,
and circuit remain candidate-only and must be measured.

This power gate is not physically implemented yet. The gate component and supply
ratings are TBD, the firmware runtime is compile-gated, and hardware activation
remains disabled. The acquisition driver is still disarmed, so there are no
ADC/DMA or TUSS task hooks to stop or restart. The dedicated compile profile
passed locally and in the latest CI run. The exact commit's Boat/Remote target
build and Sonar host/target workflows also passed:
[Boat/Remote build #46747950756](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46747950756) ·
[Sonar host and target #46747950955](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46747950955).

Boat GPIO21 RX and GPIO47 TX, and Sonar GPIO17 RX/GPIO22 TX, are provisional.
All physical UART audit flags remain unsigned. Check the exact board modules,
header routes, common ground, signal voltage and level shifting before enabling
the UART runtime. GPIO47 on the selected S3 module may require a level shifter.
No board was uploaded or connected.

## Generated ping output

Remote now detects the same strong local echo peaks that produce yellow
range-only pings on the top-view circle. When the saved **Fish Alarm** setting
is enabled, a short synthesized PWM tone is requested for an echo candidate;
this is not fish classification and the down-looking single beam has no target
bearing. No MP3 is stored or played; the linked Pixabay effect is a sound
reference.

Tone generation is implemented behind `REMOTE_SONAR_BUZZER_ENABLED`, which is
0, and `REMOTE_SONAR_BUZZER_PIN`, which is -1. The planned carrier's R-J6
`BUZZER_CTRL` is a logical connector only; it has no assigned ESP32 GPIO yet.
Thus there is no audible output on the current firmware. A passive piezo can
play the generated chirp after a PWM GPIO and suitable driver are assigned and
verified. An active buzzer generally only switches its fixed pitch.

## Remaining acceptance

1. Audit and sign the Boat/Sonar UART directions, signal levels and physical
   routes; then enable UART runtime and verify authenticated Remote → Boat →
   Sonar sleep/wake plus matching ACKs.
2. Select and review the GPIO16 default-off power switch for measured VPWR and
   current; add the acquisition driver's stop/restart hooks and measure
   active/deep-sleep/wake current with the shield connected.
3. Assign R-J6 to a verified PWM-capable Remote GPIO with an appropriate
   driver, enable the audio gate, and confirm the saved fish-alarm setting
   produces one debounced tone per strong echo candidate.
4. Rebuild all affected PlatformIO targets and rerun exact-commit host/CI checks
   after subsequent code changes. Compile success does not replace physical
   commissioning or acceptance.

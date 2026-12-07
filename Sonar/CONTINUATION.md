# Sonar coprocessor continuation

**Updated:** 2026-12-07
**Target:** owner's 4 MB, 38-pin classic ESP32 DevKit clone (pin count owner-confirmed;
exact manufacturer/module revision unresolved); custom Flytec TUSS4470 carrier concept, not commissioned.

**Hardware decision update:** Open Echo Shield 002 is discarded for this project.
The current PCB proposal combines Boat and Sonar controllers plus TUSS4470 on
one custom carrier. Remote remains separate. See
[`docs/PCB_DESIGN/FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md`](../docs/PCB_DESIGN/FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md).
The pin map remains candidate-only; software stays disarmed until the custom
schematic, exact DevKitC footprint, transducer drive requirements, analog levels
and Boat UART are verified.

**Sleep and power-gate update (2026-12-01):** the candidate control path now
uses GPIO33 RTC wake for classic ESP32 deep sleep, GPIO16 for a default-off
TUSS VPWR/AFE-LDO input switch, and GPIO17 for UART commands after boot. Boat
GPIO47 fans out to the command UART and RTC wake input. The Boat now generates
a nonblocking 20 ms active-low wake pulse, restores UART, then delays the framed
request by a candidate 500 ms boot settle. This replaces earlier light-sleep/UART-wake planning. GPIOs, timing,
switch circuitry, and wake fanout remain unsigned; runtime activation remains
hard-disabled. KiCad 10.0.8 is now installed. A nominal mechanical fit shell
exists, but there is still no electrical schematic/ERC, real component-footprint
board, RF/antenna check or fabrication DRC.

**2026-12-02 exact-commit CI closeout:** commit `f44a0cb287c52be71459e63548484d4a2c5d081a`
passed all five triggered GitHub workflows: Boat/Remote PlatformIO compile
[#46820645744](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46820645744),
Sonar host and target profiles
[#46820645715](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46820645715),
Remote portable host [#46820645704](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46820645704),
ZIP packaging [#46820645944](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46820645944),
and source inventory [#46820646311](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46820646311).
The Boat/Remote UI standby label now says deep sleep and explicitly marks AFE
power as unverified. The Remote target build also confirmed the warning fixes
for UTF-8 message buffers and map-cache path sizing. These are software-build
results; no sonar board was connected or powered.

## Current software update — 2026-12-02 — bounded profile receipt and retry

Commit `83884f9fcfc052456dc593b81ad33c66c6e6b4c5` adds a primary-radio,
authenticated heartbeat receipt for each sonar echo-profile fragment. The
Remote echoes the last accepted profile ID and chunk index in heartbeat bytes
2–3 for up to 1.5 seconds. Boat advances only after that matching receipt; if
it is missing, Boat retries the same fragment every 350 ms, for at most four
transmissions, and abandons the whole profile after 15 seconds. Session reset
clears the receipt and transfer state. Backup LoRa is not used for profile
data, and the existing higher-priority STOP/command scheduling is unchanged.

Exact-head checks passed: [Boat + Remote PlatformIO builds, no flash](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46824099905),
[Sonar host and all six target profiles](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46824099852),
[Remote portable host checks](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46824099854),
[source inventory](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46824099865),
and [ZIP packaging](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46824099893).
The first encoder commit exposed a `-Werror=misleading-indentation` failure in
Remote host CI; commit `83884f9f` fixed it and the checks above passed. Local
PlatformIO is unavailable in this workspace. The end-to-end retry policy is
compile-verified, not yet bench-tested over radios. No active Sonar profile
producer or physical acquisition is enabled; the DevKitC and sonar hardware
remain uncommissioned.

## Gated capture publisher — 2026-12-02

Commit `4a8071a7a8a4bfd647340db20835383ceb8b4102` adds
`Esp32DbtUartTransmitter::publishCapture()`. It accepts a complete ADC capture
plus explicit detector timing/threshold/sound-speed and envelope baseline/scale.
It sends DBT only for a detected depth, while a valid profile can still be sent
when the stricter depth detector sees no echo. Profile ID zero is rejected. The
result distinguishes detection, DBT UART status, and profile UART write; an
accepted UART write is not a Boat receipt. Sonar host and all six disarmed target
profiles passed in [run 46918583870](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46918583870).
The main firmware still does not instantiate or call this API. Acquisition,
burst synchronization and calibration must be measured before that integration
can be enabled.

Follow-up commit `fe2a340d59682e2a9d1eefde866174388d0becc1` also makes the
lower-level `sendEchoProfile()` reject reserved profile ID zero, matching the
Boat receipt protocol even when callers bypass `publishCapture()`. Sonar host
and all six disarmed target profiles passed again in
[run 46919602866](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46919602866).

## Latest software increment — 2026-12-01

- Added `src/water_temperature_calibration.h`, a hardware-independent two-to-five-point ADC interpolation helper with no default calibration, no extrapolation, rail rejection and monotonicity checks. Synthetic cases are added to the sonar host suite; they are not Lucky-probe measurements.
- Added `src/esp32_water_temperature_adc.*`, a gated GPIO35 ADC1 reader that averages eight samples once per second and returns only calibrated, in-range samples. A new compile-only PlatformIO profile checks the Arduino ADC API while hardware and pin gates remain false.
- Recorded GPIO35/ADC1_CH7 as a separate unsigned temperature input candidate from echo VOUT GPIO34/ADC1_CH6. No sensor lead, bias circuit, or ADC sampling is enabled. GPIO35 is a candidate based on the official DevKitC V4 pin table, not a confirmed Lucky cable pin.
- Corrected the README's stale 9600 baud statements: the shared Sonar data/power protocol is 115200-8N1 in source. Neither UART endpoint is physically audited.
- The Remote map renderer, PNGdec PSRAM buffer, SD cache path and AUTO/ONLINE/OFFLINE selection compiled in the primary Remote target at code commit `a2e88197d0cec4d85db8d8362e9b262015ce479d`. The same commit passed Boat/Remote target builds, Remote host checks, inventory, package and R30H-90 dual-core bench workflows. No physical acceptance is implied.
- Sonar host tests and the then-current five disarmed Sonar target profiles passed at the calibration-helper commit in [run #46709413922](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46709413922). After adding the gated ADC reader, host tests and all six profiles, including `devkitc_v4_temp_adc_api_compile`, passed at `e7bc0c32a8014de53012f4da068458e675b91af3` in [run #46710423182](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46710423182). No target enabled sensor access and no hardware measurement was performed.
- Added `src/echo_profile_envelope.h` to reduce a complete 5,224-sample ADC capture into the existing 128-bin profile frame. Each bin retains the local peak and requires caller-supplied baseline and scale; there is no guessed gain or calibrated range. `Esp32DbtUartTransmitter::sendCapturedEchoProfile()` now exposes the gated reduce-and-frame API. Synthetic tests cover echo-bin placement, scaling, ADC-rail saturation and incomplete-capture rejection. Host tests and all six disarmed PlatformIO profiles passed at `796d67ae1485742237f50fcdd04d137ca646e0ae` in [run #46720158688](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46720158688). The helper is not called by active firmware; no sensor calibration or physical measurement is implied.

## Software prepared and verified

- Boat and Remote PlatformIO targets passed in Actions run
  [#46133216294](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46133216294).
- The standalone DevKitC V4 Sonar target and all four PlatformIO profiles
  (base, ADC, SPI, UART) passed in Actions run
  [#46133216583](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46133216583).
- After adding the compile-time GPIO allocation checks, the Sonar host test and
  all four target profiles passed again in
  [#46134352872](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46134352872).
- The same host and four target checks passed on the current branch head in
  [#46134623965](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46134623965).
- After narrowing the CI path filters to firmware, tests, and build configuration,
  the host test and all four target profiles passed in
  [#46135033752](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46135033752).
- Acquisition, stable-echo detection, invalid/incomplete capture handling,
  DBT formatting, and Boat's DBT parser round-trip passed the Sonar host test
  in the same workflow. This is simulated software behavior, not a sensor test.
- Standalone disarmed PlatformIO target with upload denied.
- Bounded 5,224-sample ADC capture buffer, optional ESP-IDF ADC continuous/DMA
  adapter, and a pure echo threshold classifier. The adapter is not instantiated
  by firmware. Requested sample rate, voltage mapping, sample timing, and
  acoustic burst-origin sample coordinate are not validated on the board. The
  detector takes that origin explicitly and computes depth from elapsed samples
  after the burst, instead of treating capture sample zero as transmit time.
- Side-effect-free TUSS4470 SPI frame codec. Separate read/write functions
  validate six-bit addresses and form odd-parity frames; reads use the required
  zero data byte. Response decoding validates parity and exposes raw status,
  VDRV-ready, fault flags, device state, and returned data.
- Compile-gated ESP32 SPI transport using one 16-bit transaction per NCS pulse,
  400 kHz mode 1, a 3 μs NCS-high guard, write-address echo checking, and explicit
  parity/status errors. Its dedicated PlatformIO API-compile environment does
  not arm hardware. The mode and guard remain unverified on the physical shield.
- Compile-gated UART1 transmitter at 115200-8N1 that accepts only a `FOUND` depth
  result, formats a checksummed DBT sentence, and writes it on the GPIO22
  candidate. Its separate pin audit is unsigned and the main firmware does not
  instantiate it.
- Provisional ESP32-DevKitC V4 assignments are now explicit in
  `src/sonar_pin_map.h`, documented in `README.md`, and protected by
  compile-time range, strap-pin, input-only, and distinct-pin checks. Boat's
  separate GPIO21/J3-18 UART0 RX candidate is enabled only in its USB-CDC
  compile profile. No pin audit has been signed.
- Boat accepts bounded NMEA DBT through an isolated UART0/USB-CDC build profile.
  The receive gate remains disabled until Boat GPIO21 and the coprocessor TX
  level are physically checked and signed. Sonar GPIO candidates are documented
  only; no sensor, SPI, ADC, UART transmitter, Wi-Fi, or transducer drive is
  instantiated in the default firmware.

## Profile receipt retry state machine — 2026-12-02

- `Common/source/sonar_profile_tx_v1.h` is now the canonical stop-and-wait policy shared with staged Boat/Remote headers. Boat legacy and async radio schedulers share its 350 ms retry interval, four-transmission cap, matching active profile/chunk ACK rule, 15 s transfer expiry, and session reset behavior. It remains scheduler policy; it does not operate the sonar hardware.
- Boat host coverage exercises wrong, stale, duplicate and premature receipts; retry timing and exhaustion; transfer expiry; each-chunk completion; reset; and millisecond wraparound. The initial CI run found a test double-poll at a retry deadline and missing `.gitignore` entries for staged copies. Both were corrected in `fab85eca`.
- Exact-head software checks all passed on `fab85eca`: Boat host tests [#46923320110](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46923320110), Boat/Remote no-flash PlatformIO [#46923319980](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46923319980), Sonar host plus six disarmed target profiles [#46923320317](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46923320317), source inventory [#46923320221](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46923320221), and ZIP package [#46923320242](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46923320242). Local `g++` and PlatformIO were unavailable; no board or RF test was run.
- Remaining: enable only after active acquisition produces calibrated profiles; then test lost-fragment retry, link airtime and STOP latency on the actual two-endpoint radio setup. Acquisition pins/timing/calibration and physical dual-core acceptance still require the boards and bench evidence.

## Remote receipt freshness test — 2026-12-02

- Commit `262ed00ea6f392622646d83f5f2dca0a76b088d9` extracts the Remote's 1.5-second latest accepted primary-fragment ACK lease to `Common/source/sonar_profile_ack_v1.h`. `boat_radio.cpp` still guards snapshots/updates with its existing portMUX and records only after authenticated telemetry decode and successful reassembly handling.
- Strict host tests cover invalid profile/chunk rejection, latest receipt replacement, exactly 1500 ms validity, expiry at 1501 ms, clearing, and wraparound. All triggered exact-head checks passed: Remote host [#46924970695](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924970695), Boat host [#46924970714](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924970714), Boat/Remote PlatformIO no-flash [#46924970805](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924970805), Sonar host plus six disarmed profiles [#46924970703](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924970703), inventory [#46924971506](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924971506), and package [#46924970757](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46924970757).
- These are software-only results. No physical radios, Sonar sensors, display, or sleep-power paths were tested. Full acquisition, Lucky D+T interface identification, and dual-core runtime acceptance remain hardware dependent.

## Open integration tasks

1. Inspect and record the exact Shield 002 revision, Lucky wired D+T model,
   capacitor jumpers, power input, signal levels, transducer wires, and
   temperature-sensor interface. The manufacturer lists the wired 718LIC D+T
   sensor as 200 kHz/45-degree and requires a compatible fish finder, but its
   public page does not document the temperature element pinout or protocol.
2. Complete ADC/TUSS runtime setup only after the exact transducer frequency,
   shield jumpers, VOUT conditioning, IO modes, and burst controls are confirmed.
   In particular, capture is not synchronized to transmit yet: measured sample
   interval and burst-origin sample coordinate are mandatory inputs to depth
   detection.
3. Measure ADC interval, overflow behavior, SPI mode/rate/NCS timing, and
   signal levels on the target. Validate thresholds and depth against known
   distances before enabling DBT output.
4. The Boat-to-Remote profile path now has a bounded 128-bin display-envelope
   protocol. It splits five bins across each 8-byte authenticated telemetry
   payload (26 fragments/profile), sends one fragment only in the existing
   idle primary heartbeat gap, abandons stale transfers, and never uses E22.
   Remote validates fragment shape and assembles out-of-order chunks before
   publishing a complete profile. This is not raw capture transfer: 5,224 raw
   12-bit samples would require about 1,959 frames at four data bytes/frame.
   A pure Sonar capture-to-envelope reducer is now prepared with explicit
   baseline/scale inputs; it is not connected to active acquisition because
   VOUT gain, timing, transducer burst sync and physical UART audits are not
   validated. There is no profile ACK/retry yet.
5. Remote now retains up to 64 completed profiles and renders their measured
   amplitudes as a scrolling LVGL canvas. The old depth-history graph remains
   the fallback when no profile has arrived. No fish-arch classification is
   implemented; the display shows amplitude only and must not infer fish IDs.
6. Add a Lucky D+T temperature driver once its actual thermistor/interface
   specification is supplied or measured. Boat/Remote already have a bounded
   water-temperature telemetry/UI field, but the active Boat sensor port has
   no selected water-temperature source.
7. Run the dual-core runtime bench on the actual Boat/Remote boards and verify
   core affinity, task progress, queue/drop counters, radio timing, STOP
   latency, and temperature/memory behavior. Build success alone is not runtime
   acceptance.

## Protocol reference

The frame layout, read dummy byte, response status assignments, and SPI edge
behavior are taken from the [TI TUSS4470 datasheet](https://www.ti.com/lit/ds/symlink/tuss4470.pdf).
The mode 1 candidate follows the [Open Echo TUSS4470 sketch](https://github.com/Neumi/open_echo/blob/main/TUSS4470_shield_002/arduino/TUSS4470_arduino/TUSS4470_arduino.ino),
which uses 1 MHz; this project's transport lowers that rate to 400 kHz to stay
within TI's 500 kHz maximum.

The current [Open Echo `settings.h`](https://github.com/Neumi/open_echo/blob/main/TUSS4470_shield_002/arduino/TUSS4470_arduino/settings.h)
defaults both transducer drive and the TUSS band-pass filter to 40 kHz; its
200 kHz filter setting is only a comment. Do not reuse that preset for the
candidate 200 kHz Lucky wired D+T transducer. TI requires the receive filter to
match transducer center frequency, while Open Echo Shield 002 also requires
matching capacitor-jumper selection. A real profile must satisfy both.

Map integration remains postponed. Firmware builds and host tests are verified,
but no sensor voltage, timing, transducer, UART wiring, depth, temperature,
echogram, or physical dual-core runtime acceptance is claimed.

## Temperature analog and BOM review — 2026-11-30

- The owner requests an analog temperature reading from a transistor on the
  sonar probe. The exact 718LIC D+T temperature element is not identified in
  the manufacturer's public material reviewed for this update. Do not assume
  it is a transistor or thermistor and do not connect an unknown lead to an ADC.
- The existing centi-degree sonar temperature frame and Boat/Remote telemetry
  path are ready to receive a normalized reading. No ADC pin, bias circuit,
  calibration curve, or active reader has been selected. See
  [`docs/SONAR_TEMP_ANALOG_INTERFACE_R1.md`](../docs/SONAR_TEMP_ANALOG_INTERFACE_R1.md)
  for the exact hardware evidence and calibration needed before implementing
  the conversion.
- BOM revision VER002 is recorded in
  [`docs/PROJECT_PRICED_BOM_VER002.md`](../docs/PROJECT_PRICED_BOM_VER002.md)
  with fresh optional sonar prices. Both candidate items were unavailable when
  checked; the €104.04 combination is a converted listing estimate, excluding
  shipping and import/VAT adjustments. The user's existing 4 MB Sonar ESP32 is
  treated as owned and adds no new-purchase cost.
- Acquisition, temperature ADC, UART, TUSS runtime, and ESP32 sleep remain
  gated. Map integration remains postponed.

## R30H-124W sonar data-link implementation — 2026-11-28

- Added `Common/source/sonar_data_protocol.h`, a bounded version-1 UART frame
  format with CRC-16, strict frame lengths, 128-bin echo-profile payloads, and
  signed centi-degree water-temperature payloads. This is sensor transport only;
  it does not claim a selected/working Lucky D+T temperature driver.
- Sonar's gated UART adapter can now send complete echo profiles and water
  temperature samples. Boat's optional UART adapter decodes these frames and
  passes them into the existing `TrackerSensorPort` profile and temperature
  publication boundaries, alongside the existing NMEA DBT depth path.
- Extended the Sonar host contract test with profile round-trip, signed
  temperature payload, sequence/sample, and CRC-corruption cases. CI now runs
  that test with the canonical Common source include path and triggers on this
  protocol header.
- CI verified the Sonar host protocol/acquisition tests and all five Sonar
  PlatformIO profiles (base, ADC API, SPI API, UART API, and power UART) in
  [run #46159340356](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46159340356).
  The Boat and Remote no-flash PlatformIO builds both passed in
  [run #46159340362](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46159340362),
  and the shared-source inventory passed in
  [run #46159340355](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46159340355).
  No board upload or hardware test was attempted.
- The acquisition firmware remains statically disarmed. The transport API is
  not yet called by a live acquisition runtime because burst synchronization,
  TUSS register profile, analog conditioning, and sample calibration remain
  unsigned. The UART data link also remains behind physical pin audits. Remote's
  existing 128-bin telemetry/echogram path is unchanged and still awaits a
  produced profile from the Sonar board.
- Historical note: Sonar sleep was light sleep only. The current disarmed build has no
  active acquisition drivers to stop; future commissioned drivers need explicit
  stop/restart hooks before the power command can sleep/wake the fully active
  sonar hardware. The Remote piezo output remains disabled pending its GPIO
  audit. Map integration remains postponed.

## R30H-124W8.5c.2 follow-up audit

The following status was rechecked against the current `platformio-unified-r30h20`
working tree on 2026-11-28:

| Requested item | Current verified state | Remaining gate |
| --- | --- | --- |
| Active sonar acquisition runtime | Not active. `Sonar/src/main.cpp` statically requires the hardware-enable flag to remain zero. ADC DMA capture and the TUSS4470 SPI adapter are compile-gated components, not a running sonar acquisition pipeline. | Exact Shield 002 revision, transducer model/electrical data, VOUT conditioning, register profile, burst control, ADC timing and burst/sample synchronization. |
| Full echo-profile communication | A 128-bin measured-envelope protocol and primary-link sender/reassembler are implemented. Each fragment now has a matching authenticated heartbeat receipt, bounded retry, and transfer expiry. Sonar has a gated `publishCapture()` API to produce DBT and the display-resolution envelope from a complete capture with caller-supplied calibration; main firmware does not call it. | Commission TUSS burst/capture timing and analog calibration, then connect the gated publisher to the UART runtime. Measure real-radio airtime and loss recovery. A 5,224-sample 12-bit capture is 7,836 bytes before framing. |
| Remote echogram and circle view | Remote reassembles complete profiles and renders a 64-column scrolling amplitude canvas. The current UI change overlays a compact green range-footprint circle at the echogram's upper left, with range-only peak rings and a GY-91 heading line when fresh. The 45° Lucky D+T angle is still a candidate pending exact sensor verification. A single beam has no echo azimuth, so pings are complete rings and do not claim fish direction or location. | Review the new preview and verify display scaling on Waveshare. No build has yet verified this UI edit. See [UI preview](../Remote/docs/SONAR_DISPLAY_PREVIEW.svg). |
| Lucky D+T water-temperature interface | Still unidentified from public documentation. A candidate ADC35 input and a sensor-agnostic calibrated conversion helper are prepared, but no raw sensor driver or default calibration is enabled. Lucky's published product information does not specify the temperature-element pinout, sensor type, resistance curve, bias, or protocol. | Read the exact transducer/monitor labels and manual; identify conductor mapping; measure signal range safely; then calibrate at multiple water temperatures. Do not infer an ADC pin or thermistor from “D+T”. |
| Dual-core runtime acceptance | Not accepted on hardware. Existing diagnostic code/build coverage checks task affinity and progress in software, but no Boat/Remote board runtime results are recorded. | Run the bench on both physical boards; record core IDs, worker progress/drop counters, radio load, STOP latency, watchdog and heap/stack behavior. |
| GPIO assignments | Candidate maps and compile-time uniqueness/range checks exist for the DevKitC V4 Sonar coprocessor; Boat and Remote have their own candidate maps. Physical audits remain unsigned, so assignments are not finalized for wiring/activation. | Confirm exact board SKUs/revisions and connector-to-GPIO continuity, then sign each endpoint's pin audit. Keep all peripherals disabled until that audit is recorded. |

### Temperature-source evidence

Lucky's official [FF718-T product specification](https://www.luckysonar.com/products/fish-finder-pitcher-ff718-t)
states the cable probe operates at 200 kHz with a 45-degree beam and lists water
temperature on the display. The official [manual download page](https://www.luckysonar.com/pages/lucky-download)
provides the FF718LIC-T manual but does not expose an electrical pinout in its
publicly indexed text. The exact purchased D+T sensor model is still not recorded
in this repository. Therefore no temperature driver can safely be selected yet.

### GPIO sign-off rule

The present pin maps are allocation proposals, not wiring authorization. “Final”
requires board revision, physical header pin, ESP32 GPIO number, signal direction,
voltage domain, shared-bus membership, boot-strapping impact, and continuity check
to agree for every connected function. A compile-time distinct-pin check alone
cannot establish that mapping.

### Latest software follow-up — 2026-11-28

Commit `6ed24d03` adds sonar-profile scheduling to the gated asynchronous Boat
radio-owner path as well as the active legacy scheduler. It preserves the same
primary-only idle-gap policy, snapshots profile metadata under the profile lock,
and advances the fragment index only after local PHY completion. The code was
verified by Boat and Remote host tests and both primary PlatformIO builds on
commit `6cc974ac` (GitHub Actions run `46138381538` for Boat/Remote builds;
`46138381595` and `46138381601` for host tests). The local workspace has no
PlatformIO or C++ compiler. This scheduler parity does not activate the async
radio owner, sonar acquisition, or any physical output.

The circular Remote view was CI-verified on commit `9c8b5ab0`. The current
unverified UI edit places that circle over the echogram and marks strong
range-profile peaks with full dashed rings. The echoes have no measured bearing,
so the rings intentionally do not position or identify fish. The circle's
footprint diameter is estimated as `2 × depth × tan(beam angle / 2)`; the
candidate 45° angle and exact transducer remain unverified. A software-standby
button is labeled `Sonar Off` / `Sonar On` and suppresses Remote-side profile
processing and clears the local plot; the status explicitly says it is
Remote-only. It does not put the Sonar ESP32 to sleep.
The existing Sonar link is one-way UART1 TX to Boat RX, and no
Remote→Boat→Sonar control command is implemented. The Sonar firmware continues
to compile with hardware activation hard-disabled. For future sleep/wake
control, ESP32 UART wake is available in light sleep (UART wake does not wake
deep sleep); this requires a return UART line, reviewed Boat/Sonar GPIO
assignments and a framed command/ack path. No sonar power switch is assigned.

The current Waveshare ESP32-S3-Touch-LCD-4.3 standard board has no documented
onboard speaker/audio codec; its carrier plan only reserves an optional buzzer
connector without an assigned, verified output pin. Sonar profiles produce
amplitude peaks, not a fish classifier, so any alert must be called an echo
candidate. The requested [Pixabay sonar ping](https://pixabay.com/sound-effects/film-special-effects-sonar-89448/)
is listed under Pixabay Content License; no MP3 has been copied into firmware.
The refreshed `Remote/docs/SONAR_DISPLAY_PREVIEW.svg` is a static design
preview, not a live capture or build-verified output. Audio hardware, sample
choice/license handling, alert thresholds/debounce, and device sleep/wake remain
open work; do not treat Remote standby as a sonar battery-saving mode.
The proposed control and passive-piezo integration sequence is documented in
[`Remote/docs/SONAR_POWER_AND_PING_ALERT_DESIGN.md`](../Remote/docs/SONAR_POWER_AND_PING_ALERT_DESIGN.md).

Earlier notes below about light sleep and UART/GPIO-matrix wake describe the
previous compile-only implementation. The active design direction is now
deep-sleep wake on dedicated RTC GPIO33 plus a hardware-default-off AFE gate;
those prior notes are retained as history until the compile profile and
cross-device integration are rebuilt and reviewed.

### Latest software follow-up — 2026-11-28

- Unified the Boat↔Sonar UART data/control link at 115200 baud. A 136-byte
  echo-profile frame now takes about 11.8 ms on 8N1, versus about 141.7 ms at
  9600 baud. Both endpoints still require unsigned physical pin/voltage audits;
  this baud change is compile-tested only, not measured on a cable.
- Historical implementation: changed the classic ESP32 light-sleep wake trigger from UART wake to a GPIO
  low-level trigger on the candidate RX pin. UART1 wake has classic ESP32 pin
  routing constraints, while generic GPIO wake can use the GPIO-matrix pin.
  Boat emits a `0x55` edge preamble and sends the framed request after 25 ms;
  this path remains compile-only with unsigned pins and no physical wake test.
- Centralized the Boat scheduler's sonar-fragment eligibility predicate and
  added host assertions that fragments are excluded whenever command/STOP work,
  pending TX, mission, failsafe, recent control, or out-of-window timing exists.
  This verifies software scheduling policy only. RF throughput and measured
  STOP latency during concurrent sonar streaming remain NOT_RUN.
- TI documents TUSS4470 `TOF_CONFIG` at register `0x1B`, with `SLEEP_MODE_EN`
  and `STDBY_MODE_EN` bits. This gives the future standby driver a documented
  control point, but does not switch off the ESP32, ADC, or any shield power
  rail. No register writes are enabled until the Shield 002 wiring, SPI level,
  and shutdown/restart sequence are verified on hardware.
- Lucky D+T still has no published thermistor pinout/type/protocol. The Remote
  R-J6 buzzer remains a logical connector without an audited ESP32 GPIO, so the
  piezo driver stays disabled. Physical dual-core acceptance and all sonar
  acquisition commissioning remain NOT_RUN; see the gates above.
- GitHub Actions verified the follow-up at commit `26e07285`: Sonar host and
  target tests passed in [run #46161411575](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46161411575),
  Boat/Remote no-flash PlatformIO builds passed in [run #46161411584](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46161411584),
  and Boat and Remote host suites passed in [runs #46161411520](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46161411520)
  and [#46161411571](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46161411571).
  Shared-source inventory passed in [run #46161411481](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46161411481);
  Boat/Remote dual-core bench compile passed in [run #46161411539](https://github.com/vankat4-hue/BaitBoat-Update/actions/runs/46161411539).
  These are host/build results only: RF/STOP timing, sensor acquisition,
  sleep-current reduction, buzzer output, and dual-core runtime remain NOT_RUN.
  Map integration remains postponed.



### Lucky D+T digital-temperature request — 2026-12-02

- The owner selected a normalized digital water-temperature sample on the Sonar→Boat→Remote path (no external DS18B20). This is the desired software contract; available Lucky material does not prove a direct digital temperature bus from the transducer cable.
- Added [`docs/LUCKY_DT_DIGITAL_TEMPERATURE_R1.md`](../docs/LUCKY_DT_DIGITAL_TEMPERATURE_R1.md). Existing Sonar UART framing, Boat telemetry, and Remote display already carry normalized digital centi-degree samples; source acquisition is still missing.
- The manufacturer documents depth and water-temperature capability for its wired DT-interface transducer, but not a temperature conductor, signal levels, waveform, frame format, or conversion curve to read it directly from the Sonar ESP32. No safe sensor decoder can be implemented from current evidence. Synthetic frame simulation validates only downstream software and must remain distinguishable from live temperature.
- Software-only acceptance should continue with explicit missing/stale sensor states. Physical power outputs and operational claims remain limited by their existing safety and commissioning gates; simulation cannot verify those electrical or mechanical properties.

### Lucky D+T RS-232 / RS-485 interface review — 2026-12-03

- No manufacturer material reviewed identifies RS-232, RS-485, NMEA, a serial connector, or a digital pinout for the wired 718LIC D+T transducer or FF718LIC-T monitor. The product listing describes a cable transducer that must work with a fish-finder monitor; D+T establishes depth/temperature capability, not a serial electrical standard.
- Flytec's 115200-8N1 Sonar-to-Boat UART is a distinct, project-defined candidate link on Sonar GPIO22 TX / Boat GPIO21 RX. It is not the transducer interface and has not passed physical level/pin audits. No RS-232/485 transceiver is in the current Sonar design.
- Do not connect the Lucky cable to ESP32 UART/ADC pins or choose a line transceiver until the exact monitor/probe has a documented output, pinout, and electrical standard. See [`docs/LUCKY_DT_DIGITAL_TEMPERATURE_R1.md`](../docs/LUCKY_DT_DIGITAL_TEMPERATURE_R1.md).

### Local PlatformIO and KiCad verification — 2026-12-03

- Installed PlatformIO Core 6.2.0 and KiCad 10.0.8 in the local workspace environment. Local Boat `boat_n32r16v_diagnostic` and Remote `remote_waveshare_43_diagnostic` builds passed. Remote used 68.5% configured RAM and 53.2% configured flash; Boat used 8.5% RAM and 12.2% configured flash. These are build-profile estimates, not measured hardware capacity or runtime behavior.
- All six Sonar profiles passed locally: `devkitc_v4_compile`, `devkitc_v4_adc_api_compile`, `devkitc_v4_spi_api_compile`, `devkitc_v4_uart_api_compile`, `devkitc_v4_power_uart_compile`, and `devkitc_v4_temp_adc_api_compile`. The main Sonar profile used 6.7% RAM and 20.2% configured flash. All builds were no-flash; upload remains denied, acquisition adapters remain gated, and no board was attached.
- The first clean Remote dependency build compiled hundreds of LVGL/display-panel objects and took about 15 minutes. A second cached Remote build returned success in 49.6 seconds. Sonar first profile took about 77 seconds; later profile results are from the same local build loop.
- KiCad shell-model geometry assertions and CLI DRC returned zero violations for the placeholder board file. This is not an electrical DRC or footprint fit: the owner's exact 40-pin board remains unidentified, and the official Espressif DevKitC V4 is a 38-pin model. See [`docs/PCB_DESIGN/combined_fit_trial/README.md`](../docs/PCB_DESIGN/combined_fit_trial/README.md).

### Auxiliary Lights candidate — 2026-12-04

- Owner suggested moving Boat light control to the Sonar coprocessor. Candidate GPIO4 reserved in the canonical map with a separate false electrical-audit flag and compile-time conflict checks. No GPIO setup, driver, UART command or live activation added.
- Proposed independent AFE/light power policy: keep MCU awake when lighting is on even with sonar acquisition off; deep sleep only after both are off. Wake for light-only requests without powering TUSS4470. Default off at reset; evaluate RF-loss/RTH illumination policy before activation.
- Existing Remote→Boat authenticated link and internal Boat→Sonar UART are the intended control path; explicit desired state and correlated result, no extra Boat GPIO. Actual lamp voltage/current, driver, exact clone GPIO4 exposure, wiring, EMI and sleep/wake behavior remain unsigned. See [combined shield design](../docs/PCB_DESIGN/FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md).

### Auxiliary Lights wire contract and sleep policy — 2026-12-04

- Added candidate `sonar_light_v1` in the canonical Common/source/sonar_power_protocol.h. A distinct 10-byte CRC16 frame carries explicit ON/OFF, nonzero 16-bit request ID and requested/applied/rejected/unknown outcome. It is an internal UART contract, not radio authentication; no RF command ID selected or live handler enabled.
- Pure single-owner inbound control parser separates legacy power and light requests and discards incomplete frames after a 50 ms gap. A one-outstanding-request model covers wake/settle within a provisional 2 s deadline, requires a post-write matching ID/state result, rejects duplicate/late replies and supports session invalidation. No automatic retry armed; explicit desired state is idempotent.
- Pure independent service state permits sleep only with sonar not requested, light known OFF, AFE confirmed off, reply drained and no transaction pending. Reset/failed output UNKNOWN inhibits sleep. Actual main.cpp, Boat UART receive multiplexer and wake handling still require integration; do not treat the policy as a runtime change.
- Added strict C++17 host regression to Sonar CI for corruption, malformed frames, mixed power/light control traffic, timing rollover, result matching and sleep conditions. No local or physical pass is claimed yet. GPIO4 remains unsigned and unconfigured.

### Auxiliary UART adapter integration — 2026-12-04

- Previous protocol test and all six target profiles passed at 13da4b2 ([CI](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47304244312)). Added exclusive binary/ASCII receive mux to Boat UART and mixed inbound power/light parser to Sonar. Added test for a valid nested light ACK inside an echo payload.
- Added mutually exclusive light request adapter, wake/settle and correlated reply path; hard gate BOAT_SONAR_LIGHT_UART_ENABLED=0. Sonar main compiles light handler and service sleep policy, FLYTEC_SONAR_LIGHT_ENABLED=0; GPIO4 remains unsigned. Disabled service rejects requests; no physical ON evidence. Future integration must preserve UART ownership and invalidate transaction on radio session changes.
- DFRobot DFR0457 external load-switch candidate documented. Both lamps together only after voltage/current/limiting review. No live RF command, Remote UI binding, or physical driver activation; no new tests claimed before CI.

### Complete compile-gated lighting path — 2026-12-04

- Radio/Remote/application source path committed at 05e11373474058bf37f4a346720e999c91d7e2d7. Primary authenticated CMD_LIGHTS_SET=12; ACK type 12; explicit desired state; matching Sonar UART result; independent AFE/sleep policy; Remote physical button and Bulgarian indicator. Boat and Remote host suites and Sonar host tests passed; primary targets were still running when inspected. Driver and all runtime gates remain disarmed.
- Added simulated Boat application result/mismatch/backup denial/timeout/session cancellation regression and dedicated CI job for existing `boat_sonar_uart_compile` profile, which ordinary Boat build does not cover. Fresh CI for these test/workflow additions pending.
- Reviewed DFR0457 manufacturer V1.0 schematic, high-side optocoupler-driven switch. Candidate terminal mapping in combined shield document. Keep hardware DNI until exact module, original LEDs, voltage, current, reset bias, supply/fuse, and EMI are verified. No physical acceptance claimed.

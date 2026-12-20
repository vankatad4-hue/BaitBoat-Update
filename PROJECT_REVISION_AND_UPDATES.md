# Flytec Project Revision and Updates

This file is the project revision log and preserves the milestone history formerly kept in the root README. The root [README](README.md) is now a milestone-free project guide. For the authoritative active checkpoint and next actions, see [CONTINUATION_CHECKPOINT_VER001.md](docs/CONTINUATION_CHECKPOINT_VER001.md).

## Current project revision

- **2026-12-20** At [4a770a77](https://github.com/vankatad4-hue/BaitBoat-Update/commit/4a770a77b49f5cdb3e7e87547c0e01824a2c5b70), moving JP1 beside J9 cut the [estimated DevKit trace drop](docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#boat-j9-margin-study) from 155.0 to 58.4 mV. The [USB-C study](docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#lower-loss-remote-usb-c-candidate) tests a 75 mΩ cable loop and cutoff tolerances. The [E22 harness draft](docs/PCB_DESIGN/logic_carriers/README.md#e22-900t22s-pad-decision) leaves module pad 3 isolated. [All 78 tests passed](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50649915766). The [Remote CAD set](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50649915651/artifacts/17375910748) uses four angled bridges and requires a plug with a recessed shoulder. Verify actual parts and power before assembly. [9c24b751](https://github.com/vankatad4-hue/BaitBoat-Update/commit/9c24b7518c64ee5e3afe06995fe784429fb6a365) restored missing checkpoint and Boat status history.

- **2026-12-20** At [2025e8b8](https://github.com/vankatad4-hue/BaitBoat-Update/commit/2025e8b8dd49ac1b3586abecc5163ed7dfe74331), wider Boat 5 V and return copper reduced the [estimated J9 trace loss](docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#boat-j9-margin-study) from 208.3 to 155.0 mV. Checked a [separate USB-C source](docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#standalone-remote-usb-c-source) and [133 connector positions](docs/PCB_DESIGN/logic_carriers/HARNESS.csv). The [revised display mount](Remote/New_Handheld_Remote/MECHANICAL/REMOTE_INTERNAL_LAYOUT_R6_3.md) clears the 16.9 mm Waveshare STEP envelope with a carrier seat at 30 mm. [All 70 portable tests passed](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50603311609). Low-voltage margins, E22 pad 3, physical cable fit and bench acceptance remain unresolved.

- **2026-12-19** Added a [detachable bezel and carrier support](Remote/New_Handheld_Remote/MECHANICAL/REMOTE_INTERNAL_LAYOUT_R6_3.md), one-piece pack cradle and [split enclosure option](Remote/New_Handheld_Remote/MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md#prototype-parts-and-assembly). The [CAD workflow](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50493640367) builds 16 meshes and five previews. Added candidate [service connectors for nine harnesses](docs/PCB_DESIGN/logic_carriers/README.md#inline-service-pairs) and screened [six protected supply paths](docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#feed-limits). The [56 portable tests](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/50493640429) passed. Keep Remote J1 and J14 unplugged. Module ends, Boat J9 margin, USB-C sourcing and physical fit remain open.

- **2026-12-18** Reviewed [Boat sensor supplies and bus loading](docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#boat-sensor-feeds-and-i2c), documented module transitions for all [23 harnesses](docs/PCB_DESIGN/logic_carriers/HARNESS.csv) and checked 237 board pins. Corrected the [Remote enclosure](Remote/New_Handheld_Remote/MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md) and verified the exported shell and fit coupons at [44df51dd](https://github.com/vankatad4-hue/BaitBoat-Update/commit/44df51dd1d6d03d6d0f29b350e5e805b8071d698). The [dashboard](docs/PROJECT_DASHBOARD.html) distinguishes firmware evidence from the PCB and enclosure review. All hardware remains uncommissioned.

- **2026-12-17** Mapped J6–J8 to the Adafruit PCB header references and added a [shared I²C review](docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#shared-i2c-lines). Keep Remote J1 unplugged until H8, supply and signal-line checks pass. Both carriers retain unpopulated optional pull-ups.

- **2026-12-17** Updated the [carrier harness and crimp plan](docs/PCB_DESIGN/logic_carriers/README.md#candidate-crimp-contacts) and added SC16IS750 startup readback for two oscillator profiles. The 1.8432 MHz default, 9600 baud startup and production activation gates are unchanged. Boat VER014 and Remote VER028 remain the release markers.

- **2026-12-17** Added candidate mating housings and cable labels for all 23 carrier JST headers. [Cross-board checks](docs/PCB_DESIGN/logic_carriers/README.md#cable-labels-and-mating-housings) cover six plug pairs, including the E22 and I²C wiring differences. All 29 portable tests passed locally.

- **Session handoff, 2026-12-15:** Saved the active branch checkpoint and next connector-review tasks in the [continuation checkpoint](docs/CONTINUATION_CHECKPOINT_VER001.md). The last engineering commit passed carrier review and packaging. Physical acceptance remains open.

- **Module adapter review, 2026-12-15:** The [harness schedule](docs/PCB_DESIGN/logic_carriers/HARNESS.csv) now separates manufacturer pin references from candidate signal labels. Added UART direction and adapter-order checks. Physical connector verification remains open.

- **Remote RF corridor study, 2026-12-15:** Added provisional coax routes around the joystick envelopes and refreshed the [placement preview](docs/PCB_DESIGN/logic_carriers/remote/placement_study.svg). The planar checks pass. Cable lengths, antenna performance and fit remain unverified.

- **Module power review, 2026-12-15:** [Contact and clearance screening](docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md) identifies an unverified Waveshare 3.3 V supply. Moved the distribution placeholder to clear the carrier in plan. No physical acceptance or fabrication release was made.

- **Shared-path review, 2026-12-15:** Widened 70 Boat and 77 Remote power/return tracks where clearance permits. [Trace-only drop and enclosure heat studies](docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md) remain provisional. KiCad checks pass and physical thermal acceptance remains open.
- **Power and RF review, 2026-12-15:** [Provisional logic-carrier budgets](docs/PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md) estimate 6.18 W for Boat and 4.35 W for Remote under stated assumptions. Added interrupted In2 GND pours to both boards. Shared supply paths, thermal margins and antenna clearances require further review before fabrication.
- **Carrier follow-up, 2026-12-15:** The Remote draft now fits a 100 × 75 mm nominal placement allowance. Distinct connector keys, a firmware crosswalk audit, screw-clearance checks and a provisional display-stack study are included. The Boat screw location was adjusted to clear the reference DevKit body.
- **Verification:** KiCad ERC, DRC and schematic parity pass for both carriers. Eight fault-injection tests and the nominal placement check pass. A new read-only workflow checks the portable contracts on GitHub.
- **Open gates:** Physical module pinouts, rail capacity and sequencing, RF return paths, display flex, standoffs, antenna routing and enclosure fit remain unverified. No fabrication release was made.

- **Date:** 2026-12-15
- **Decision:** Sonar development is frozen. Existing sonar source, candidate netlist and combined mechanical trial are retained for a future upgrade.
- **Electrical design:** Separate [Boat and Remote logic-carrier drafts](docs/PCB_DESIGN/logic_carriers/README.md) include KiCad schematics, routed PCBs, candidate BOM and connector schedules. Sonar and actuator interfaces are excluded.
- **Release gates:** Exact modules, pin orientations, power and thermal budgets, RF return paths and enclosure fit require verification. No fabrication release, firmware activation or hardware acceptance is claimed.
- **Firmware baseline:** Boat VER014 and Remote VER028 remain unchanged. The last verified firmware CI is recorded below.

## Software baseline and earlier updates

- **Date:** 2026-12-13
- **Project checkpoint:** R30H-124W8.5c.2, software closeout follow-up
- **Finish target:** 2026-12-11 (elapsed). The software closeout was verified on 2026-12-13; hardware-dependent acceptance gates remain explicitly not accepted.
- **Working branch:** `platformio-unified-r30h20`
- **Latest software fix:** `f24cd25f` extends the measured sonar host scenario through a dropped heartbeat ACK, the 350 ms stop-and-wait retry, Remote duplicate-fragment receipt, and authenticated re-ACK. Exact-head Remote host tests [49075102734](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49075102734), Boat + Remote no-flash PlatformIO builds [49075102692](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49075102692), and packaging [49075102735](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49075102735) passed.
- **Recent CI:** latest Sonar host/target/Boat UART coverage passed [48376327706](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/48376327706); no sonar implementation file changed afterward. CAD artifact export passed [47881484709](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47881484709), and the combined sonar retry regression passed with Boat + Remote builds on `f24cd25f`. The final documentation/package head passed packaging [49075691734](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/49075691734). The CAD artifact contains corrected front/rear meshes, fit coupons and four previews; physical fit remains unverified.
- **Software status:** measured sonar fragment delivery, ACK return, lost-ACK retry and duplicate-ACK rejection pass in the Remote host workflow. Boat and Remote PlatformIO targets and packaging pass on the same head. Local C++ compiler execution is unavailable in this session; no firmware was flashed.
- **Finish blockers:** actual sonar and Lucky D+T interface, controller/hardware identities and wiring, RF/STOP timing, production dual-core runtime, electrical signoff, mechanical fit, and prototype/water acceptance require physical parts or measurements. Keep output drivers and production radio-worker ownership gated. Boat VER014 / Remote VER028 remain unchanged.
- **Official firmware markers:** Boat VER014 / Remote VER028; unchanged.
- **BOM:** refreshed the two current Sonar IC candidates from DigiKey Germany listings on 2026-12-08. Bulgarian VAT planning subtotal is €6.59 for U1/U2 before shipping; no complete-project subtotal was re-quoted.

## Historical project updates migrated from the former root README

The following content is retained as historical context. Its statuses and next-step statements describe the time they were written; use the continuation checkpoint and endpoint master documents for current status.

---
> **R30H-116 CLOSEOUT — 2026-11-24 — PAUSED:** All current development saved on `platformio-unified-r30h20`; next session begins **R30H-117 (not started)**. R30H-116 latency/lifecycle CI #45340287169 PASS; standalone Boat/Remote/Remote integrated bench compile #45340310819 all PASS; Remote host #45340281048 and package #45340321334 PASS. Boat primary #45340281060 PASS; Remote target was running at inspection. Targeted active-path consistency review and fixes 41fbc12 / 652d1b2 (sticky E22 fault revokes backup health) / 4447a9c (foreign-task touch released). New closeout CI must be checked. Production remains single-owner; diagnostic dual-core pipeline not activated. Remote synchronous joystick calibration, SD/LVGL service gaps, vendor bus ownership and application/session/ACK migration remain open. [Closeout report](https://github.com/vankatad4-hue/BaitBoat-Update/blob/platformio-unified-r30h20/docs/R30H116_DUAL_CORE_CLOSEOUT.md). Physical gates unsigned; upload denied; official Boat VER014 / Remote VER028 unchanged.

> **R30H-60 CLEANUP / DUAL-CORE PREPARATION — 2026-11-23:** Audited 1,090 tracked repository files (534 Boat, 412 Remote at inspection). Verified `Remote/releases/CHANGELOG_MASTER_VER024.md` is **fully embedded verbatim** in VER026 and removed only that redundant file; retained older changelogs with nonidentical history, release ZIPs, and all active source files. Added [`docs/R30H60_SOURCE_CONSOLIDATION_DUAL_CORE_PLAN.md`](docs/R30H60_SOURCE_CONSOLIDATION_DUAL_CORE_PLAN.md) with staged FreeRTOS core-ownership and bounded STOP-priority queue design. **No application tasks moved to a second core yet**; migration requires explicit synchronization and regression tests. Last verified PlatformIO Boat+Remote PASS [45256674129](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45256674129); Remote host PASS [45256674397](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45256674397). New cleanup CI pending. Official Boat VER014 / Remote VER028 unchanged.

> **R30H-59 VERIFIED PROJECT SYNC — 2026-11-23:** Branch `platformio-unified-r30h20`. **Boat + Remote PlatformIO target compilation PASS** ([run 45256674129](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45256674129)); **Remote portable host PASS** ([45256674397](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45256674397)); **Boat portable host PASS** ([45256536346](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45256536346)); **source inventory PASS** ([45256536337](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45256536337)); **project ZIP packaging PASS** ([45256697807](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45256697807)). R30H-52–58: corrected LoRa mission request timeout across nRF recovery; retry only on admitted transport; expired pending requests even with both links down; corrected host simulation to record backup admissions; renamed Boat PlatformIO entry to `Boat/source/boat_platformio_entry.cpp` and updated source audit, resolving stale-file CI failures. No hardware flashed or physically accepted. **Official Boat VER014 / Remote VER028 unchanged.** Next R30H-60: authenticated mission ACK/STOP priority cross-radio failover simulation and regression tests; physical RF, GPS, GPIO and sonar remain unverified. Dedicated hardware failsafe devices/tests remain out of scope per project decision.

> **PROJECT-WIDE SYNC R30H-51 — 2026-11-23:** Active development branch `platformio-unified-r30h20`; official releases **Boat VER014 / Remote VER028** unchanged. R30H-46–50: Boat correlated LoRa mission feedback buffered and retried when E22 busy, one-entry reply protected against duplicate overwrites and session rollover; backup-only PAUSE/CANCEL tested for idempotency; Remote mission retry is counted only on successful transport admission. **Evidence:** Boat host [PASS](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45253707352), Remote host [PASS](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45254019636), ZIP package [PASS](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45254220041). Boat+Remote PlatformIO target build [IN PROGRESS at last inspection](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45254019638), **not verified PASS**. Actual RF interoperability, GPIO/electrical bring-up, end-to-end mission, UI/map target integration and CHIRP sonar remain open. Independent hardware failsafe devices and dedicated safety acceptance tests are excluded by owner decision; retain ordinary functional integration testing. See [continuation checkpoint](docs/CONTINUATION_CHECKPOINT_VER001.md).

> **ACTIVE DESIGN DECISION — 2026-11-23 (supersedes earlier hardware-safety requirements):** The owner explicitly excludes dedicated independent hardware failsafe electronics and hardware-safety acceptance/signoff tests from the Flytec V080 project scope. Do not propose, require, purchase, or block software development/release planning on external safety cutoff relays/contactors, external watchdog/power-cut modules, independent current-zero sensors, hardwired STOP safety monitor, or independent coil limiter. Implement STOP, output-off, radio-loss RTH/STOP, low-battery response, watchdog recovery, one-coil-at-a-time and pulse limits in software with the existing ESP32, MCP23017, MDD20A and EKM014. Retain functional firmware unit/integration tests, PlatformIO builds, RF interoperability and ordinary electrical bring-up checks; these are not dedicated hardware failsafe tests. Do not describe software STOP/ACK, GPIO readback or watchdog reset as proof that physical current is zero. Previous R30H-10/R30H-12 hardware-safety gates and R30H-27 independent-feedback signoff are **RETIRED / NOT APPLICABLE BY OWNER DECISION**, not passed. Historical files remain archived as historical context and do not override this decision. No physical hardware tests have been run. Official Boat VER014 / Remote VER028 unchanged.

> **Priced full-project BOM VER001 — 2026-11-23:** [63-line purchase register](docs/archive/revisions/procurement/Flytec_V080_Full_BOM_Prices_2026-11-23.csv) and [budget/pricing gates](docs/archive/revisions/PROJECT_PRICED_BOM_VER001.md). **Boat €346.47 + Remote €389.71 = €736.18** provisional base, excluding dedicated hardware failsafe devices (out of scope), any selected CHIRP sonar, taxes/delivery differences and hardware tests. Retained Boat shell/motors/solenoids/3S4P pack counted at €0 new purchase; candidates and estimates are not confirmed orders. Official Boat **VER014** / Remote **VER028** remain frozen. Active PlatformIO Boat architecture uses ESP32-S3-DevKitC + HGLRC M100 PRO, **not** older Heltec Tracker draft.

> **R30H-27 (2026-11-23) — physical feedback provenance and STOP/current-zero separation:** Audited the active Boat runtime, historical R48 dual-contactor adapter, R30C ONE-common-3S feedback contract and uncommissioned R30D read-only diagnostic. **No real physical output driver or independently verified safety input is attached.** New read-only `Boat/source/boat_feedback_provenance_audit.h` classifies seven observed source types (separate contact/current/limiter/voltage vs software command echo or MCP23017 output register readback), but has `PHYSICAL_FEEDBACK_SIGNOFF_COMPLETE=false` and **cannot authorize load current or certify current zero**. A new [18-line unsigned provenance register](Boat/docs/BOAT_R30H_27_FEEDBACK_PROVENANCE_MATRIX.csv) maps every safety/feedback field to missing hardware evidence, polarity, timestamp, independent test and required fail-closed behavior. Host C++ fault tests, Python inventory audit and mutation tests reject spoofed source type/ID, invalid/stale observations, unsigned evidence and even simulated `STOP=1` used as electrical proof. Physical acceptance remains R30H-10 **12 NOT_RUN / 6 BLOCKED** and R30H-12 **7 NOT_RUN / 5 BLOCKED**. **Boat VER014 / Remote VER028 unchanged.** [Technical report](docs/R30H_27_FEEDBACK_PROVENANCE_AND_STOP_MEASUREMENT.md) · [Future bench procedure](Boat/docs/BOAT_R30H_27_STOP_CURRENT_ZERO_BENCH_PROCEDURE.md). [Boat host CI](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45213945400) and [source audit](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45213945722) PASS at executable commit `5fec767f`; [Boat/Remote PlatformIO CI](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45213945498) must be checked for its final result. All observations remain **software-only**.

> **R30H-26 (2026-11-23) — persistent physical-output feedback contradiction after STOP:** Added production Boat `boat_r30h26::OutputOffFeedbackGuard` and integrated it into `BoatApplicationPort`. After an accepted OFF request, locally fresh, valid feedback that still reports energized motor activity at **250 ms**, or a non-idle release mechanism at **500 ms**, now irreversibly latches the existing application driver fault/STOP path. Repeated OFF requests never postpone those deadlines; 32-bit `millis()` rollover is covered. Faults reassert `disable()`, reject subsequent controls and report **STOP=UNKNOWN**, not claimed current-zero. A pending manual one-shot fault ACK is explicitly rejected with physical STOP state **UNKNOWN**, preventing a pre-STOP sample from being misrepresented as post-STOP proof. New portable host guard test and actual `BoatApplicationPort.cpp` simulations for stuck motor and stuck coil are connected to Boat host, PlatformIO and mutation-audited safety gates. **Boat host tests** [#45211469334](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45211469334), **Remote host tests** [#45211469197](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45211469197), **source audit** [#45211469211](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45211469211) and **both PlatformIO targets** [#45211469212](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45211469212) must be checked for their final CI conclusions. [R30H-26 technical report](docs/R30H_26_STUCK_OUTPUT_FEEDBACK_GUARD.md). **Software-only**; actual relay current, independent power cutoff and STOP-to-zero are unmeasured; settling times are provisional software thresholds. Physical acceptance R30H-10 **12 NOT_RUN / 6 BLOCKED** and R30H-12 **7 NOT_RUN / 5 BLOCKED**. Official **Boat VER014 / Remote VER028** unchanged.

> **R30H-25 (2026-11-23) · physical-driver fail-closed latch and radio-session neutral rearm:** Boat's **production** application adapter `Boat/source/boat_application_port.cpp/.h` and motor supervisor now (a) require a fresh authenticated **neutral** manual input on a noninitial radio-session generation change or local fault before accepting nonzero manual sticks; and (b) permanently refuse all subsequent actuator commands in the same application instance after `BoatPhysicalDriver::apply()` reports failure, reasserting `disable()`, rejecting queued requests and reporting physical STOP as UNKNOWN rather than claiming current zero. One-shot sensor-read failure locally STOP-latches; fresh primary CLEAR_STOP plus neutral is required for controlled *software* recovery. A 9.8-V simulated pack collapse also remains STOP after voltage and session recovery. New host-only suites use real `BoatApplicationPort.cpp` with replaceable stubs and run in Boat host and PlatformIO CI, plus mutation-enforced source audit. **Boat host PASS [#45209114670](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45209114670)** at source commit `6f51c14c`; verify [both PlatformIO targets](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45209114729) before declaring PASS. [R30H-25 report](docs/R30H_25_DRIVER_FAULT_AND_NEUTRAL_RECOVERY.md). **No hardware tests or physical STOP/current-zero acceptance**; R30H-10 12 NOT_RUN / 6 BLOCKED, R30H-12 7 NOT_RUN / 5 BLOCKED. Boat **VER014**, Remote **VER028** remain frozen.

> **R30H-24 (2026-11-23) · local navigation witness, `millis()` rollover and application battery retry regression:** Boat's real actuator supervisor now independently refuses autonomous motor output on locally **stale GNSS/heading, invalid geofence/accuracy or invalid compass angle**, even if an earlier calculated navigation result is still marked valid. No manual-control/STOP admission is loosened. New host suites `boat_r30h24_wrap_failsafe_test.cpp` and `boat_r30h24_application_wrap_test.cpp` exercise exactly 100/300/2,000-ms local sample boundaries over 32-bit rollover; manual motor lease 200 ms; coil pulse and 500-ms idle-feedback deadline across rollover; backup-only interruption/no coil replay; battery low-RTH latch after 3 seconds, one Home request despite repeated 10.7-V reports; and immediate 9.8-V critical STOP with no auto-rearm. **Boat host CI PASS** at [#45207416020](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45207416020) on `1c21d511`. [Full report](docs/R30H_24_WRAP_NAV_INPUT_APPLICATION_BATTERY.md). Check [Boat+Remote PlatformIO CI](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45207416065) conclusion for the same executable commit before calling target PASS. **Physical hardware/RF safety gates remain locked:** R30H-10 12 NOT_RUN / 6 BLOCKED; R30H-12 7 NOT_RUN / 5 BLOCKED. Official Boat **VER014** / Remote **VER028** unchanged.

> **R30H-23 (2026-11-23) — integrated simulated local failsafe acceptance matrix:** New `Boat/tests/boat_r30h23_failsafe_integration_test.cpp` exercises production Boat radio watchdog, 10,000-ms authenticated dual-link-loss gate, mission controller, motor/coil supervisor, locally sampled GNSS/heading/safety feedback, Home-record validation, and shared-3S battery/critical-voltage guards. **Software-only** scenarios include immediate STOP before 10s; eligible local Home-only navigation after 10s; backup-only continued outbound mission without release permission; 15 independently invalid Home-admission inputs; seven mid-RTH faults; 3-second low-battery RTH and immediate 9.8V critical STOP; interrupted coil with no replay; and primary STATUS=UNKNOWN when feedback is invalid. CI: [Boat host run #45205207217](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45205207217), [PlatformIO run #45205207291](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45205207291); verify exact commit verdict before announcing PASS. [R30H-23 engineering report](docs/R30H_23_LOCAL_FAILSAFE_SIMULATION.md). **No live hardware acceptance:** R30H-10 12 NOT_RUN / 6 BLOCKED, R30H-12 7 NOT_RUN / 5 BLOCKED. Boat VER014 / Remote VER028 unchanged.

> **R30H-22 (2026-11-23) — two-endpoint authenticated STOP / ACK / STATUS failure-injection simulation:** New portable `tests/r30h22_dual_stop_scheduler_test.cpp` composes **production Boat STOP ACK/status priority outboxes, Remote bounded STOP retry, Remote ACK tracker/confirmation gate, and each endpoint's real 32-byte HMAC/CRC/command/payload codecs**. Tests busy TX, first-packet drops, failed Boat ACK TX, UNKNOWN feedback, all-STOP/ACK/STATUS loss, timeout/retry exhaustion, duplicate ACK, new STOP ID and new session/epoch key. Fixed cross-endpoint duplicate declarations with one shared portable payload-header guard; neither wire ABI nor operational GPIO changed. **Boat host PASS [#45201870070](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45201870070), Remote host PASS [#45201870153](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45201870153), source audit PASS [#45201870177](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45201870177) on `e1475248`; PlatformIO verdict must be checked for the same source commit. [R30H-22 report](docs/R30H_22_DUAL_ENDPOINT_STOP_SCHEDULER.md). This is **logical software evidence only**, not real RF delay/current-zero or hardware commissioning. R30H-10 **12 NOT_RUN / 6 BLOCKED**, R30H-12 **7 NOT_RUN / 5 BLOCKED**; **Boat VER014 / Remote VER028 unchanged.**

> **R30H-21 (2026-11-23) · `platformio-unified-r30h20` · primary nRF STOP/STATUS TX sequence-budget fix:** Boat now checks that an ordinary primary TX slot is truly free **before** assigning a 16-bit authenticated frame sequence to heartbeat, mission feedback, noncritical telemetry and ordinary command ACKs. Pending STOP ACK and latest authoritative STATUS preempt these messages; the separate LoRa path and STOP ACK retry budgets are unchanged. Portable 50,000-attempt busy-TX scheduling stress and 1,024-frame authenticated Boat/Remote CRC/HMAC/loss/replay/STATUS tests added, plus mutation-enforced source audits and PlatformIO CI. [Engineering report](docs/R30H_21_PRIMARY_TX_BUSY_SEQUENCE_BUDGET.md). A host PASS verifies only simulated software; check CI against exact new HEAD. **R30H-10 12 NOT_RUN / 6 BLOCKED, R30H-12 7 NOT_RUN / 5 BLOCKED; Boat VER014 / Remote VER028 unchanged.**

> **R30H-20 (2026-11-23) — NEW PRIMARY BRANCH [`platformio-unified-r30h20`](https://github.com/vankatad4-hue/BaitBoat-Update/tree/platformio-unified-r30h20).** Complete tracked-file project inherited from `hardware-ready-dual-radio-r1` at `e0b6220d`; source, UI, CAD, documents, tests and previous releases retained. Added a VS Code / PlatformIO audit/build/test/snapshot command (`tools/flytec.py`), full-project Git-tracked ZIP/SHA256 manifest, CI triggers for the new branch, and authenticated 32-byte STOP/ACK/STATUS fault tests compiled separately against Boat and Remote protocol source. Fixed critical battery STATUS reserved `0x80` bit and invalid STATUS outbox priority starvation. This is **compile-only software development, not physical approval**; CI results require exact-commit verification. [R30H-20 handoff](docs/PLATFORMIO_UNIFIED_R30H20.md). **R30H-10 12 NOT_RUN / 6 BLOCKED; R30H-12 7 NOT_RUN / 5 BLOCKED; Boat VER014 / Remote VER028 unchanged.**

> **R30H-19 (2026-11-23) — prioritized real Boat STATUS after STOP ACK:** A new one-slot/latest-status outbox prevents 100 ms heartbeat TX from starving the subsequent 200 ms Boat STATUS. Scheduler order: nRF TX completion → authenticated RX → correlated STOP ACK → latest STATUS → heartbeat → optional diagnostics/UTC. Each STOP or session/PHY fault invalidates prior STATUS; snapshots expire after 300 ms. No synthetic stopped reading: status still comes only from application safety/output-feedback samples. Integrated portable Boat ACK + STATUS + Remote gate simulation and source/CI audits added. **Boat host test PASS** on code commit 7863ea0; both PlatformIO targets on code commit 99a7046 require final CI verdict. [R30H-19 report](docs/R30H_19_STOP_ACK_STATUS_INTEGRATION.md). Physical R30H-10 **12 NOT_RUN / 6 BLOCKED**; R30H-12 **7 NOT_RUN / 5 BLOCKED**. Boat VER014 / Remote VER028 unchanged.

> **R30H-18 (2026-11-23) — Boat STOP ACK priority under nRF24 TX-busy:** Boat now retains a single command-ID STOP ACK when its primary RF24 TX slot is occupied, sends it before heartbeat/mission/diagnostic traffic and retries failed radio TX within 8 admissions / 75 ms gap / 2.5 s maximum age. Session/PHY fault resets the outbox. This is an ACK delivery improvement, **not physical STOP or current-zero evidence**; Remote still requires matching authenticated STOP ACK **and subsequent fresh primary stopped-STATUS**. [R30H-18 technical report](docs/R30H_18_BOAT_STOP_ACK_TX_BUSY_PRIORITY.md). Portable Boat host CI PASS on code revision 8ce51f7; PlatformIO outcome must be checked on latest source revision. Physical R30H-10 **12 NOT_RUN / 6 BLOCKED**, R30H-12 **7 NOT_RUN / 5 BLOCKED**; Boat VER014 / Remote VER028 frozen.

> **R30H-17 (2026-11-23) — correlated STOP ACK / primary STATUS evidence:** A newly pressed STOP can no longer be confirmed solely by a previously emitted Boat `stopState=1` status. Remote now requires an authenticated **matching command-ID STOP ACCEPTED/EXECUTED ACK**, followed by fresh primary Boat stopped-status. Until then the STOP latch remains asserted. The 8-admission / 150-ms / 2.5-s bounded retry policy remains; after the 8th admission heartbeat is permitted so Boat can send feedback, without unlocking movement. [R30H-17 report](docs/R30H_17_STOP_ACK_STATUS_CORRELATION.md). All physical R30H-10/R30H-12 STOP/current-zero gates still unsigned; compile-only and releases Boat VER014 / Remote VER028 frozen.

> **R30H-16 (2026-11-23) — bounded primary nRF STOP retransmission:** Remote now keeps STOP queued after an nRF buffer-admitted TX; it reattempts at most **8 transmissions** and at least **150 ms apart** within a **2,500 ms local deadline**, preserving command ID and preempting ordinary primary heartbeat. Only authenticated Boat STATUS `stopState==1` clears pending STOP and its confirmation latch; ACK ACCEPTED or TX admission does not. Queue resets on session/bridge fault/expiry; local STOP confirmation requirement remains asserted on failure. [Full R30H-16 report](docs/R30H_16_STOP_DELIVERY_CONFIRMATION.md). Code-commit host CI Boat #45133874972 PASS, Remote #45133874907 PASS, source inventory #45133874893 PASS; target compile verdict check [PIO #45133874886](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45133874886). No physical signoff: R30H-10 12 NOT_RUN/6 BLOCKED; R30H-12 7 NOT_RUN/5 BLOCKED. Boat 014 / Remote 028 unchanged.

> **R30H-15 — Remote primary nRF24 STOP TX-busy priority (2026-11-23):** Fixed a STOP packet-admission gap: if nRF TX is busy the authenticated STOP is now queued locally and reattempted **before primary heartbeat/mission traffic**, with unchanged command ID, a maximum 2,500 ms local age, and clearing on session reset/bridge fault. Backup E22 STOP admission still runs separately. Local queue acceptance is **NOT** Boat receipt, physical STOP or current-zero. Portable queue/fault tests and an order-sensitive source audit added. [R30H-15 details](docs/R30H_15_REMOTE_STOP_TX_PRIORITY.md). Physical R30H-10 **12 NOT_RUN + 6 BLOCKED** and R30H-12 **7 NOT_RUN + 5 BLOCKED**, all unsigned; hardware/RF/actuator/upload locks unchanged; Boat VER014 / Remote VER028 frozen.

> **R30H-14 (2026-11-23) — nRF24 cross-endpoint source integration:** Boat RF24 RX is now polled **once per main radio tick** and bounded to the 3-deep hardware FIFO; `receiveFrame()` only drains its software queue. Real RF read and STOP latency **NOT MEASURED**. Host mocks cover CRC rejection, TX-in-progress isolation, 120 ms pending watchdog and consistent Boat/Remote channel 76, 250 kbps, CRC16, 32-byte frames, retries and opposing TX/RX pipe addresses. [R30H-14 report](docs/R30H_14_CROSS_ENDPOINT_RF_INTEGRATION.md). Latest source-only host CI Boat **#45131342414 PASS**, Remote **#45131342373 PASS**, inventory **#45131342360 PASS**; latest PlatformIO **#45131671825 Boat PASS / Remote PASS**. All 18 H10 and 12 R12 physical gates still unsigned; Boat VER014 / Remote VER028 unchanged.

> **CURRENT R30H-13 PlatformIO source migration (2026-11-23):** All **208 active** Boat/Remote source files covered by [repository-wide audit](docs/R30H_13_PLATFORMIO_SOURCE_MIGRATION.md); 17 exact shared protocol pair checks. Remote obsolete direct-SPI RF24 code archived, dead Remote RF24 dependency removed, Boat nRF TX 120 ms software watchdog/fail-closed transport handling added. VS Code multi-root tasks and optional local licensed LVGL font staging available. Both endpoints remain PlatformIO **compile-only**, independent physical STOP unverified; all 18 R30H-10 + 12 R30H-12 physical evidence gates unsigned. Versions Boat **014** / Remote **028** frozen. CI results must be read per last commit; target build PASS is not hardware acceptance.

> **R30H-12 source-only update (2026-11-23):** [Bridge latency and acceptance guide](Remote/docs/REMOTE_R30H_12_BRIDGE_LATENCY_AND_ACCEPTANCE.md) + [12 unsigned physical measurements](Remote/docs/REMOTE_R30H_12_PHYSICAL_MEASUREMENTS.csv). SC18IS606 write/read operations now have a **12 ms post-call software deadline**, reject late success, and never replay an ambiguous non-idempotent SPI transaction. The modeled nominal `sendFrame()` uses **1,089 I²C wire bits**, a theoretical **10.89 ms at 100 kHz / 2.723 ms at 400 kHz**, excluding any SPI, RTOS, clock stretching, queueing and Wire API blocking. **These are not measured STOP delays or a guarantee.** Remote host tests [#45127040546](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45127040546) PASS; fresh target builds after this change are unconfirmed at this document edit. The 18 original physical gates remain 12 NOT_RUN + 6 BLOCKED; **the 12 new probes have no physical PASS**. No nRF CE fail-LOW hardware signoff, upload or actuator authorization. Boat VER014 / Remote VER028 unchanged.

> **CURRENT DEVELOPMENT HANDOFF — R30H-11, 2026-11-23:** The Remote nRF24 candidate transport now uses a **separate, ready-made NXP SC18IS606-EVB I²C→SPI bridge** rather than Waveshare direct GPIO or its TF SPI. On the NXP evaluation board: I²C 7-bit candidate `0x28` (EVB 8-bit write `0x50`); `JP1-7 SS0 → nRF CSN`, `MCP23017@0x21 GPA0 → nRF CE`; **JP1-5 SS2 stays UNCONNECTED (reset-state SPI select may drive HIGH); JP1-6 SS1 is already connected to an onboard EEPROM and must NOT be used for CE**. EVB JP1-2/3/4 carries independent SCK/MOSI/MISO. Waveshare `GPIO11/12/13` remain TF-only; no SD/nRF SPI sharing or CS arbitration is needed **if physically wired as specified**. Existing `GPIO6` SD dummy-CS and `GPIO15` RS485 are untouched. No new ESP32 GPIO or additional MCU is needed. MCP23017 GPA0 must be initialized LOW before output mode, with a real pull-down; its retained latch during MCU reset and behavior on I²C loss still require physical supervision and acceptance. This is a **software candidate and not a hardware part approval**. `REMOTE_NRF_PIN_AUDIT_SIGNED=0`, `REMOTE_NRF_BRIDGE_HARDWARE_AUDIT_SIGNED=0`, `REMOTE_NRF_BRIDGE_RF_INTEROPERABILITY_VERIFIED=0`; RF, flashing and actuator outputs stay denied; Boat `VER014` / Remote `VER028` unchanged. [Detailed bridge plan](Remote/docs/REMOTE_R30H_11_ISOLATED_NRF_SPI_BRIDGE.md).

> **CURRENT R30H-10 PROJECT STATE — 2026-11-22 (GPIO map and continuation synchronization)**
>
> **R30H-10 GPIO decision:** [Boat candidate map](Boat/docs/BOAT_R30H_10_PIN_MAP.csv) retains GNSS UART 4/5, I²C 7/8, nRF CSN9/CE10/SPI11–13/IRQ21, E22 6/14–18, and blocked motor PWM39/40; GPIO1/2/41/42 are safety-reserved. [Remote resource map](Remote/docs/REMOTE_R30H_10_PIN_MAP.csv) retains I²C8/9, TF SPI11–13, external ADS1115 0x4A/MCP23017 0x20+0x21/SC16IS750 0x48. **Remote nRF CE/CSN are now deliberately `-1/-1`, not GPIO6/15** (SD dummy-CS and onboard RS485 conflicts); shared TF/CH422G EXIO4 SPI arbitration remains unresolved. No validated PPS pin on either endpoint (`-1`). [Engineering report](docs/R30H_10_GPIO_RESOURCE_EVALUATION.md).
>
> **Checked development evidence (2026-11-22):** Boat and Remote portable host tests passed on GPIO commit `bb8daa2` ([Boat #45066383547](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45066383547), [Remote #45066383423](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45066383423)); source inventory passed after guard correction `c8ff6e9` ([#45066535687](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45066535687)). **Both Boat and Remote PlatformIO target jobs PASSED** in [#45066383457](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45066383457) for the GPIO source revision; compilation-only, no flashing. Boat reference target passed [#45066383455](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45066383455).
>
> **Physical hardware status:** 18 R30H-10 gates remain unsigned (12 `NOT_RUN`, 6 `BLOCKED`); Independent STOP/current-zero, separate solenoid pulse limiter/watchdog, nRF/E22 acceptance, real GPS/PPS measurements, motor/coil power and firmware upload are **NOT approved**.
>
> **Versions:** Boat `VER014`, Remote `VER028` remain unchanged; packaging is a development snapshot, not a signed firmware release. VS Code + PlatformIO is primary; Arduino reference CI is secondary.
>
> This banner takes precedence over historical GPIO or build wording further down.

# Flytec V080 modular bait-boat retrofit

Active development branch: `platformio-unified-r30h20` (preserved parent: `hardware-ready-dual-radio-r1`)

This repository contains the Boat controller, handheld Remote, firmware, hardware decisions, tests and commissioning procedures for the Flytec V080 retrofit.

## Current hardware authority

- **Boat:** [Hardware Selection R20](Boat/docs/BOAT_HARDWARE_SELECTION_R20.md)
- **Remote:** [Remote project master status](Remote/docs/PROJECT_MASTER_STATUS.md)
- **Battery/RTH behavior:** [R79 low-battery failsafe](Boat/docs/BOAT_R79_LOW_BATTERY_FAILSAFE.md)
- **Bench procedure:** [R79 battery and radio-loss dummy-load test](Boat/docs/BOAT_R79_LOW_BATTERY_BENCH_TEST.md)
- **Continuation checkpoint:** [CONTINUATION_CHECKPOINT_VER001.md](docs/CONTINUATION_CHECKPOINT_VER001.md)
- **Progress review:** [PROJECT_PROGRESS_REVIEW_R1.md](docs/PROJECT_PROGRESS_REVIEW_R1.md)
- **Historical archive:** [docs/archive/2026-11-22](docs/archive/2026-11-22/README.md)

Older Heltec Wireless Tracker/SX1262 and central-carrier-PCB documents are archived. The active design uses ready-made modules and removable wiring; no custom PCB is required.

## VS Code + PlatformIO — primary development environment (R30H-10)

**From 2026-11-22, VS Code + PlatformIO is the primary IDE/build/CI path for Boat and Remote.** Both real source trees compiled in [PlatformIO GitHub Actions #45063024581](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45063024581). Arduino CLI is retained as a **secondary compatibility regression**; its older ESP32 Arduino core is not the primary development toolchain.

- [Primary PlatformIO workflow and Windows commands](docs/PLATFORMIO_PRIMARY_WORKFLOW_R30H10.md), [multi-folder VS Code workspace](Flytec_V080.code-workspace).
- [Boat PlatformIO configuration](Boat/platformio.ini): ESP32-S3-DevKitC-1 N32R16V, 32 MB OPI flash / 16 MB OPI PSRAM.
- [Remote PlatformIO configuration](Remote/platformio.ini): Waveshare ESP32-S3-Touch-LCD-4.3 Standard, 16 MB QIO flash / OPI PSRAM, LVGL 9.6.0.
- [Primary compile CI](.github/workflows/platformio-migration-build.yml), [historical parallel-migration troubleshooting guide](docs/PLATFORMIO_VSCODE_MIGRATION_R1.md).
- [R30H-10 physical test protocol](Boat/docs/BOAT_R30H_10_HARDWARE_ACCEPTANCE.md) and [18 unsigned physical acceptance gates](Boat/docs/BOAT_R30H_10_PHYSICAL_GATES.csv).

Build from a VS Code / PlatformIO terminal (compile-only):

```powershell
pio run -d Boat -e boat_n32r16v_diagnostic
pio run -d Remote -e remote_waveshare_43_diagnostic
```

Boat uses one guarded PlatformIO entry adapter for its nested sketch; Remote compiles its root `.ino` **once** and does not use a second adapter. `espressif32 @ 8.0.0` includes Arduino-ESP32 core 3.3.12. The former Arduino CLI core 3.0.2 remains a comparison for regressions.`n
**Strict hardware separation:** both PlatformIO upload actions remain blocked; source RF/marker flags stay 0/-1; Remote GPIO6 (nRF CE / SD dummy-CS) and GPIO15 (nRF CSN / RS485) remain unsigned physical conflicts. Never connect MDD20A VM or EKM014 VH for RF-only tests. Real RF, GNSS/PPS, GPIO levels and the **independent physical STOP/current-zero** hardware have **not passed physical acceptance**. Boat VER014 / Remote VER028 unchanged. No successful compile unlocks actuators or release firmware.

## Boat hardware baseline

| Function | Active selection |
|---|---|
| Main controller | ESP32-S3-DevKitC-1-N32R16V |
| GNSS and compass | HGLRC M100 PRO with QMC5883L |
| IMU/barometer | GY-91 (MPU-9250 + BMP280) |
| Primary radio | nRF24L01+ PA/LNA |
| Backup radio | EBYTE E22-900T22S |
| I/O expansion | MCP23017 |
| Battery voltage sensor | **Ardboard INA231 product 1491, BUS-only**, 3.3V, 0x40 candidate |
| Motor driver | Cytron MDD20A dual channel |
| Four-channel release driver | EKM014 |
| Main 5V rail | Olimex DCDC6-16-TO5 |
| EKM014 logic 5V | TRACO TSR 2-2450 |
| Sensor/RF 3.3V rails | 2× Pololu D24V10F3 #2830 |
| Boat battery | 3S4P 18650 Li-ion, 11.1V nominal, ~10Ah, 20A BMS |

**R27 current selection:** Boat battery sensing uses **Ardboard INA231 product 1491 in VBUS-only mode**, separate from the 20A current path. Never connect the board's 0.1Ω R100 shunt in series with the battery or motor loads. Battery sense and all actuator supplies remain uncommissioned/disconnected until actual PCB/pin validation. See [R27 selection and acceptance](Boat/docs/BOAT_R27_INA231_SELECTED_VOLTAGE_ONLY.md). The former ADS1115 divider/R21 documents are historical.

## Remote hardware baseline

- Waveshare ESP32-S3-Touch-LCD-4.3 Standard, 800×480, LVGL 9.6.
- nRF24L01+ PA/LNA primary link and E22 backup link.
- 1S4P 18650 remote battery pack.
- SD-backed offline maps and up to 16 saved waypoints.
- Bulgarian operating interface and joystick calibration.

The Remote shows the **Boat** battery voltage and estimated charge separately from the Remote's own battery. Green means OK, yellow means mid-level/recharge recommended, red means low. Stale or missing Boat battery telemetry is shown as unavailable, never as a fabricated percentage.

## R79 low-battery behavior

The Boat measures its own 3S pack locally; radio connectivity is not required for the decision.

- Above 11.4V: green.
- 10.8–11.4V: yellow.
- At or below 10.8V for 3 seconds: red; hold outbound mission motion and initiate validated Home diversion.
- At or below 10.2V for 1 second: critical STOP.
- At or below 9.9V: immediate critical STOP.
- **An invalid sample stops propulsion immediately**; a previously valid sample older than one second also fails closed.
- If an autonomous mission is active, low battery cancels the outbound target and remaining release sequence, then returns Home only with valid Boat NVS Home, navigation and local safety interlocks.
- If no autonomous mission is active, the Remote warns and manual return remains the operator's responsibility. A new mission is blocked at red.
- All hopper and hook outputs remain OFF during battery RTH. Critical battery overrides RTH and stops all outputs.

The voltage-to-percentage curve is an estimate, not coulomb counting. Thresholds are commissioning defaults and must be validated with the actual cell model, pack under load and calibrated divider before use on water.

## Radio-loss behavior

Both radio links lost: immediate STOP. After 10 seconds from the last accepted authenticated frame, local RTH is permitted only if an active eligible mission, matching CRC-valid Boat NVS Home, valid navigation and physical safety interlocks are available. Only Home navigation is allowed without radio; solenoids stay OFF.

## Software and hardware acceptance

Host tests and target builds are being run by GitHub Actions. A successful compile or host simulation does not prove physical sensor calibration, radio range, power integrity, motor-driver behavior or solenoid feedback.

The selected parts are not yet physically commissioned. The candidate GPIO map is documented, but all pin-audit flags remain unsigned until the purchased board revision is checked. Actual motors and solenoids must remain disconnected until the dummy-load procedures pass. Boat VER014 and Remote VER028 remain the current version markers; no physical acceptance or release bump is implied.

Sonar selection remains deferred.

## R22 isolated Boat battery-sensor bench

The [R22 ADS1115 battery bench sketch](Boat/hardware_test/ADS1115_Battery_Bench/ADS1115_Battery_Bench.ino) is built **separately from the Boat actuator firmware**. It is GPIO locked by default. Following a real physical pin/power audit, a private local header may enable I²C readout of ADS1115 raw codes and an uncalibrated pack-voltage estimate as serial CSV. It imports no radio, motor or solenoid code and grants **no safety authority**. See [R22 sensor commissioning instructions](Boat/docs/BOAT_R22_ADS1115_SENSOR_ONLY_BRINGUP.md). Both the Boat host tests and the main+locked-bench ESP32-S3 target compilation passed. Physical testing remains NOT_RUN.

## R23 Boat GPIO and modular wiring authority

[**R23 manufacturer-header GPIO and connection guide**](Boat/docs/BOAT_R23_GPIO_PINOUT_AND_HARNESSES.md) is the current physical-wiring *design* reference, with the [64-net CSV harness schedule](Boat/docs/BOAT_R23_MODULE_CONNECTION_MATRIX.csv). It confirms the **18 distinct DevKitC-1 GPIO/header positions**, 0x27 Waveshare MCP23017 address jumper expectation, E22-900T22S 26-pad mapping, 3.3V nRF24 supply, 3.3V-safe EKM014 control inputs, and selected four regulator rail roles. [The current R20 purchase register](docs/PROJECT_PURCHASE_REGISTER_R20.csv) has been reconciled: Pololu D24V10F3 #1 supplies nRF24; #2 supplies GY-91/INA231/MCP23017; E22 pad25 is supplied from main 5V. The optional Ardboard nRF socket adapter is **not** an alternative approved 5V power path.

The actual purchased PCB revision and headers, M100 PRO 5V-powered UART/I²C signal levels, E22 TXD/AUX levels, RF carriers, independent STOP/watchdog/current-zero hardware, battery ADC calibration and output dummy-load acceptance remain **unverified**. Firmware safety flags remain off and high-current motor/solenoid inputs must stay disconnected.

The [R23 electrical sign-off worksheet](Boat/docs/BOAT_R23_GPIO_AND_LEVEL_SIGNOFF.csv) enumerates 32 physical tests (18 GPIOs and 14 interface/power/safety checks), all **NOT_RUN**. The documented header mapping is not a signed physical acceptance.

## R24 boot/reset diagnostic follow-up

The [R24 shared MCP23017 boot/reset safety review](Boat/docs/BOAT_R24_BOOT_RESET_OUTPUT_SAFETY.md) records the manufacturer's EKM014 120 kΩ input pull-down behavior and adds a **non-actuating software register audit** covering both EKM014 GPA0–3 and MDD20A DIR GPB0–1. It includes simulated reset, active output and I²C-failure regression tests in Boat host CI. This is **not an independent electrical watchdog or cutoff**, does not claim coil-current-zero, and does not authorize motor/solenoid high-current wiring. All R23 electrical signoffs are still NOT_RUN; Boat VER014 / Remote VER028 unchanged.

## R25 isolated power and level safety review

The [R25 preflight](Boat/docs/BOAT_R25_POWER_LEVEL_PREFLIGHT.md) and [unsigned 28-gate evidence sheet](Boat/docs/BOAT_R25_POWER_LEVEL_EVIDENCE.csv) cover the selected four logic regulator rails, isolated M100 PRO/E22 logic levels, connector identities, PWM/coil boot idle behavior, ADC supply sequencing and physical STOP/watchdog/current-zero acceptance. All measurements remain NOT_RUN. The [R25 evidence checker](Boat/tools/verify_r25_preflight.py) rejects unsupported sign-offs and is run in CI in explicitly **unsigned** mode; passing this check does not commission hardware.

**Important:** R21 150kΩ/33kΩ ADS1115 battery divider must stay **disconnected from the 3S pack** until the ADC VDD versus AIN0 sequencing is engineered/qualified; an unpowered ADS1115 may otherwise see an out-of-limit input even though 2.272V at 12.6V pack is acceptable when VDD=3.3V. High-current MDD20A and EKM014 paths also remain physically disconnected. Boat VER014 / Remote VER028 unchanged.

## R26 battery-sense alternative research

The [R26 INA226 voltage-only module review](Boat/docs/BOAT_R26_INA226_VOLTAGE_ONLY_REVIEW.md) assesses TI INA226 as a potential **factory-assembled substitute** for the R20 ADS1115 divider module. TI explicitly supports measuring the 0–36V VBUS input even with chip supply off, avoiding the specific R21 ADC back-powering hazard. The [15-gate candidate acceptance sheet](Boat/docs/BOAT_R26_CANDIDATE_SIGNOFF.csv) is wholly **NOT_RUN**; identity/power/connector and series-shunt risks remain. A host-only INA226 voltage codec/test is compiled under Boat CI, with `INA226_HARDWARE_SELECTED=false` so no change reaches actual firmware or safety authorization. The current ADS1115 stays selected but must **not** have its pack-sense wire connected until safe sequencing is proven or the owner approves a vetted assembled replacement. Boat VER014 / Remote VER028 remain frozen. Independent hard STOP/coil feedback remains outstanding.

## R27 active Boat battery sensor selection

**Selected:** [Ardboard INA231 I²C product 1491](Boat/docs/BOAT_R27_INA231_SELECTED_VOLTAGE_ONLY.md), protected **VBUS-only 3S measurement**, NOT a series pack-current sensor. The physical Ardboard 0.1Ω shunt cannot be placed in the 20A motor/solenoid circuit. [21 physical acceptance checks](Boat/docs/BOAT_R27_INA231_ACCEPTANCE.csv) remain **NOT_RUN**. The retired ADS1115 polling path is software-blocked; real INA231 I²C acquisition awaits purchased-board inspection and bench tests. Until commissioned, no valid Boat battery safety sample exists and the Remote must show unknown rather than a fabricated charge level. Original versions Boat VER014 / Remote VER028 unchanged.

The [R27 10-net wiring override](Boat/docs/BOAT_R27_INA231_HARNESS_OVERRIDE.csv) supersedes the old ADS1115 connections in the R23 wire matrix only for the battery sensor; all new INA231 nets remain unwired or deliberately no-connect until exact board inspection.

## R28 logic-only prototype integration

Added [R28 INA231 acquisition and fault-simulation package](Boat/docs/BOAT_R28_INA231_LOGIC_SIMULATION.md): new-conversion `0x4122` BUS-only triggered measurement, CVRF check, 40ms timeout, staleness and I²C error rejection, Arduino `TwoWire` framing and Boat sensor interface integration. Local portable host tests passed; the exact latest Boat target/Actions results are not independently verified. The global hardware-commissioning flag, local pin/board/calibration flags and actuator output gates all remain OFF. No actual sensor or propulsion hardware has been commissioned. Boat VER014 / Remote VER028 frozen.

## R29 one common Boat power bus

**Owner-confirmed topology:** Both MDD20A motor power `VM` and EKM014 solenoid FET power `VH` connect to **one common 3S4P battery power bus and return** (parallel loads), **not separately isolated or independently switched motor/solenoid supplies**. EKM014 `VL` is still regulated 5V because it is a different logic voltage, derived from that same pack. [R29 eight-net wiring override](Boat/docs/BOAT_R29_SHARED_3S_BUS_CONNECTIONS.csv) and [integrated fault simulation](Boat/docs/BOAT_R29_SHARED_BUS_FAULT_SIMULATION.md) supersede old separate actuator power wording. No high-current wiring, common fuse, independent STOP/feedback or measured motor/coil currents are approved yet; the shared 20A BMS cannot by itself certify startup/stall current safety.

R29 adds host-only tests for R78 radio loss/conditional RTH, R79 battery critical STOP, R28 INA231 acquisition failure, invalid nav/stale safety, and one-hot software output shapes. Real physical driver commissioning remains false and Boot/Remote versions remain 014/028. New R29 GitHub CI status still unverified.

## R30A documented Boat prototype handoff

The current [R30A Boat assembly and physical-test handoff](Boat/docs/BOAT_R30A_PROTOTYPE_ASSEMBLY_HANDOFF.md) consolidates the historical R23 wire list, selected R27 INA231 voltage-only sensor and owner-confirmed R29 one-common-3S VM/VH power distribution into [73 effective connection rows](Boat/docs/BOAT_R30A_EFFECTIVE_ASSEMBLY_NETS.csv) (64 still unwired, 7 deliberate no-connects, 2 reference-only aliases). The [24 open acceptance blockers](Boat/docs/BOAT_R30A_READINESS_GATES.csv) and [17-subsystem software matrix](Boat/docs/BOAT_R30A_SOFTWARE_INTEGRATION_MATRIX.csv) document what is and is not complete. R30A adds a **default-locked INA231 sensor-only bench sketch** and source-consistency CI; no new hardware, custom PCB or separately switched motor/solenoid bus.

**Boundary:** This is documentation for procurement, unpowered inspection/assembly planning and later logic-only testing after real PCB/rail signoff. It is **not** a released powered motor/coil design, and the default `Flytec_Boat.ino` is still a non-actuating diagnostic. The one 3S BMS supply, power wiring ratings, independent failsafe hardware, release current feedback and complete installed HAL remain unverified. Boat VER014 / Remote VER028 unchanged.

## R30B shared 3S application power-fault guard

[Boat R30B brownout/freshness testing](Boat/docs/BOAT_R30B_SHARED_SUPPLY_FAULT_SIMULATION.md) now covers an application-integrated local battery-evidence veto for shared-bus power faults, INA231 staleness, missing conversions and critical battery. [Boat host CI](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45043490071) passed. The physical driver, independent STOP, actual wiring/connector current ratings and full operational Boat firmware are **not** commissioned. Releases remain Boat VER014 / Remote VER028.

## R30C one shared 3S supply — physical safety feedback pending

The Boat's [R30C physical feedback contract](Boat/docs/BOAT_R30C_ONE_BUS_SAFETY_FEEDBACK_CONTRACT.md) identifies a remaining mismatch between legacy dual-contactor firmware assumptions and the selected ONE 3S4P pack shared by Cytron MDD20A VM and EKM014 VH. R30C defines a software-only review contract for ONE common DC-rated disconnect and separate hardwired STOP/watchdog/current-zero/coil limiting functions, without adding or energizing hardware. `COMMON_BUS_HARDWARE_COMMISSIONED=false` preserves the output lock, and all physical approval gates remain OPEN.

## R30E — local-only Boat safety fault telemetry

The Boat now has documented [R30E local fault reasons and diagnostic envelope](Boat/docs/BOAT_R30E_LOCAL_FAULT_TELEMETRY.md), with a default-locked USB serial report and portable host tests for the read-only common-bus safety inputs. An actual hardware safety reader is still unselected; the report correctly states `NO_READER`, not healthy. This is **not** authenticated Remote RF telemetry or a safety-override command. Shared 3S motor/solenoid supply, unsigned physical interlocks, and version markers remain unchanged.

## R30F — Boat ↔ Remote unverified safety diagnostic messages

[New R30F protocol document](Boat/docs/BOAT_R30F_DIAGNOSTIC_WIRE_PROTOCOL.md). Boat and Remote now share a strict version-1 subtype-8 optional authenticated fault telemetry format, with no change to the established 32-byte radio frame or command types. Remote displays `ДИАГН.: НЕПОТВ.` independently of STOP and battery warnings, while rejecting diagnostic frames as proof of commissioned electrical safety or primary control-link freshness. Actual external STOP/watchdog/current-zero hardware remains unavailable; Boat reports `NO_READER` and retains all actuator locks. The one common 3S pack and Boat VER014 / Remote VER028 remain unchanged.

## R30F confirmed verification — 2026-11-22

Actual GitHub Actions results were inspected after each job completed:

- **[Boat host #45048750474](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45048750474): SUCCESS.** R30F strict subtype-8 mirrored wire-vector tests, static Boat/Remote security contract and all other Boat portable host tests passed.
- **[Remote host #45048847021](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45048847021): SUCCESS.** R30F paired codec golden vectors, invalid/forged-commissioned packet rejection and telemetry-isolation test passed, including a test that diagnosis cannot clear an already confirmed STOP. All other Remote portable host tests passed.
- **[Boat ESP32-S3 target #45048442529](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45048442529): SUCCESS.** Diagnostic-only Boat target includes R30F optional authenticated send route, plus locked INA231 and historical locked ADS1115 benchmarks. This is a compilation test, **not** real RF transmission or actuator work.
- **[Remote Waveshare ESP32-S3 4.3-inch target #45048618202](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45048618202): SUCCESS.** Complete Remote LVGL/SD/UI/radio target compiled, **1,460,005 / 3,145,728 program bytes (46%)**, **179,512 / 327,680 global dynamic RAM bytes (54%)**, 148,168 bytes reported available for local variables. This is compile output, not a measured runtime memory budget or physical board acceptance.

Intermediate early R30F CI runs failed because their respective commit snapshots invoked `verify_r30f_diagnostic_protocol.py` before that file and its linked R30F document were committed; both strict C++ wire codecs already passed in those runs. The later complete host runs above are **SUCCESS**. No command type or radio-frame authentication contract was changed.

**Status at R30F:** Boat and Remote software paths, strict codecs, host tests and ESP32-S3 builds are verified. Physically uninstalled and unverified STOP/watchdog, shared DC cutoff, independent one-hot coil limiter/current-zero sensors and actual RF range remain **outstanding**. Both endpoints retain all motor/coil STOP locks; R30A 24 physical gates OPEN and prior 81 physical tests NOT_RUN. Single shared 3S pack, no separately switched motor/coil domains, no new module selection. Boat VER014 / Remote VER028 unchanged.

**Next engineering step:** R30G — review rate limiting and bounded-queue/backpressure behavior of diagnostic packets during manual control and deliberate link loss, then regression-test no control-freshness or priority inversion. Physical radio acceptance and motor power remain blocked.

## R30G — Boat diagnostic traffic cannot queue behind controls

[Verified R30G design and tests](Boat/docs/BOAT_R30G_RADIO_DIAGNOSTIC_PRIORITY.md) add a one-slot, short-lived, primary-nRF-only optional diagnostic budget. Heartbeat, STOP/ACK, mission and radio-loss policy run before any diagnostic attempt; old optional observations are dropped instead of accumulating. [Boat host #45049989270](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45049989270) and [Boat ESP32-S3 target #45049610592](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45049610592) passed. Remote firmware, selected ONE common 3S4P battery bus, physically unsigned independent STOP and official Boat VER014 / Remote VER028 remain unchanged.


## R30H actual RF latency acceptance preparation

The [R30H RF measurement procedure](Boat/docs/BOAT_R30H_RF_LATENCY_BENCH_PROCEDURE.md), [22-case unsigned test matrix](Boat/docs/BOAT_R30H_RF_TEST_MATRIX.csv), [empty event CSV template](Boat/docs/BOAT_R30H_RF_EVENTS_TEMPLATE.csv), and [host-only timestamp analyzer](Boat/tools/analyze_r30h_rf_events.py) are ready. **No real-radio, STOP-current, or RTH timing was measured.** The nRF/E22 radios and independent common-3S physical STOP/interlock gates still need purchased-board signoff; motor VM and solenoid VH remain disconnected. Firmware release markers stay Boat VER014 and Remote VER028. See [continuation checkpoint](docs/CONTINUATION_CHECKPOINT_VER001.md) for remaining gates.


## R30H-1 — actual radios: SC16IS750 FIFO repair and unsigned RF commissioning

- [R30H-1 inspection and bridge-fix report](Boat/docs/BOAT_R30H_1_RADIO_BRINGUP_AND_BRIDGE_FIX.md) and [22 physical RF signoffs (NOT_RUN)](Boat/docs/BOAT_R30H_1_RF_MODULE_SIGNOFF.csv). [R30H STOP/10s RTH trials](Boat/docs/BOAT_R30H_RF_TEST_MATRIX.csv) remain 22 NOT_RUN.
- **Fixed a real source defect:** Remote `SC16IS750Bridge::writeFifo()` previously computed `64 - TXLVL` despite NXP TXLVL reporting *free slots*, making an empty FIFO appear full. Corrected Remote TX writes and `flush()`, added pure 64-byte FIFO logic, host C++ regression and static negative tests.
- **Fail-closed startup:** Remote primary nRF GPIO6/15 and SC16IS750/E22 now require signed PCB, carrier, RF-interop and airtime flags; Boat E22 adds a signed airtime gate. All new signoff flags remain `0`. E22 `EST_AIRTIME_MS=25` is explicitly *unmeasured*; do not treat 1% software counter as legal compliance. Existing R30A physical-actuator locks remain false.
- [Boat host R30H-1 #45051432923](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45051432923) and [Remote host R30H-1 #45051429416](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45051429416) **SUCCESS** for source/CI regressions. Rebuilds after final header comments must be inspected separately; no physical pairing, scope measurements, STOP output time or real RTH was verified.
- **Next:** Inspect purchased exact board and modem suffix revisions, scope UART TXLVL/9600-8N1 and TTL voltages, verify regulatory 868MHz airtime and profile readback; only then attempt RF-only authenticated pairing with all MDD20A VM/EKM014 VH disconnected. Boat VER014 and Remote VER028 unchanged; sonar deferred.

## R30H-2 — Boat-local diagnostic trace and simulated dual-radio timing (2026-11-22)

Added [R30H-2 Boat-local trace & simulation](Boat/docs/BOAT_R30H_2_LOCAL_TRACE_AND_SIMULATION.md): bounded 32-record Boat trace for authenticated STOP reception, logical STOP intent, dual-link stale/recovered transitions and RTH entry, with source-local millis() and last accepted authenticated RX timestamp. Optional USB output is **disabled by default** and compiled only in a separately staged, **non-actuating, radio-locked** test variant. No physical motor/solenoid driver or live RF link is enabled.

New C++11 ring/timer regression and Python serial-log analyzer reject missing STOP intent, buffer overflows, invalid/early (under 10s) RTH and misleading physical-current labels. `Boat/tools/verify_r30h_radio_preflight.py` now checks the trace remains locked and no critical-path USB I/O was added. Existing 250ms primary / 6000ms backup freshness and last-authenticated-RX +10000ms conditional RTH are **unchanged**; these show a potential up-to-6s stale-E22 stop delay in software, not an RF measurement.

[Boat host run #45052442054](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45052442054) completed SUCCESS with the new R30H-2 tests; [Boat host #45052521183](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45052521183) completed SUCCESS after serial delimiter correction. A separate Boat target build with R30H2 USB trace enabled was in progress at last inspection; its result must be confirmed before declaring that optional target compile accepted.

**Physical state:** R30H-1 board/rail/antenna gates 22 NOT_RUN, R30H RF/STOP/RTH test matrix 22 NOT_RUN, R30A physical safety gates still OPEN. No real RF/STOP timings, no current-zero observation, no module purchase or physical driver commission. Boat VER014 / Remote VER028 held; sonar deferred. **Next R30H-3**: signed radio SKU/level/airtime and shared-clock RF-only bench capture, then revise unsafe backup pacing/freshness if measured evidence warrants.

## R30H-3 — software-only E22 STOP worst-case audit and Remote queue trace (2026-11-22)

**Implemented in current branch:** [R30H-3 engineering review](Boat/docs/BOAT_R30H_3_RF_STOP_EXPOSURE_REVIEW.md), [16 unsigned physical acceptance gates](Boat/docs/BOAT_R30H_3_STOP_RF_ACCEPTANCE.csv), [source-derived 1ms phase simulator](Boat/tools/simulate_r30h3_rf_timing.py) and exhaustive host tests. The Remote now has a compile-time-disabled 16-event local STOP trace (`remote_stop_trace.h`, `boat_radio.cpp`) distinguishing request, nRF driver-buffer admission, E22 3-second pacing deferral and E22 UART-buffer admission. This does **not** change the RF send pacing, command authorization, HMAC, or real STOP execution.

**Software-derived exposure, not measured:** E22 STOP can be locally deferred up to 3000ms by 3s pacing, with unpredictable UART/RF/Boat latency afterward; after simultaneous radio cut, the Boat's 6000ms backup freshness may keep its software watchdog from total-loss STOP for ~3.002–6.001s in the modeled heartbeat phases, plus unknown runtime delay. The 10s conditional RTH clock remains anchored to last Boat authenticated RX, not RF cut. At an entirely **hypothetical** 25ms E22 frame airtime, 1200 heartbeats/hour cost 30s of a provisional 36s per-hour software budget; 30ms hypothetical airtime leaves zero command headroom. **Actual airtime, legal EU868 duty and EIRP need physical verification.**

[Boat host #45054319954](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45054319954) passed the corrected phase-sweep regression; [Remote host #45054438088](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45054438088) passed the new Remote event-ring regression with corrected timing parser. New preflight CI additionally forbids any R30H-3 fabricated physical signoff. Latest Remote ESP32 target compilation with trace disabled is checked separately. **All R30H-3 16 physical gates NOT_RUN**, existing R30H-1 22 module gates and R30H 22 RF trials NOT_RUN. R30A common-3S independent hardware STOP/one-hot/current-zero requirements remain OPEN. Boat VER014 / Remote VER028 unchanged; sonar still deferred.

**Next R30H-4:** obtain hardware-specific module/level/antenna/airtime measurements with a common-clock logic analyzer, demonstrate actual emergency STOP delivery and total-link-loss latency with MDD20A VM/EKM014 VH disconnected, determine an independently approved maximum STOP limit, then redesign any unacceptable 6s/3s exposures before physical-actuator commissioning.

## R30H-4 — common-clock RF-only capture protocol; physical data still NOT_RUN (2026-11-22)

- [External clock bench procedure](Boat/docs/BOAT_R30H_4_EXTERNAL_CLOCK_RF_BENCH.md) defines the safe RF-only capture order, including physical disconnection of MDD20A VM / EKM014 VH (the active **single common 3S battery bus** remains unchanged). [Empty capture CSV](Boat/docs/BOAT_R30H_4_LOGIC_CAPTURE_TEMPLATE.csv) and [UNSPECIFIED manifest](Boat/docs/BOAT_R30H_4_CAPTURE_MANIFEST_TEMPLATE.json) are new **templates, not measured evidence**. [10-channel testpoint worksheet](Boat/docs/BOAT_R30H_4_RF_ONLY_PROBE_CROSSWALK.csv) has **10 NOT_READY** mappings; in particular authenticated Boat STOP/RTH electrical marker GPIOs **do not exist yet**.
- [External analyzer read-only validator](Boat/tools/analyze_r30h4_common_clock_capture.py) enforces source identity, capture SHA256, one physical clock, microsecond timestamp ordering and label/edge polarity, and refuses to equate nRF CSN/IRQ or E22 UART with authenticated STOP, physical zero-current or true end-to-end radio latency. A synthetic or even apparently complete hardware trace gets **REVIEW_REQUIRED exit 4**, never physical PASS. Empty evidence gets NOT_RUN exit 3; malformed captures exit 2.
- [R30H-4 hostile host regressions](Boat/tests/test_r30h4_common_clock_capture.py) and original [R30H safety preflight](Boat/tools/verify_r30h_radio_preflight.py) reject fabricated external captures, signed probe/manifest templates, inconsistent clocks, 9,999,999us RTH, and missing disconnection evidence. [Boat host #45055157836](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45055157836): **SUCCESS** for the initial source/preflight integration; the subsequent additional negative-regression run must be verified separately.
- **No physical milestones changed:** R30H original 22 trial scenarios NOT_RUN; R30H-1 22 module gates NOT_RUN; R30H-3 16 RF/STOP acceptance gates NOT_RUN; R30A 24 physical readiness gates OPEN plus earlier 81 NOT_RUN. Boat/Remote RF pin and duty flags remain 0, STOP 3-second E22 queue and 6-second backup freshness remain unresolved hazards, and independent STOP/current-zero hardware remains uncommissioned. Boat VER014 / Remote VER028 frozen, sonar deferred.
- **Next R30H-5:** prepare a *non-actuating* verified debug-marker allocation plan for authenticated STOP/RTH before any real E2E timing claims; actual measurements demand purchased modules, safe antennas/RF compliance, reviewed voltage levels, and one common external logic-analyzer clock.

## R30H-5/6 — GPS UTC on both ESP32-S3 wall clocks and marker readiness (2026-11-22)

[GPS UTC and R30H-6 report](Boat/docs/BOAT_R30H_6_GPS_UTC_AND_MARKER_READINESS.md): the Boat reads verified GNSS UTC from M100 PRO (RMC/GGA/GSA or UBX NAV-PVT with valid fix/time). After two consistent samples the Boat disciplines its CLOCK_REALTIME. Boat sends versioned, HMAC-authenticated subtype-9 UTC via priority-limited nRF24; Remote accepts only valid session/sequence/primary frames, requires two coherent samples and disciplines its CLOCK_REALTIME via settimeofday. No PPS is commissioned; timing includes unmeasured UART/RF delays.

The two monotonic millis clocks remain independent and untouched: STOP, link freshness and last-authenticated-RX +10000ms RTH do not use civil UTC. GPS UTC is COARSE display/log time, never shared physical microsecond STOP evidence. R30H-6 adds shared fail-closed clock quality/marker policy, last GPS UTC sample age and Remote boatRadio_utcQuality() which reports INVALID without fresh primary. No marker GPIO selected or driven; seven actual board/IO/common-clock safety conditions are still unsigned.

[Boat host #45056406215](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056406215) SUCCESS; [Remote host #45056411520](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056411520) SUCCESS for source-level clock quality and marker isolation. Real GNSS/radio/oscillator measurements remain NOT_RUN. R30H original 22 RF checks and R30H-1 22 board signoffs NOT_RUN, R30H-3 16 safety acceptance NOT_RUN, R30H-4 ten probe mappings NOT_READY, R30A independent hardware STOP/current-zero OPEN. Boat VER014 and Remote VER028 unchanged. Next R30H-7: physical UART/PPS review and RF-only external-clock timing after purchased module inspection.

## R30H-5 — GNSS UTC RTC discipline on Boat and Remote (2026-11-22)

**Source implemented; physical UTC/PPS/RF accuracy NOT_RUN.** [R30H-5 GPS/UTC engineering report](Boat/docs/BOAT_R30H_5_GPS_UTC_CLOCK_DISCIPLINE.md) defines the new UTC source authority: Boat HGLRC M100 PRO UBX NAV-PVT valid date/time/tAcc/nano, NMEA RMC date fallback, Gregorian validation and fix freshness, and `settimeofday()` of Boat ESP32 system CLOCK_REALTIME (only under a commissioned tracker sensor config). Remote receives a dedicated **authenticated, sequence-checked, nRF-only telemetry subtype 9** with UNIX UTC seconds/milliseconds and applies RTC update after two consistent observations, at most once/minute. Shared wire code: [Boat](Boat/source/radio_utc_time_v1.h) and [Remote](Remote/source/radio_utc_time_v1.h), and read-only `boatRadio_utcNow()` for Remote UI/logs.

**Safety isolation:** UTC is informational; time packets never refresh radio/control freshness, reset STOP, change link lease, count toward 10s RTH, authorize manual/hopper/hook or cause E22 airtime. The existing 250ms/6000ms heartbeat freshness and authenticated-RX +10000ms conditional RTH remain **monotonic `millis()`**. No physical radio or actuator HAL enabled. Without actual inspected GNSS modules, UTC is unavailable and no board was synchronized on the bench. UART serial readout + one-way RF transfer **do not provide PPS/microsecond clock alignment**, so the R30H-4 external common-clock analyzer remains mandatory for physical STOP timing.

[Boat GNSS UTC C++ tests](Boat/tests/r30h5_gnss_utc_clock_test.cpp), [Remote clock tests](Remote/tests/r30h5_utc_clock_test.cpp), [fail-closed UTC source preflight](Boat/tools/verify_r30h5_gps_time_isolation.py) and hostile tests cover date validity, leaps, invalid NAV-PVT, stale time, time regressions, wraparound and radio HMAC/sequence isolation. [Boat host CI #45056333757](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056333757) and [Remote host CI #45056333751](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056333751) both **SUCCESS**. [Boat ESP32 target #45055961006](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45055961006) **SUCCESS**; latest Remote target compile must be checked individually and is not claimed PASS here.

**Next R30H-6:** non-actuating, read-only [UTC quality/marker readiness contract](Boat/source/utc_marker_policy.h) — no debug GPIO, PPS wire, physical current-zero or external-marker signoff has been installed. R30H-1 22 module signoffs, R30H 22 RF trials, R30H-3 16 physical STOP gates are NOT_RUN; R30H-4 ten mappings NOT_READY; R30A 24 safety gates OPEN. Boat VER014 / Remote VER028 frozen; sonar undecided.

## R30H-7 — GPS UTC consistency and physical PPS signoff gates (2026-11-22)

[Engineering review](Boat/docs/BOAT_R30H_7_GNSS_CLOCK_RECOVERY_REVIEW.md) and [12 unsigned real GNSS/PPS clock-offset tests](Boat/docs/BOAT_R30H_7_GNSS_PPS_RF_CLOCK_SIGNOFF.csv) are committed. Boat NMEA UTC now requires **RMC date/UTC second equal to the valid GGA fix second**; unequal epochs refuse the wall-clock discipline even when a previous position remains fresh. New host regression verifies mismatch is denied and matching GGA restores qualification. Remote `boatRadio_utcNow()` now also refuses a stale authenticated nRF primary link, independent of any previously set RTC. Both ESP32 still synchronize **only CLOCK_REALTIME from GNSS**, not millis()/STOP/RTH timebase, and neither is PPS calibrated. There is no deployed GNSS or real RF timing measurement.

Shared preflight and hostile tests verify epoch gating, primary freshness, identical UTC wire codec and no fabricated PPS data. [Remote host #45056804347](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056804347) **SUCCESS** after static guard repair. [Boat host #45056804415](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056804415) was in progress at last inspection; do not claim final compile/test success until checked.

**Physical states unchanged:** R30H-7 12 GNSS/PPS gates NOT_RUN; R30H-4 10 probe mappings NOT_READY; R30H-3 16 STOP gates NOT_RUN; R30H-1 22 module signoffs NOT_RUN, original R30H 22 RF scenarios NOT_RUN; R30A independent current-zero safety gates OPEN. Official Boat VER014 / Remote VER028 frozen; no actuator authorization. **Next R30H-8:** inspect real GNSS UART mode/PPS pin/logic level, commission RF-only pairing and measure UTC phase / STOP latency against a single independent external clock before considering precise timestamp calibration.

## R30H-7 — UTC header + matched-epoch recovery and physical-clock blockers (2026-11-22)

**Implemented:** Remote `boat_ui.cpp` now shows **GPS UTC hh:mm:ss ~** from authenticated Boat-origin radio UTC, with **GPS UTC --:--:--** on no fresh/authenticated nRF time. Formatting is in [R30H-7 UTC UI helper](Remote/source/utc_clock_ui.h), [portable C++ regression](Remote/tests/r30h7_utc_clock_ui_test.cpp), and the existing `boatRadio_utcQuality()` path. This label is read-only, not connected to STOP, battery interlocks, manual control, RTH or timestamp certification. The tilde means coarse/unmeasured UART+RF latency; the displayed timezone is explicitly **UTC**, not Bulgaria EET/EEST. The optional Boat NMEA `TrackerGnss::utcSnapshot()` must reject GGA/RMC differing time epochs, a guard verified by the R30H-7 source-hostile tests. [Engineering review](Boat/docs/BOAT_R30H_7_GNSS_CLOCK_RECOVERY_REVIEW.md).

**Verified:** [Remote host #45056813182](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056813182) **SUCCESS** with the new UTC header formatter tests. [Boat host #45056804415](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45056804415) **SUCCESS** for the matched-epoch guard and other host regressions. The new **Remote target LVGL compile remains unconfirmed**; host C++ is not a substitute for real Waveshare display/battery/radio tests.

**Unsigned physical evidence:** [R30H-7 12-point GNSS/PPS/clock accuracy acceptance matrix](Boat/docs/BOAT_R30H_7_GNSS_PPS_RF_CLOCK_SIGNOFF.csv) is still **12 NOT_RUN**. No actual GNSS baud or antenna/board variant confirmed, no audited PPS pin, no common physical clock or measured RF transfer delay. Source-implemented RTC discipline updates only `CLOCK_REALTIME` and does **not** synchronize `millis()`; all STOP, nRF/E22 250/6000ms freshness and conditional 10s RTH remain independent monotonic safety paths. R30H-4 external analyzer and unsigned electrical STOP/zero-current hardware gates remain mandatory. Versions Boat VER014 / Remote VER028 remain unchanged; sonar deferred.

**Next R30H-8:** physically inspect/obtain M100 PRO and both ESP32 boards, verify NMEA vs UBX output and any accessible PPS, record legal radio and voltage checks, then use one external-clock RF-only bench setup to quantify real Boat/Remote UTC skew and STOP latency, with VM/VH physically disconnected. Do not enable propulsion or certify STOP based only on GNSS UART UTC timestamps.

## R30H-8 — dual ESP GPS/PPS common-clock analysis preparation (2026-11-22)

[Engineering procedure](Boat/docs/BOAT_R30H_8_SHARED_CLOCK_ALIGNMENT_READINESS.md) records a **software-only** timestamp/offset estimation tool (Python), [empty PPS/instrument CSV](Boat/docs/BOAT_R30H_8_SHARED_CLOCK_CAPTURE_TEMPLATE.csv), [unsigned capture manifest](Boat/docs/BOAT_R30H_8_SHARED_CLOCK_MANIFEST_TEMPLATE.json) and [8 additional physical clock signoff gates](Boat/docs/BOAT_R30H_8_CLOCK_ALIGNMENT_GATES.csv), all **NOT_RUN**. Given one independently verified GNSS PPS epoch and electrically captured Boat + Remote CLOCK_REALTIME sample edges on the same analyzer clock, the tool computes candidate device offsets/drift. It rejects independent USB/millis timestamps, missing pulses, invalid or replayed PPS epochs, mixed data provenance and fake hardware evidence. It **never produces physical PASS** (blank=exit 3, invalid=2, even reviewed-looking or synthetic records=4).

[Boat host R30H-8 #45057367348](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45057367348), [Boat unsigned physical preflight #45057408181](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45057408181), and [Remote shared-preflight #45057408139](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45057408139): **SUCCESS (host-only)**. No hardware GPS UART/PPS is measured or wired; PPS presence on the actual M100 PRO/carrier is still unknown; no debug GPIO assignments or actuator outputs were added. Existing Boat GPS → authenticated nRF subtype-9 → Remote GPS UTC only disciplines separate CLOCK_REALTIME values for coarse UI/logging, and **does not synchronize monotonic millis()** used for physical STOP/RTH/heartbeat ages. R30H-7 12 PPS gates, R30H-4 10 probes, R30H-3 16 STOP gates, R30H-1 22 module gates, R30H 22 RF trials and R30A hardware safety remain unverified. Boat VER014 / Remote VER028 unchanged; sonar deferred. **Next R30H-9:** conditional debug-marker/harness specification after actual board/pin/voltage audit; only then RF-only common-clock characterization.

## R30H-9 — non-actuating GPIO marker preparedness (2026-11-22)

[R30H-9 hardware pin/GPIO readiness](Boat/docs/BOAT_R30H_9_DIAGNOSTIC_GPIO_READINESS.md), [10 unsigned analyzer-probe routes](Boat/docs/BOAT_R30H_9_PROBE_CROSSWALK.csv) and [12 physical signoffs, all NOT_RUN](Boat/docs/BOAT_R30H_9_PHYSICAL_SIGNOFF.csv) are now committed. Source-only compile guards pin diagnostic output at **GPIO=-1 / OUTPUT_SIGNED=0** on both Boat ESP32-S3-DevKitC-1-N32R16V and Remote Waveshare Standard SKU25948. Boat GPIO1/2/41/42 stay reserved for independent safety hardware; Remote LCD/SD/touch/CAN/RS485 use the remaining practical pins. In particular, Remote provisional nRF CSN GPIO15 is onboard RS485 TXD; physical allocation not signed. Mirrored C++11 read-only event structures and source mutation preflight *do not create any GPIO writes or runtime logging* and cannot certify STOP.

[Boat R30H-9 host CI #45059841295](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45059841295) **SUCCESS**; [Remote R30H-9 host CI #45059846215](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45059846215) **SUCCESS**. Real bench RF/PPS/STOP/current-zero NOT_RUN; the single common Boat 3S4P VM/VH bus still has both loads physically uncommissioned. No independent hardware STOP has been accepted, no diagnostic or RTH interval has a measured physical bound. Boat VER014 / Remote VER028 unchanged, sonar deferred.

The separate experimental PlatformIO Remote compile remains a failure at the older `float -> LVGL precise integer` initializer in `boat_ui.cpp`; this is not an R30H-9 code failure. Next R30H-10 requires physical inspection of boards/cables and safe RF-only one-analyzer-clock capture, or else keep end-to-end authenticated STOP timing **NOT_INSTRUMENTED**.


## R30H-10 source optimization and verified dual-build migration — 2026-11-22

See [full source cleanup and build evidence](docs/SOURCE_CLEANUP_R30H_10_R1.md).

- **Both PlatformIO targets: SUCCESS** — [workflow #45063024581](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45063024581), Boat N32R16V and Remote Waveshare Standard with ESP32 Arduino core 3.3.12, compilation-only, no upload.
- **Both Arduino reference targets: SUCCESS** on the archived-source revision — [Boat #45061849197](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45061849197) and [Remote #45061849238](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45061849238). Latest Remote Arduino target after adapter archival also **SUCCESS**: [#45063024540](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45063024540).
- **Both host workflows: SUCCESS** after the Remote entrypoint correction — [Remote #45063024532](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45063024532); Boat host [#45061849147](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45061849147); static active-source inventory [#45063024449](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45063024449) SUCCESS.
- **197 active-source files, 56 sketch/C++ compile roots, one intentionally preserved reference/example header**. Six retired unreferenced or duplicated files were preserved in [history](https://github.com/vankatad4-hue/BaitBoat-Update/tree/hardware-ready-dual-radio-r1/docs/archive/2026-11-22/source_cleanup_r30h10) and removed from live sources. This is static review and safe cleanup, not complete runtime performance optimization.
- Remote LVGL 9.6 sonar DEMO point coordinates repaired (float-to-integer), duplicate SD status corrected with 4-case host test. Retired Heltec SX1262 and unused older configuration files archived. Boat uses selected nRF24/E22 UART and INA231 BUS-only; sonar still deferred.
- **Safety/physical acceptance remains OPEN**: no real radio STOP/RTH/PPS accuracy or independent STOP/current-zero acceptance, no motor/solenoid power approval. Remote GPIO6 (SD dummy CS/nRF CE) and GPIO15 (RS485/nRF CSN) remain electrically conflicted and unsigned. Keep Boat VER014 / Remote VER028 and reference Arduino build; passing PIO is a viable parallel compilation path, not firmware promotion.


## R30H-124O — paused 2026-11-24

Dual-core development branch `platformio-unified-r30h20`. Centralized Remote asynchronous completion routing and typed result metadata added to dormant worker path and authenticated mock. K/L/M/N portable regressions passed; full CI, PlatformIO and physical radio acceptance remain unverified. Ordinary/mission producers and production activation are not enabled. Resume R30H-124P from [continuation checkpoint](docs/CONTINUATION_CHECKPOINT_VER001.md). Official Boat VER014 / Remote VER028 unchanged.

R30H-124O portable completion-router regression PASS (exact Git blobs, C++17 warnings-as-errors); integration/target verification remains outstanding. Resume R30H-124P with ordinary-command authorization and producer, then mission scheduler. No release or physical activation.


### Canonical shared firmware

Edit shared radio, protocol and transport modules in `Common/source/` only. Run `python Common/stage.py` after checkout (also available as `python tools/flytec.py stage-common`). The PlatformIO pre-build hook stages the selected endpoint automatically; CI stages before host tests and Arduino reference checks. Endpoint `source/` copies listed in `.gitignore` are generated, not authoritative; local edits or collisions stop staging rather than being overwritten. The full source snapshot contains canonical files only. Each endpoint ZIP contains its own endpoint and a sibling `Common/` directory, plus the staged source copies for legacy tools; extract the entire archive before opening the endpoint in VS Code. No hardware or upload policy changes.

### R30H-124W8 — primary recovery probe endpoint regressions (2026-11-26)

- Added `Boat/tests/recovery_probe_wire_test.cpp` for the shared Challenge/Echo wire codec and `Boat/tests/test_r30h124w8_recovery_probe_contract.py` for production endpoint source contracts. Both Boat and Remote host workflows invoke the relevant checks and include the test/source paths in their filters.
- Added `Boat/tests/recovery_probe_owner_test.cpp` to exercise Boat owner rejection of backup-flagged, command-bearing and wrong-kind probes, plus admission of a valid tagged Echo through the existing heartbeat-priority lane.
- Coverage asserts Boat primary/owner/session/freshness/sequence gates without probe freshness side effects, heartbeat-priority tagged-Echo queue shape, and Remote primary-only tagged Echo parsing while preserving legacy zero probes and no command dispatch. Both production sequence guards must reject replay before probe dispatch, and Boat's owner default remains compile-locked off. Valid Remote probes continue through the existing generic authenticated-RX freshness update. These remain dormant plumbing checks; no recovery authority or worker production binding was added.
- At first authoring these tests had not yet run locally. See the later local verification follow-up for the host results; the exact Boat and Remote CI workflows remain required before recovery binding.

### R30H-124W8.5c.2 — quiet-history edge coverage (2026-11-26)

- Reviewed the worker quiet restart behavior for `millis()` wrap, the maximum sample gap and interruptions. The proof uses unsigned elapsed-time arithmetic, restarts on a gap greater than 1000 ms or any failed isolation sample, and is consumed once. Invalid profile configuration after consumption intentionally requires another full quiet interval.
- Added a C++ host regression for those cases and denial of E22 writes before the policy is configured, plus a Python source-contract test for the `PhysicalWorker` profile/tail/quiet gate and backup service enablement. Added both to the Boat host workflow.
- At first authoring these checks had not yet run locally. See the later local verification follow-up for host results. Boat host, lifecycle and PlatformIO CI must still verify the exact draft. No RF commissioning, recovery binding or production ownership change.

### Local verification follow-up — 2026-11-26

- Used the installed PlatformIO Python 3.11 environment to run the four new Python contract tests: **PASS**. `Common/stage.py --check`: **PASS**, 37 canonical files verified for Boat and Remote.
- MSVC C++17 host runs: `recovery_probe_wire_test`, `lora_quiet_restart_test`, `recovery_probe_owner_test`, existing `lora_boat_response_test`, and Remote `r30h124w5_primary_loss`: **PASS**. The owner shape test uses an always-true verification callback. The two authenticated integration tests use a temporary deterministic HMAC shim because host crypto headers/libraries are unavailable; these results do not verify cryptography.
- PlatformIO was attempted against the cached ESP32 3.3.12 platform using the isolated dual-core bench. It stopped before source compilation because both installed Xtensa toolchain packages fail to launch with Windows `Illegal System DLL Relocation`. The full physical-worker target also lacks the declared RF24 library in the available caches. GitHub CI remains unrun; changes remain uncommitted and no target/GCC CI pass is claimed.

### R30H-124W8.5c.2 — cooperative-loop audit follow-up (2026-11-26)

- Corrected the historical R30H-116 closeout note: Remote center calibration has already been converted to a cooperative `CentreSampler`, covered by its existing host regression.
- Removed the unused synchronous `offlineMap_readTile()` wrapper; map rendering uses a cooperative single-reader API, 4 KiB chunks and at most one tile operation per renderer update. Added a Remote source-contract regression for this, calibration startup and main-loop service order; all 3 local tests pass. The Remote host workflow now runs the regression.
- Remaining timing concerns are still unmeasured on target: ADS1115 conversion polling is bounded at 8 ms per channel across four sequential channels plus I2C overhead; SD operation duration, manifest validation, LVGL display gap and full-loop/radio-poll interval need measurements before choosing a dual-core migration boundary.
- Keep Wire, SD, LVGL and physical adapters on the existing loop owner. No target compile, GitHub CI or physical timing run for this follow-up. Xtensa Windows loader relocation and missing cached RF24 continue to block local target verification. Production Legacy-only, recovery unbound, RF disabled, physical acceptance NOT_RUN, Boat VER014 / Remote VER028 unchanged.
- Made both compile-only physical worker configurations explicitly supply an uncommissioned airtime profile, zero RF-tail bound and false evidence flag. Added a regression assertion for these fail-closed defaults; the focused Boat worker and Remote cooperative-loop contract suite passes 5 tests.

### R30H-124W8.5c.2 — increment 7a synchronized (2026-11-26)

- Fast-forwarded the local branch to remote commit `5d5985016767f738feaef28df81c2eb34956c924`. The exact remote Boat/Remote host, PlatformIO, lifecycle, dual-core bench, mock, queue, inventory and packaging checks all passed (runs 45788626539, 45788626409, 45788626420, 45788626426, 45788626516, 45788626521, 45788626604, 45788626407 and 45788626484).
- Increment 7a factors a conservative rolling ledger into `Common/source/lora_link_policy.h` and applies it to both legacy E22 UART drivers. A code review found its expanded `Remote/tests/lora_airtime_policy_test.cpp` was not executed by CI; added a host workflow step and verified the C++17 test locally with MSVC `/W4 /WX`.
- CI for the exact 7a commit predates this workflow addition and the other local draft changes. No real airtime, RF tail or cold-start isolation evidence is claimed. Next is 7b managed E22 admission binding with double accounting and direct legacy bypass closed; physical RF and production activation remain locked.

### R30H-124W8.5c.2 — increment 7b draft: exclusive managed E22 admission (2026-11-26)

- Added a sticky one-time binding from `E22AdaptiveAdmission` to `E22UartLink`. Once bound, public direct legacy TX is blocked; a second manager or late migration with existing legacy airtime charges is denied. The private managed write bypasses the driver's legacy ledger, leaving one charge in the adaptive `LoRaRollingLedger`.
- The driver now holds a managed-in-flight latch through the manager's RF-tail guard and rejects profile reconfiguration while a TX is pending, faulted or still within that managed tail. This avoids erasing local TX state during the tail interval. Ambiguous writes remain locked until reboot.
- Expanded `tests/r30h117_e22_test.cpp` and added Remote host workflow coverage for both endpoint E22 driver copies. Boat and Remote host test binaries pass locally under MSVC C++17 `/W4 /WX`; the focused source contract passes 3 tests. Common staging and `git diff --check` pass.
- Draft awaits exact branch CI/PlatformIO after push. Physical RF, real airtime/tail, one-hour isolation, production owner activation and firmware version changes remain NOT_RUN/locked. Remote production still has its current legacy owner; Boat remains legacy-only. Next: publish draft to the same branch, inspect checks, then address cold-start evidence and managed lifecycle before further integration.

### R30H-124W8.5c.2 — source consolidation and Windows audit follow-up (2026-11-26)

- Consolidated three matching Boat/Remote source mirrors under `Common/source`: the E22 UART driver, the radio command codec, and the radio key-store interface. `python Common/stage.py` now generates their endpoint build copies from 40 canonical files; the endpoint mirrors are ignored by Git. Divergent payload codecs/encoders and endpoint-specific modules remain separate because their APIs and responsibilities differ.
- Added a fail-closed staged-copy check to the radio preflight and shared-source contract, including a mutation regression for command-codec drift. Updated both source guides, fresh-checkout bench instructions, the host-test command explanations, and the interface workflow path filter. Added comments to the E22 driver API, codec policy, key-store contract, and bounded SC16 FIFO/flush loops.
- The full Boat Python source suite passes 248 tests; the Remote Python source suite passes 11. Shared command-codec, sequence-guard, Remote backup-policy, and Boat/Remote staged E22 host binaries pass locally with MSVC C++17 `/W4 /WX`. Radio preflight, source-layout verification, `Common/stage.py --check` and `git diff --check` pass.
- The audit caught and fixed a Windows portability error in the R30H-4 test fixture: it used the POSIX-only `/dev/null` path. The test now uses a temporary capture file on both Windows and POSIX.
- Host tests and static source contracts do not establish ESP32 target behavior, RF airtime/tail, cold-start silence, hardware safety, or physical commissioning. No actuator, radio, worker, upload or version gate was enabled. Continue with exact-commit GitHub checks, then collect the one-hour cold-start isolation and measured RF-tail evidence before managed RF admission or production-owner migration.

### Exact-commit CI follow-up — 2026-11-26

- All nine workflows for source commit `d19b375f9874e1f1f900cf60c91eb81c66bde121` passed: Boat host [45888561625](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561625), Remote host [45888561765](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561765), primary Boat+Remote PlatformIO [45888561637](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561637), lifecycle [45888561686](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561686), standalone dual-core benches [45888561710](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561710), dormant-worker mock target [45888561660](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561660), queue stress [45888561665](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561665), source inventory [45888561628](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561628), and ZIP packaging [45888561738](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45888561738).
- These checks validate software builds/contracts and package generation only. They do not supply one-hour RF cold-start isolation, measured RF tail, hardware safety acceptance, or production owner authorization. Continue with those measurement gates before enabling managed RF admission or production worker ownership.

### R30H-124W8.5c.2 — quiet-history and mission recovery follow-up (2026-11-27)

- Added a host regression proving that a stale final isolation sample cannot unlock E22 admission: after a one-hour proof, a gap beyond 1,000 ms makes the evidence unusable, and the next sample starts a new interval. Documented the exclusive-owner sampling requirement beside `LoRaQuietRestart::observe`.
- Prepared the existing RF latency procedure for the pending cold-start and RF-tail gates. It requires continuous independent UART/RF capture for at least 3,600 seconds, restarts the observation on any gap/fault/reset/energy or capture failure, and measures complete packet airtime and post-`LocalReady` RF tail in a separate explicitly authorized RF-only session. Compile-only airtime/profile gates remain false.
- Local MSVC C++17 `/W4 /WX` regressions passed for quiet-history/admission, Boat mission controller/temporary override, Boat-Remote mission transport integration, and Remote mission-control ACK handling. Full Python suites passed (Boat 248, Remote 11); Common staging, radio preflight, source-layout, and diff checks passed.
- The remaining activation work is hardware-dependent: run the prepared RF-only capture on the inspected board/module with actuators disconnected, obtain independent review of the measured profile/tail, and only then consider commissioning inputs. No RF, actuator, worker-owner, upload, or firmware-version gate was changed.

### R30H-124W8.5c.2 — shared frame protocol contract follow-up (2026-11-27)

- Confirmed `radio_protocol.cpp/.h` were already canonical under `Common/source` and generated for both endpoints; no extra mirrored files remained to remove. Added this invariant to the shared-source contract test and R30F verifier, and documented the shared frame API in both endpoint source guides.
- Added concise API/process comments for CRC, HMAC, frame initialization/sealing/verification, and local tick freshness. HMAC setup failure now clears the partial digest and output tag before returning failure.
- Fixed the R23 interface workflow push filter to include `platformio-unified-r30h20` and point the radio-protocol paths at Common, so the active branch receives that gate.
- Local checks: shared staging 40/40, R30F verifier PASS, R30H radio preflight PASS, source-layout PASS, and 60 focused Python tests PASS. Exact-commit GitHub checks remain required after publishing; no physical or RF gate changed.

### Exact-commit CI follow-up — 2026-11-27

- All ten workflows for `db3d720b7d373409d73bef1f41dd1b04f93ef8bd` passed: Boat host [45947373828](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373828), Remote host [45947373771](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373771), Boat+Remote PlatformIO [45947373847](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373847), lifecycle [45947373778](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373778), dual-core benches [45947373757](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373757), mock target [45947373816](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373816), R24 interface gate [45947373864](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373864), queue stress [45947373823](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373823), source inventory [45947373937](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373937), and package [45947373934](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45947373934).
- The active branch now runs the shared interface gate on push. These CI results are software/build evidence only; measured RF airtime/tail, cold-start isolation, and physical safety acceptance remain NOT_RUN.
- **R30H-124W8.5c.2 — production worker activation lock regression (2026-11-27):** Added a Remote host CI source-contract check to ensure `boatRadio_begin()` claims only the legacy owner, setup has no worker-start alternative, Remote radio signoff flags remain zero, and Boat's physical-owner compile lock remains at zero. Exact commit `385a02416852ea94046326f9ec686b9fac66c0eb` passed Remote host [45951550220](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45951550220), primary no-flash PlatformIO [45951550314](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45951550314), and packaging [45951550274](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/45951550274). This protects the disabled default; it does not integrate or activate production ownership. Physical RF evidence remains NOT_RUN.





### R30H-124W8.5c.2 — external owner retirement callback fix (2026-11-27)

- Lifecycle review found that `RemoteExclusiveRuntime::retireApplication()` skipped its revocation callback if another path had already retired `RemoteRadioOwner`. The radio permit was blocked, but the app session and TX generation state could remain uncleared.
- The wrapper now invokes its one-shot application revocation callback on external retirement as well; normal retirement still runs the callback before retiring the owner. Expanded the exclusive-runtime host regression to assert callback ordering for normal shutdown and exactly-once session invalidation after external owner retirement.
- `git diff --check` is the only local verification available; the C++ host regression is queued for the exact-commit lifecycle workflow because no compiler is available in this workspace. No production ownership, RF, hardware, upload or version gate changed.


### Exact-commit CI follow-up — external owner retirement cleanup (2026-11-27)

- Code commit `9abb1dd940bfbc1e4c5c1ac3a6869649a567f38e` adds a dedicated `RemoteAsyncTx::retireSession()` cleanup path for the current I2C owner after `RemoteRadioOwner` has been externally retired. Ordinary `invalidateSession()` remains worker-only, so this shutdown path cannot reopen a retired session. The exclusive-runtime regression verifies one-shot application cleanup on both normal and external retirement.
- All six workflows for that exact code commit passed: Boat/Remote PlatformIO no-flash [46032218250](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218250), Remote host [46032218228](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218228), dual-core lifecycle [46032218231](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218231), standalone dual-core benches [46032218445](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218445), source inventory [46032218313](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218313), and ZIP packaging [46032218219](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46032218219).
- These remain software checks only. Production Remote ownership remains Legacy-only; Boat physical ownership, RF commissioning, upload and firmware version gates remain locked. Hardware cold-start silence and measured RF-tail evidence still require the boards.


### R30H-124W8.5c.2 continuation and map-source integration (2026-11-27)

- Final Remote retirement coverage commit `7c58a8b9e0e68c00f3c0cd7f64e987f5c1c9117b` also asserts that `beginSession()` cannot reopen TX after the owner is retired. Its Remote host [46033369704](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46033369704), lifecycle [46033369623](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46033369623), PlatformIO no-flash [46033369683](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46033369683), and package [46033369733](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46033369733) checks passed.
- Map-source audit found that `ONLINE` selection still rendered SD imagery and advertised an SD fallback, contrary to the documented ONLINE-only policy. Commit `39cb7a0d2a5e003187f920a6b2777d239a52080b` now suppresses offline tile rendering in ONLINE mode and reports that no map is available until an online provider exists. AUTO continues using the verified SD pack while online rendering is unavailable; OFFLINE remains SD-only.
- All four workflows for the map-source code commit passed: PlatformIO no-flash [46034064307](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46034064307), Remote host [46034064405](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46034064405), source inventory [46034064461](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46034064461), and package [46034064475](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46034064475).
- Google/online rendering, credentials, connectivity and licensing integration remain unimplemented. No firmware version, hardware, RF, upload, or production dual-core ownership gate changed.


### Offline map pack workflow integration (2026-11-27)

- Commit `4f6de7e16c7d90269180d5e4179a07ca22cea2ee` aligned the desktop MBTiles export paths with the Remote firmware import contract. The full-archive converter now emits the sorted `coverage_index.csv` and required manifest counts/fields; both exporters reject metadata outside firmware bounds, enforce the 6,000-tile cap, and remove stale completion markers before replacing tile data. The area planner rejects non-finite geometry and oversized plans without building unbounded tile lists.
- Added regressions for firmware-capacity planning, full-archive manifest/index output and interrupted re-export safety. Active-branch Offline Map Tool Tests [46036055901](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46036055901) passed all 12 tests; ZIP packaging [46036055969](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46036055969) passed. The workflow now triggers on `platformio-unified-r30h20`. Local planner tests and Python syntax checks passed; the local full suite lacked Pillow, so the Pillow-dependent exporter tests ran in GitHub CI.
- The generated packs can now follow the firmware's staged import format. Online imagery/provider, credentials, licence catalogue, and physical SD/display acceptance remain outstanding; no release marker or hardware gate changed.

### Flytec branch audit and repository skills — 2026-12-05

- Reconciled local continuation notes with upstream platformio-unified-r30h20 commits through 280d02985f07e96fb02f183bab0dafbb3ed48996. Slow/Fast now has a local neutral-gated joystick scaling profile; Lights has a candidate authenticated command/status path whose Remote, Boat UART, and Sonar GPIO runtime gates remain off.
- Inspected exact-head CI: Boat host, Sonar host/target, Boat+Remote no-flash PlatformIO, and project ZIP packaging passed. No local build/test, flash, or physical validation was performed in this update.
- Added five discoverable repository skills under .agents/skills/ for project continuation, firmware CI, Sonar, map integration, and hardware design. The bundled quick validator could not run because the active Python environment lacks PyYAML; manually checked their required frontmatter, names, descriptions, and scaffold markers.
- Boat VER014 and Remote VER028 remain unchanged.


### Sonar control-frame wake timing audit — 2026-12-05

- Reviewed the disabled auxiliary-light request path. The shared wake-pulse completion sets the candidate 500 ms boot-settle deadline before either sonar-power or light frames can be sent; the suspected early-send issue was not present.
- Renamed the Boat UART deadline from power-specific to control-specific and documented that it gates both control frame types. This is a behavior-preserving clarity change. No build/test, flash, or hardware check was run. Runtime gates remain disabled.


### Combined Boat + Sonar shield requirements and CAD audit — 2026-12-05

- Corrected the carrier requirements and candidate assembly BOM to the current two-board design: combined Boat + Sonar carrier, separate Remote carrier. The earlier three-board preview remains historical.
- KiCad 10.0.8 mechanical fit generator passed the nominal 77 × 79 mm outline checks (1.20 mm between module courtyards, 1.10 mm to the AFE reserve, 2.60 mm USB edge margins); CLI DRC reported 0 violations and 0 unconnected pads for the placeholder PCB.
- These results check modeled geometry only. The exact 40-pin Sonar DevKit, real footprints/connectors, hull dimensions, mounting/height clearances, electrical schematic, ERC and DRC for a routed design remain unresolved. No firmware tests/builds or physical measurements were run.

### Combined Boat + Sonar carrier: owner-confirmed 38-pin board — 2026-12-05

- The Sonar ESP32 count is confirmed as 38 header pins (19 per row). Updated the combined-shield mechanical placeholder, candidate BOM and design notes accordingly; exact manufacturer/revision and mechanical dimensions remain unresolved.
- Regenerated the 77 × 79 mm fit model and SVG. Modeled rectangle checks passed; KiCad 10.0.8 DRC reported 0 violations and 0 unconnected pads. These results validate only generic unnetted placeholder geometry, not physical fit or fabrication readiness.
- No firmware tests/builds or hardware checks were run. Next gate is importing manufacturer CAD for the exact 38-pin module. Boat VER014 and Remote VER028 remain unchanged.

### Combined shield DevKitC reference geometry update — 2026-12-05

- Applied the official ESP32-DevKitC V4 dimensions drawing to the Sonar fit model: 48.26 × 27.94 mm outline, 25.40 mm row spacing, 2.54 mm pin pitch. Espressif lists 4 MB -32E and -32UE variants; exact antenna variant and genuine-vs-clone status still need confirmation.
- Corrected the long-edge USB projection, regenerated the board/SVG, verified 38 J_SONAR pads, nominal rectangle checks and KiCad DRC (0 violations, 0 unconnected pads, 0 footprint errors). Generic USB rectangles and the Boat outline remain nominal; this is not physical fit or fabrication validation.
- No firmware tests/builds or hardware checks were run. Next: use the purchased board's exact variant CAD and verify the Boat controller outline. Boat VER014 and Remote VER028 remain unchanged.

### Both controller outlines matched to Espressif references — 2026-12-05

- Updated Boat geometry from the ESP32-S3-DevKitC-1 V1.1 drawing (62.74 × 25.40 mm; 2.54 mm pin pitch; 22.86 mm row spacing derived from 1.27 mm edge offsets; last pad 8.00 mm from USB end). Both controllers now sit landscape with USB projections facing outward; Boat's 17 × 6.2 mm box represents two ports together and Sonar's 8 × 6.2 mm box one port.
- The 77 × 79 mm model passes nominal rectangle checks with 2.43 mm courtyard spacing, 1.83 mm Sonar-to-AFE clearance, and 0.93/8.17 mm USB edge margins. The Sonar socket retains 38 pads. KiCad 10.0.8 DRC reports 0 violations, 0 unconnected pads, and 0 footprint errors.
- Actual board revisions, USB housings, antenna keepouts, enclosure fit, and fabrication readiness remain unverified. No firmware tests/builds or hardware checks were run.

### Project dashboard and source-audit pass — 2026-12-05

- Added a standalone, bilingual project-management dashboard at `docs/PROJECT_DASHBOARD.html`. It summarizes recorded workstreams and hardware gates, links to the authoritative project documents, and clearly states that it is not a live CI feed or an operator display.
- The read-only inventory reports 334 firmware sources, 78 active compile roots and 301 reachable files; `Common/stage.py --check` passes. The three review-only headers are still referenced by example configuration checks or the intentional generated Common-source staging model, so they are retained.
- Fixed a static-audit false positive by renaming the LVGL flag-call metric to `lvgl_object_flag_api_calls`; these LVGL 9 calls are not deprecated.
- Added detailed contracts to the sonar simulation and acquisition helper functions reviewed so far. Full project-wide function documentation, dead-code review, and candidate file consolidation are ongoing. No firmware build/test or hardware check was run.
- Committed as `6690b1346640197c67091c187439dbdf233945db`; the exact branch ref was confirmed on GitHub. This is an intermediate audit checkpoint, not completion of the full code review.

### Boat dead-code and function-documentation pass — 2026-12-05

- Removed the standalone `BoatCommandPolicy` implementation and its isolated test/CI step after a repository-wide symbol search showed no firmware caller. Active command handling uses the Boat radio/application and safety-supervisor path. Historical records were retained.
- Added function contracts to the active command FIFO, sonar UART adapter, and sensor-port interfaces. No runtime or hardware behavior was intentionally enabled.
- The manual Boat/Remote file count is now 332 source files and 77 top-level build roots. Automated reachability was not rerun because this session's Python launcher could not start; no tests/builds/hardware checks were run.
- Further Boat and Remote code review remains open, including safe consolidation opportunities and function-level comments.
- Boat sonar power commands now fail closed on blocked or short UART writes and only start their reply timeout after the full command frame is accepted.
- Start the Boat's 2-second application timeout at actual sonar request admission, not earlier command receipt. On authenticated session rollover, allow the latest still-fresh echo profile to be offered again to the newly connected Remote.
- Commit `2685650600d706e15420f2236b381799fd5c8a28` was confirmed as the GitHub branch head for `platformio-unified-r30h20`.

### Remote map-client and sonar-display API audit — 2026-12-05

- Added function-level contracts to the Remote HTTPS tile client lifecycle and ownership APIs, sonar chirp-alert functions, and display-preference cache. The comments clarify the one-request/one-result PSRAM bound, validated response path, and that sonar audio is synthesized locally as an echo-candidate chirp.
- No code behavior changed and no build, test, flash or hardware check was run. Broader Remote code review and the project-wide comment/dead-code audit remain open.

### Authority index, archive cleanup and map-renderer documentation — 2026-12-05

- Added `docs/PROJECT_AUTHORITY_INDEX.md` as the consolidated entry point for current project decisions; corrected the live checkpoint's PCB status and current-facing sonar board references to the owner-confirmed 38-pin / 4 MB ESP32 and combined Boat + Sonar carrier concept.
- Archived nine superseded or unreferenced Boat, Remote and project revision documents after checking references; added archive indexes and repaired current-authority/relative links. Retained linked historical records and reference-circuit design documents in place.
- Documented the Remote map renderer functions and their tile/network/cache ownership boundaries. This source change is comments only. No firmware build, host test, flash or physical check was run.
- The project-wide revision link audit and source comment/dead-code review remain open.

### Remote map cache and decoder contracts — 2026-12-05

- Documented the SD online-tile cache, PSRAM PNG decoder worker and map-source selection functions, including their bounded I/O and buffer ownership contracts. This is a comment-only code change; static review found no new behavior issue.
- No build, host test, flash or hardware validation was run. The broader code and revision-file audit remains active.

### Dual-core worker gate audit — 2026-12-05

- Static call-site review confirmed production does not instantiate/start the experimental Boat physical radio task or Remote worker runtime. Production radio ownership remains single-task and commissioning gates are unchanged.
- Remote worker runtime now waits for a healthy worker heartbeat before servicing the PHY dispatcher, closing the dormant startup window where queued work could be serviced while watchdog health was still `Starting`. Added lifecycle and ownership comments; no test/build or hardware validation was run.
- Updated the canonical Common radio-worker header and refreshed both local generated endpoint mirrors; all three file hashes match. The Python `stage.py --check` launcher could not start in this environment, so no automated staging check or firmware build was completed.

### Boat radio arbitration API comments — 2026-12-05

- Documented the Boat's shared-priority, handshake, PHY-service and lifecycle helpers, including STOP-first queue separation and deferred ticket retirement. Comment-only; no build/test/hardware check was run.

### Boat dual-radio transport comments — 2026-12-05

- Reviewed the active Boat radio port's synchronous path and compile/bench-only async path; documented lifecycle, ownership, queue priority, freshness, command correlation and sonar profile contracts.
- Comment-only; no behavior defect identified in this slice. `git diff --check` passed; no build, test, flash or hardware check was run. The code and revision-file audits remain in progress.

### Boat application and mission API comments — 2026-12-05

- Reviewed the Boat application/safety boundary and pure mission supervisors; added function-level contracts to missing public methods without changing behavior.
- Reference scan found no revision-style Markdown record with zero repository text references. This is only a candidate filter; authority consolidation remains the way to distinguish current instructions from linked history. No build, test or hardware check was run.

### Remote command API and checkpoint correction — 2026-12-05

- Documented the Remote command API contracts for STOP, manual control, Home/mission routing, sonar sleep/wake, independent releases and the disabled-by-default Lights output.
- Corrected the continuation checkpoint's top-level current summary to the owner-confirmed Sonar board count and current combined-carrier proposal; retained dated historical decisions. Comment-only source changes; no build/test/hardware checks were run.

### Boat master-status current banner reconciliation — 2026-12-05

- Replaced the stale Boat master top-level “latest/active” R30H-10 and R79 wording with a current Boat + Sonar status, including INA231, the owner-confirmed 4 MB / 38-header-pin Sonar ESP32, combined-carrier concept, locked experimental workers and outstanding physical acceptance.
- Relabeled the superseded R30H-10/R79 banners as dated historical records without deleting their evidence. This documentation correction was checked with `git diff --check`; no build, test or hardware check was run.

### Remote Boat UI function contracts — 2026-12-05

- Added missing function-level comments to map/sonar rendering, LVGL menu navigation, startup status, release status, light controls and physical-action dispatch in `Remote/source/boat_ui.cpp`.
- Corrected the startup contract to match its minimum display-delay behavior. Comment-only; validated whitespace with CRLF-aware `git diff --check`. No build or test was run.

### Remote radio/application contract comments — 2026-12-05

- Added function-level contracts throughout the Remote radio adapter for ownership, handshake/session reset, command and mission admission, authenticated receive validation, STOP status correlation, transport servicing and public status/time accessors.
- Static signature scan found no undocumented implementation functions in that file. Comment-only; `git diff --check` passed with CRLF handling. No build, test or hardware check was run.

### Remote input and ordinary-intent function contracts — 2026-12-05

- Added function comments for joystick calibration/control state, physical button I2C/debounce/interlocks and the dormant worker ordinary-intent ledger.
- Targeted signature scan found no uncommented implementations in the three files; CRLF-aware `git diff --check` passed. No firmware build, host test or hardware check was run.

### Remote radio compatibility-hook cleanup — 2026-12-05

- Removed four unreferenced Remote radio adapter hooks from the header and implementation after checking all repository callers. Kept `RadioSendFn`, which remains used by `DualRadioManager`.
- Updated the corresponding F-10 source-audit note. Static check only; no build/test/hardware validation was run.

### Remote disabled combined-release API cleanup — 2026-12-05

- Removed two unreferenced no-op combined bait/hook release APIs after repository-wide search; retained legacy command enum values and the four active independent release methods.
- Updated F-10 in the source-consistency report. No tests or builds were run.

### Common protocol function contracts — 2026-12-05

- Added function-level comments to the authenticated radio-frame and mission-upload codec implementations, including freshness, digest, timeout and duplicate handling contracts.
- Comment-only; static whitespace validation passed. Shared inline wire-helper and endpoint-mirror checks remain in progress. No build/test was run.

### Common mission wire contracts — 2026-12-05

- Added function-level comments to mission control, stick lease, preparation ACK and neutral-receipt wire helpers in their canonical shared headers.
- Clarified validation and safety boundaries without changing protocol logic. CRLF-aware whitespace check passed; no build/test was run.

### Common sonar and UTC function contracts — 2026-12-05

- Documented the shared sonar frame codecs/parsers, command demultiplexers, sleep policy, profile assembly/retry/receipt state and UTC discipline helpers.
- Comment-only; noted physical OFF and measurement/transit limitations explicitly. `git diff --check` passed with CRLF handling. No build/test was run.

### Common radio session and key-store contracts — 2026-12-05

- Added function-level comments for session key derivation/wiping, replay counters, handshake transitions/timeouts, secure key reads and platform HMAC/nonce helpers.
- Comments preserve that Session V2 is a candidate and physical entropy/provisioning remain unverified. No logic change or build/test run.

### Common generated mirror sync — 2026-12-05

- Staged the latest canonical sonar profile sender comments to the Boat and Remote generated copies after `Common/stage.py --check` identified them as stale. The follow-up check passed for all 46 canonical Common files in both endpoints.
- Mirror diff is comment-only; no build or test was run.

### Bounded dual-core radio service contract review — 2026-12-05

- Added function-level contracts to the dormant bounded RX and TX service ticks. They describe the RX two-frame bound and queue-failure behavior, and TX priority, retryable busy work, stale/inhibited retirement and completion reporting.
- Refreshed/check-verified generated Common staging: `py -3 Common/stage.py --check` passes for all 46 canonical files across Boat and Remote; these header edits require no endpoint mirror updates.
- Comment-only; no runtime behavior changed. No build, test, flash or hardware check was run. Experimental worker ownership remains disabled in production; dual-core runtime acceptance remains open.

### Dual-core queue and generation-gate API review — 2026-12-05

- Added function-level contracts to the shared bounded FreeRTOS frame queues, per-PHY handoff helpers, and TX generation/STOP gate. The comments record nonblocking queue behavior, sticky overflow, queue-owner lifecycle, completion routing, strictly increasing generations, STOP retry semantics and the non-revocable nature of an already admitted hardware TX.
- Comment-only; production worker ownership and radio path are unchanged. No build, test, flash or hardware check was run. Dual-core runtime acceptance remains open.

### Dual-PHY worker lifecycle contract review — 2026-12-05

- Documented `DualPhyWorker` lifecycle, health supervision, bounded callback/join requirements, the dual-link polling snapshot semantics, and the isolated core-affinity diagnostic entry points.
- Static inspection confirms the worker callback must return before its 1 ms yield and owner-side `stop()` is a blocking join; no software STOP path should depend on that join for immediate physical shutdown. The worker remains dormant in production and no logic changed.
- No build, test, flash or hardware check was run. Dual-core runtime acceptance remains open.

### Static source inventory mirror-candidate correction — 2026-12-05

- Corrected `Boat/tools/audit_source_inventory_r30h10.py` so endpoint copies of canonical Common headers are not reported as unused when one endpoint does not include them directly. The Remote sonar data and power protocol files are generated Common mirrors required by the staging contract.
- Re-ran the static inventory into a temporary report: 332 endpoint sources, 46 canonical Common sources, 77 compile roots, 21 test-only headers, zero milestone-named active sources and one retained review candidate (`Boat/source/tracker_sensor_profile.example.h`).
- The audit and Common staging checks pass. No firmware build, host test, flash or hardware check was run; this is static reachability evidence only.

### Boat diagnostic-target audit correction — 2026-12-05

- Corrected stale F-07 wording in `docs/SOURCE_CONSISTENCY_AUDIT_R1.md`: the current Boat sketch constructs and ticks `BoatDualRadioPort`/`BoatApplicationPort`, starts the guarded radio adapter, and can run sensor diagnostics under a private profile. It is still not operational because no commissioned independent physical STOP/current-zero reader or actuator driver is attached, actuator GPIO is locked, and authentication/physical radio acceptance remain open.
- The TODO/FIXME/stub scan found only intentional safe-placeholder UI/diagnostic wording and no actionable TODO/FIXME marker. No code behavior changed; no build, test, flash or hardware check was run.

### Remote settings and map-document consistency pass — 2026-12-05

- Corrected a stale `settings_ui.cpp` comment that still described ONLINE maps as reserved; the current selector is the implemented OSM ONLINE/AUTO/OFFLINE path. Clarified that the System page shows software/resource, SD, radio, key and STOP status without claiming physical acceptance.
- Marked the original Google Maps policy and the 2026-11-16 Remote code review as historical baselines. Their old “implementation pending/placeholders” statements now point readers to the current Remote master status and map checkpoint.
- Comment/documentation only; no runtime behavior changed. No build, test, flash or hardware check was run.

### Remote historical-plan status sweep — 2026-12-05

- Marked the 2026-11-29 map implementation paragraph as historical, and added current-status links to the older GPS/map plan, R2 firmware integration review, and R3 telemetry/command contract. Updated the radio design status to distinguish implemented source adapters from unverified physical pinout, key provisioning and RF acceptance.
- These are status-label corrections; retained the dated technical history. No firmware behavior changed and no build, test, flash or hardware check was run.

### Remote settings function-contract pass — 2026-12-05

- Added missing function-level comments across `Remote/source/settings_ui.cpp` for keyboard/layout events, sonar preference widgets, asynchronous Wi-Fi callbacks, display/control/map builders and category actions. Corrected the misplaced keyboard comment and described what the diagnostics page actually reports.
- A signature scan found no remaining uncommented function definitions in this file. Comment-only; no runtime behavior changed. No build, test, flash or hardware check was run.

### Remote sonar and radio-payload function contracts — 2026-12-05

- Added direct function contracts to Remote's piezo alert, display-preference cache and eight-byte radio payload encoder/decoder helpers. Comments capture local-only alert behavior, preference bounds, little-endian fields, reserved-byte validation and per-subtype telemetry checks.
- Targeted signature scan found no uncommented definitions in these files. Comment-only; no runtime behavior changed. Common staging and whitespace checks pass; no build, test, flash or hardware check was run.

### Remote map policy/projection function contracts — 2026-12-05

- Added direct API contracts to map source persistence/availability, Web-Mercator projection/pan helpers, and the asynchronous Internet reachability probe. The contracts state map bounds, persistence fallback, reachability gates and that the probe task performs blocking network work away from LVGL/control callbacks.
- Targeted signature scan found no undocumented definitions in the three modules; CRLF-aware whitespace validation passes. No runtime logic, build, test, flash or hardware check changed.

### Remote safety, telemetry and storage function contracts — 2026-12-05

- Added direct contracts to the Remote two-key release guard, telemetry freshness/projection path, SD mission-record CRC/backup routines and bounded map-pack copy lifecycle. The release guard comments preserve the key/OK hold and live safety gates; telemetry comments separate display-only diagnostics/simulation from actuator authority.
- Targeted signature scan found no uncommented definitions in these modules. `git diff --check` passes. Comment/documentation only; no build, test, flash or hardware check was run.

### Remote mission UI function contracts — 2026-12-05

- Documented the Mission UI storage fallback, GPS freshness and persistence guards, waypoint editing, explicit release-channel planning, mission-state display, STOP handling, timer refresh and exported waypoint/home APIs.
- Targeted signature scan found no uncommented definitions in `Remote/source/mission_ui.cpp`; `git diff --check` passes. Comment-only; no build, test, flash or hardware check was run.

### Remote lake storage/UI function contracts — 2026-12-05

- Documented profile selection and recovery, map-slot promotion and backup, lake-name and zoom record validation, and the Lake UI's editing, keyboard and activation callbacks.
- Targeted signature scan found no uncommented definitions in `Remote/source/lake_storage.cpp` or `lake_ui.cpp`; `git diff --check` passes. Comment-only; no build, test, flash or hardware check was run.

### Remote joystick ADC function contracts — 2026-12-05

- Documented the ADS1115 register transactions and I2C-owner gate, per-axis conversion timeout/range handling, all-or-nothing four-axis frame publication, initialization validation and public API behavior.
- Targeted signature scan and `git diff --check` pass. Hardware address/strap remains a physical confirmation item; no code behavior changed and no build, test or hardware check was run.

### Remote map manager function contracts — 2026-12-05

- Documented map estimate refresh, center and zoom controls, bounded staged copy setup, manifest validation/import start, close/root APIs and incremental verified map-pack activation.
- Targeted signature scan found no uncommented definitions in `Remote/source/map_manager_ui.cpp`; `git diff --check` passes. Comment-only; no build, test, flash or hardware check was run.

### Remote mission, manifest and expander contracts — 2026-12-05

- Documented manifest parsing bounds/schema, authenticated mission-phase transitions and timeout-to-STOP behavior, MCP23017 CE safe-low/readback checks, and owner-gated I2C register access.
- Targeted signature scan found no uncommented definitions in the four corresponding implementation files; `git diff --check` passes. Comment-only; no build, test, flash or physical acceptance was run.

### Remote offline-map coverage contracts — 2026-12-05

- Added direct implementation and public API contracts for sorted coverage-index loading, safe XYZ lookup, summary counts, Web-Mercator tile conversion and bounded square-coverage estimation.
- Targeted signature scan and `git diff --check` pass. Comment-only; no map pack was generated/imported and no build, test or hardware check was run.

### Remote dual-radio and ACK tracker contracts — 2026-12-05

- Documented link freshness/authentication windows, failover and primary recovery gates, backup command allowlist, ACK session/command/deadline validation, slot recycling and timeout reporting in implementation and API headers.
- Targeted signature scan and `git diff --check` pass. Comment-only; no build, test, radio throughput run or physical acceptance was performed.

### Remote offline-map runtime contracts — 2026-12-05

- Documented coverage stats, tile read/cancel/start/step ownership, staged-pack validation and active style queries in implementation and API headers. Added an explicit standard string header for the implementation's `memcpy`/`strncpy` calls.
- Targeted signature scan and `git diff --check` pass. This was an include hygiene fix plus documentation; no build, map import, test or hardware check was run.

### Remote online-tile cache contracts — 2026-12-06

- Added direct function contracts for cache CRC/sidecar validation, path and storage gates, bounded read/write ownership, HTTP 304 revalidation, and cache transaction state/release APIs.
- Targeted signature scan and `git diff --check` pass. The source file uses CRLF in the repository; the editor emitted a line-ending warning during the check. No build, test, network fetch or hardware check was run.

### Remote online-tile client and decoder contracts — 2026-12-06

- Added direct implementation contracts for bounded HTTP header handling, request-worker scheduling, result-buffer ownership, asynchronous PNG decode, and renderer handoff/release.
- Targeted signature scan and `git diff --check` pass. Git reported its CRLF normalization warning for the edited client source; no build, HTTPS request, decode test or hardware check was run.

### Remote SC18IS606 bridge and NRF link contracts — 2026-12-06

- Documented bounded bridge command/read retries, CE control, nRF register and pipe setup, TX/RX FIFO service, frame validation, queue ownership and transport readiness/diagnostic accessors.
- Targeted signature scan and `git diff --check` pass. No firmware build, radio test or physical acceptance was run; RF remains gated by the existing signoff policy.

### Remote SC16IS750 bridge contracts and usage audit — 2026-12-06

- Added direct contracts for bridge register/FIFO operations, Stream behavior, E22 mode/reset/AUX, guarded commissioning/recovery and bounded read/write verification. Added the missing calibration-screen active-state accessor contract.
- Usage search confirms SC16IS750 is live Boat radio code (`boat_radio.cpp`) and is exercised by radio preflight/hardware-bench sources, so it is retained rather than archived as dead code. Targeted function scan and `git diff --check` pass; no build or hardware test was run.

### Remote host-bench adapter contracts — 2026-12-06

- Documented the mock primary/backup transport methods, mock authenticated-session initialization/retirement, synthetic frame submission and result/latency bench loops in the two tracked Remote host bench sources.
- Targeted signature scan and `git diff --check` pass. The local `Remote/source/dual_core_bench.cpp` is explicitly ignored/untracked by `.gitignore`; its temporary comment edit was reverted to keep the workspace consistent with repository policy. No tests or bench firmware were run.

### Boat radio safety and sonar UART contracts — 2026-12-06

- Added direct contracts for command deduplication, cross-radio command classification, link-loss STOP policy, sonar UART startup gates, wake pulse sequencing, power/light request correlation and bounded mixed binary/DBT parsing.
- Targeted signature scan and `git diff --check` pass. No firmware build, sonar bench, radio test or physical acceptance was run.

### Boat tracker sensor acquisition contracts — 2026-12-06

- Added direct contracts for pin/profile validation, endian decoding, IMU/ADC/BMP280/M100 initialization and polling, freshness-gated Boat snapshot copy, sonar summary/profile publication, DBT parsing and water-temperature input validation.
- Targeted signature scan and `git diff --check` pass. The functions still depend on the exact commissioned sensor wiring/interface; no build or hardware validation was performed.

### Boat radio payload codec contracts — 2026-12-06

- Added direct contracts for little-endian wire helpers, heartbeat/ACK/telemetry subtype decoding, field range and reserved-byte checks, and status/battery/GNSS/navigation/sonar payload encoders.
- Targeted signature scan and `git diff --check` pass. This was documentation-only; no build, test or radio interoperability check was run.

### Boat motor-stage and NRF24 API contracts — 2026-12-06

- Documented the MDD20A stage's output-off/disable/validated-write lifecycle and NRF24 profile setup, asynchronous TX completion, bounded RX queue, local readiness/results and shutdown behavior.
- Targeted signature scan and `git diff --check` pass. Motor stage remains unattached pending independent STOP/rail/watchdog/gate and feedback acceptance; no build or radio/hardware test was run.

### Sonar acquisition and transport function contracts — 2026-12-06

- Added direct contracts for ADC DMA setup/poll/failure cleanup, TUSS4470 SPI gating/register/parity handling, calibrated analog temperature sampling, and sonar UART DBT/profile/temperature transmission.
- Targeted signature scan and `git diff --check` pass. Candidate hardware paths remain commissioning-gated; no firmware build, sonar acquisition run or physical test was performed.

### Revision-note consolidation — 2026-12-06

- Archived the superseded 2026-11-28 R30A checkpoint under `docs/archive/revisions/`; the active project handoff remains the current continuation checkpoint. Archived the old ver029 map UI milestone under `Remote/docs/archive/revisions/` because its Google-only “not implemented” status is stale against the current OSM code.
- Updated both archive indexes and the Remote changelog pointer. Original records remain intact for history; no firmware behavior changed.

### Remote map and mission revision consolidation — 2026-12-06

- Archived the Google-only map design/contract and ver028 offline renderer snapshot because their implementation status predates current OSM integration. Archived mission NVS test plans ver026/027; the SD-backed ver028 checklist remains current.
- Updated Remote master status, changelog, archived historical links and this checkpoint to point to current documents. Source behavior is unchanged; no build, test or hardware check was run.

### README milestone cleanup — 2026-12-06

- Removed the dated sonar update and explicit firmware release markers from the root README; retained a concise current sonar concept and its unverified hardware limits. Revision details remain in the project revision log.
- README scan confirms no dated milestone/update paragraph or firmware package-marker list remains. No source behavior changed.

### Source usage audit — 2026-12-06

- Verified the Remote SC18IS606 bridge has a production firmware caller, a worker compile caller, and host tests; retain its files.
- Verified Sonar ADC DMA, TUSS4470 SPI, UART transmit, and ADC temperature adapters are included by the compile-only target/API profiles but not instantiated by src/main.cpp. This is an intentional hardware commissioning/integration boundary, not safe dead-code removal.
- No source code was changed. Branch fetch confirmed no upstream advance before this note; no build, test, or physical validation was run.

### Remote firmware source-filter cleanup — 2026-12-06

- Excluded the unreferenced mission_lifecycle.cpp reference model from the Remote production PlatformIO source set; retained it for its portable mission protocol regression test. No production behavior was changed.
- Static inspection and git diff --check pass. No firmware build or host tests were run.

### Boat hardware revision archive — 2026-12-06

- Archived the explicitly superseded Boat R19 hardware-selection snapshot and repaired historical links. R20 plus the R27 INA231 override remains the active authority; no BOM decision changed.
- git diff --check passes. No build, test, or physical validation was run.

### Boat R4 integration archive — 2026-12-06

- Archived the superseded R4 board-integration/GPIO candidate pair, repaired historical references and retained both records for traceability. No active hardware decision changed.
- git diff --check passes; no build, test, or physical validation was performed.

### Boat electrical draft archive — 2026-12-06

- Archived three obsolete Heltec-era electrical drafts and removed stale “current schematic” pointers from Boat/Remote master status. Current assembly/concept documents are referenced without claiming a completed schematic.
- `git diff --check` passes. No build, test, or physical validation was performed.
### Boat R5 candidate archive — 2026-12-06

- Moved the superseded R5 Boat board-integration/BOM/pin-schedule set into the revision archive and updated its supersession language. No active hardware choice changed.
- `git diff --check` passes. No firmware or hardware checks were run.
### Boat R8 Heltec/SX1262 archive — 2026-12-06

- Archived three obsolete Heltec/SX1262 architecture snapshots and repaired references. Retained still-applicable steering and MDD20A harness notes.
- `git diff --check` passes. No build, test, or hardware validation was performed.
### Priced BOM VER001 archive — 2026-12-06

- Archived the superseded VER001 BOM summary and dated register, updated live pointers to VER002, and preserved the owner scope decision in current status and VER002. The VER002 subtotal remains explicitly labeled as un-requoted planning data.
- `git diff --check` passes. No online prices were checked and no builds/tests were run.
### MDD20A adapter scope review — 2026-12-06

- Recorded that the retained MDD20A Arduino adapter is uninstantiated and depends on independent gate/STOP/current feedback excluded by the current owner scope. Corrected the Boat source inventory to describe it as an unintegrated candidate; no output behavior was changed.
- `git diff --check` passes. No build/test or hardware check was run.

### Serial diagnostic newline correction — 2026-12-06

- Replaced escaped literal `\n` output with newline escapes in the diagnostic source paths. Verified by source scan and `git diff --check`; no builds or tests were run.
### Boat diagnostic Serial initialization order — 2026-12-06

- Initialized Serial before the Boat startup diagnostics and optional core-probe report; the probe remains disabled by default. No control behavior changed. `git diff --check` passed; builds and tests were not run.

### Remote duplicate Serial initialization cleanup — 2026-12-06

- Removed a redundant second Remote `Serial.begin(115200)` call after confirming the first initialization precedes diagnostic output. No behavior beyond avoiding duplicate initialization changed; no build/test was run.

### Software completion target and common verification sweep — 2026-12-07

- Set the user-requested project finish target to **2026-12-11**. This target covers all software, documentation, CI and design-review work that can be verified without the physical prototype; do not mark hardware acceptance complete to meet the date.
- Locally built all 19 disarmed PlatformIO profiles: Boat 9/9, Remote 4/4, Sonar 6/6. After a strict MSVC host build exposed `size_t` to `uint32_t` narrowing in sonar envelope binning, changed the bin boundaries and loop index to `size_t`; the Sonar 6/6 target sweep and both existing native Sonar contract tests then passed under MSVC C++17 `/W4 /WX`.
- Boat Python suite passed 249 tests; Remote map/tool suite passed 12 tests. `Common/stage.py --check` verified all 46 canonical shared files and `git diff --check` passed.
- Corrected R6.4 CAD artifact workflow [47876426336](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/47876426336) passed and produced front/rear STL, four fit coupons and four preview PNGs. Visual inspection confirms the display opening is through-cut; physical fit and print release remain open.
- No firmware flashed and no hardware commissioned. Production radio-worker ownership remains disabled; sonar probe protocol, Lucky D+T interface, battery/sensor wiring, RF/STOP timing, electrical signoff, mechanical fit, dummy-load and water trials remain hardware-gated. Boat VER014 and Remote VER028 unchanged.

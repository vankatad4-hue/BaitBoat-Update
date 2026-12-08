# R30H-97 — radio core ownership migration
Status: source audit, production worker disabled.
## Observed coupling
- Boat/source/boat_dual_radio_port.cpp: update() combines PHY polling, authenticated session, mission controller and application callbacks. NRF uses SPI; E22 uses HardwareSerial(1); GNSS uses UART2 and sensors use Wire in firmware/Flytec_Boat.ino.
- Remote/source/boat_radio.cpp: both SC18IS606 nRF SPI bridge and SC16IS750 E22 UART bridge use Wire; nRF CE uses MCP23017 on Wire. Remote UI/application reads and mutates boatState, telemetry, mission and ACK state through boatRadio APIs. TF SPI is not the nRF bus.
- Both update functions drain RX with while(receiveFrame(...)); bounded per-cycle processing must be verified before worker migration.
## Required split
Core 0 exclusively owns physical radio driver initialization, polling, TX admission and completion. Core 1 retains authentication/session, mission, STOP application, ACK construction, UI and state. Transfer copied frames and TX completion records with bounded queues; no raw pointers to mutable application state. STOP authentication remains on Core 1; raw RX is not a STOP authority. Preserve correlated ACK and real status ordering.
Remote Wire access requires a single bus ownership strategy covering all clients, including display/touch/input; do not assume Arduino Wire locking is sufficient for multi-transaction bridge operations. Keep existing hardware gates and upload denial.
## Acceptance
1. Inventory every Wire client and transaction sequence; choose bus owner or bounded transaction arbitration.
2. Define frame/completion records and bounded RX/TX backpressure; prove STOP latency under flood.
3. Separate PHY polling from protocol update, test fake drivers and preserve existing single-core path.
4. Compile both targets; physical RF and actuator acceptance remains mandatory.

## Board acceptance sequence — non-actuating

This procedure records evidence for the six physical dual-core gates. It does not enable the production worker, authorize an actuator, or turn a compile/host result into hardware acceptance. The current Boat owner macro is compile-locked to zero and the Remote worker is not started by the production application; a separately reviewed, non-actuating commissioning build is required before any radio-task measurements can run.

### Preflight

- Record the exact Boat, Remote and radio-module revisions, carrier/harness revision, firmware commit, PlatformIO environment, task/core configuration, and signed GPIO/power map. Confirm that the no-upload guard is active.
- Keep motor VM and solenoid VH physically disconnected. Use current-limited logic supplies and RF-only operation. Do not connect any load whose safe state is not independently known.
- Before testing, approve numeric limits for STOP latency, minimum remaining task stack, radio loss/retry rate, maximum bus-blocking interval and shutdown timeout. These values depend on the exact modules and safety case; this document intentionally does not invent them. Missing limits mean NOT_RUN, not an informal pass.
- Capture all timing channels on one external analyzer clock. ESP32 `millis()`, per-core `micros()`, and CI duration are not cross-board latency evidence.

| Gate | Procedure and evidence to retain | Pass condition |
|---|---|---|
| Task/core ownership | Trace task names, handles and core IDs at worker entry and application/I2C/UI entry. Exercise startup, normal polling, fault and retirement. Retain the serial/task trace and build configuration. | Each physical radio has exactly one driver owner on its declared core; application authentication, mission, STOP policy, display and shared-I2C clients remain with their declared owner. No overlap with the legacy owner. |
| SPI/I2C arbitration | Run every identified display/touch/input/storage/radio-bridge transaction while both radio links are serviced. Capture CS and bus activity; record lease contention, maximum hold time, timeouts and queue overflow. Verify vendor display/touch drivers use the same arbitration domain or remain on the sole bus owner. | No concurrent transaction violates bus ownership, no partial bridge transaction, no unbounded wait, no starvation beyond the pre-approved limit, and no lost/corrupt state. |
| Stack margin | Sample each relevant task's minimum stack high-water mark through startup, maximum display/storage activity, simultaneous radio traffic, sonar-profile traffic, error recovery and shutdown. Record units and convert words to bytes using the target `StackType_t`. | Every task stays above its pre-approved worst-case reserve for the entire run; a single final/average sample is insufficient. |
| Radio coexistence | Run primary and backup radios concurrently at the approved airtime limits while exercising sonar profile traffic, display/touch, sensor polling and maximum permitted command load. Retain packet/sequence counters, queue high-water marks, retry/drop counts and external RF/airtime captures. | No unauthorized transmit, command replay, unbounded queue growth, STOP starvation or loss beyond signed service/loss limits. RF legality and RF silence need independent measurement. |
| STOP latency | Mark physical STOP input, Remote admission, transmitted frames, Boat authenticated receipt, queue-generation invalidation and output-disable request on the same analyzer. Repeat idle and worst-case load, including simultaneous link contention and one-link loss. Report min/median/p95/max and sample count. | Measured maximum is within the approved STOP limit; pending motion is invalidated and no stale motion is admitted. This RF-only test does not prove motor/coil current-zero or independent power cutoff. |
| Shutdown and restart | Request worker stop during idle, active TX, queued motion, pending STOP and link fault. Trace queue invalidation, completion retirement, task exit, driver close and radio quiet; then test a separately authorized re-authenticated restart. | No stale ticket transmits after retirement; task exits within its approved bound; storage is retained until exit; and RF quiet is independently observed. Task exit alone is not proof of RF silence. |

The R30H-90 standalone diagnostic now prints each of its two scheduler-test tasks' minimum observed `uxTaskGetStackHighWaterMark()` values as `stack0_raw` and `stack1_raw`. This is a preliminary scheduler-task baseline only: it does not sample production radio, display, I2C, sonar, or application tasks, and it does not establish a safe reserve. Interpret the raw values for the exact target FreeRTOS port and compare them against the approved loaded-run reserve above.

Store the raw analyzer capture, decoded event report, logs, board photos, exact firmware/build identifiers, approved limits, reviewer and date with the hardware gate record. If the necessary commissioning build, signed pin map, limit or capture is absent, mark that gate BLOCKED/NOT_RUN. Never mark it accepted from this checklist alone.

> **R30H-69 (2026-11-23):** Both Boat/Remote `transport_task_queue.h` now serialize ordinary queue operations, STOP overwrite/reset, dequeue and authorized rearm using a FreeRTOS mutex. Atomic STOP latch is set before attempting the mutex; on lock contention, STOP admission **fails closed and must be retried by its caller**. All queue operations use zero-timeout mutex acquisition; this is not yet a proven end-to-end STOP delivery guarantee. Queue `end()` requires stopped worker tasks (never destroy queues while active). Source-contract test extended. **Not yet integrated into radio tasks; already-dequeued commands still require application-level epoch enforcement.** Physical/target concurrency and STOP ACK tests remain pending. Official Boat VER014 / Remote VER028 unchanged.

> **R30H-67 (2026-11-23):** Extended identical Boat/Remote `transport_task_queue.h` with priority STOP admission that resets the pending ordinary-command FIFO and sets an atomic STOP latch. `offer()` and ordinary `receive()` reject work while latched. Only an application-authorized `clearStopLatchAfterAuthorization()` may rearm the queue; `clear()` on session reset remains latched. Source-contract regression extended. **Limitation:** this queue is not connected to live RF/application tasks, and a command already dequeued before STOP still requires an application-level epoch check before actuation. The present design does not yet prove race-free STOP ordering under concurrent producers; full integration and target tests remain pending. No hardware failsafe additions. Official Boat VER014 / Remote VER028 unchanged.

# R30H-66 — ESP32-S3 core ownership and migration acceptance

## Production dual-core preflight audit — 2026-12-06

- **Activation remains disabled:** Boat `BOAT_R30H121_PHYSICAL_OWNER` is compile-locked to `0` with a static assertion. Remote production code retains its legacy radio owner and has no production call site that claims the worker owner. Current firmware therefore has no concurrent production radio worker.
- **Boat ownership seam:** the dormant physical task pins to Core 0 and owns the direct nRF SPI adapter plus E22 UART adapters after startup. Repository source has no other Boat `SPI` calls. The migration relies on exclusive owner transfer, not an SPI mutex; never start it alongside the legacy loop. Queue/driver storage must remain alive until task exit. Shutdown does not prove RF quiescence.
- **Remote ownership seam is incomplete:** the I²C task fence binds SC18IS606 nRF and SC16IS750 E22 `Wire` access to the setup/application task. The dormant Core-0 scheduler submits typed per-link poll requests; `RemoteWorkerRuntime::tick()` services one request by calling the physical adapters from the bound Core-1 application task. It is a request handoff, not worker-owned radio I/O. Both radios are sequential on the same I²C bus; the optional `I2cBusGuard` is not connected to these clients. Remote SD uses the separate hardware SPI/TF path, so the radio bridge does not share the TF SPI bus.
- **Other Remote Core-0 load:** the PNG decoder is pinned to Core 0 at `tskIDLE_PRIORITY + 1`, the same nominal priority as the dormant radio worker. A PNG decode is synchronous inside the worker iteration, and no STOP-latency bound is proven under that load. Network fetch is a separate low-priority unpinned task and does not directly use SPI.
- **Queue and STOP protection:** FreeRTOS frame queues carry copied fixed-size DTOs; queue initialization precedes worker start, overflow latches a fault, and storage must not be destroyed until all producers/consumers stop. The dormant command handoff adds an atomic STOP epoch/latch and a dedicated STOP slot; queue admission is not an ACK, and an already-dequeued command still needs an execution-boundary epoch/STOP check. The Boat physical policy arbitrates STOP ahead of routine traffic per PHY, but one worker polls the two radios sequentially and cannot preempt a call already in progress.
- **Latency/concurrency evidence:** `Remote/tests/r30h116_latency.cpp` uses a synthetic clock (7/13 µs fixture costs), so it verifies metrics arithmetic and queue policy only. Boat records a maximum worker-step duration but defines no accepted latency threshold. No RF-airtime, bus-blocking, simultaneous traffic, real STOP delivery or hardware timing was measured. `RemoteI2cRequestScheduler` expires queued polls at 100 ms and faults a lane after a 200 ms response timeout; these are provisional limits, not accepted RF deadlines.
- **Disposition:** do not enable production ownership. Software next gate is to redesign Remote ownership so physical I²C calls have one explicit worker owner (or formally retain the application owner and stop calling it a radio-worker migration), then add simultaneous-link/STOP-in-flight and queue-saturation target-independent regressions. Hardware acceptance must measure per-link bus/RF service time, STOP end-to-end/ACK latency, queue age, radio airtime/tail, task stack high-water and decoder contention on the identified boards.

## Current status snapshot — 2026-12-01

- Boat now has a compile-only asynchronous endpoint and pinned physical radio task path. The endpoint target builds, but `BOAT_R30H121_PHYSICAL_OWNER` remains statically locked to `0`; the default firmware keeps the legacy application owner and does not launch the physical worker.
- Remote has worker-side handshake/control/runtime components and regressions, but production `boatRadio_begin()` still claims the legacy owner. No production worker task is launched; the worker-side command path remains STOP-only behind the dormant owner seam.
- Both Arduino application loops still own their established sensor/UI work. Boat's sensor and sonar UART polling remain in the application loop; Remote's LVGL, touch, SD/map rendering and radio API polling remain on the existing UI/application path. The core-0 probe is disabled by default and is diagnostic only.
- Exact-commit Boat/Remote firmware compilation and an R30H-90 bench-target compile passed in [Actions run #46706565438](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46706565438). This confirms compile coverage only; it is not evidence that a worker ran on a board or that RF, STOP latency, watchdog, stack or heap behavior passed.
- Production migration is still gated on inspected boards/radios, the cold-start RF isolation capture, separate airtime/RF-tail measurements and independent evidence review. Keep both production endpoints on the legacy owner until those inputs and the staged target acceptance exist.

## Current verified source behavior
Both Boat and Remote use Arduino `setup()/loop()` as their single application execution path. `core0_probe.h` contains an opt-in, self-terminating task pinned to Core 0; `FLYTEC_ENABLE_CORE0_PROBE` defaults to **0**. Neither endpoint currently has a live RF worker task pinned to Core 0. `xPortGetCoreID()` diagnostics report the **actual** Arduino loop core when run on the device. The host build does not prove the runtime core number.

## Intended ownership after migration

| Core | Boat | Remote |
| --- | --- | --- |
| Core 0 (pinned task) | Authenticated nRF24/E22 radio I/O, session management, RX validation, ACK/telemetry transmit | Authenticated nRF24/E22 radio I/O, session management, STOP/ACK handling, telemetry receive |
| Core 1 (Arduino loop, subject to on-device verification) | GNSS/IMU, navigation/autopilot, motor and solenoid command policy, battery monitoring, software STOP/RTH state | LVGL, display/touch, SD/maps, joystick/physical buttons, command generation, UI state |
| Crossing | Bounded FreeRTOS queue of validated commands and status snapshots; dedicated STOP-priority channel | Bounded outbound command queue, STOP-priority channel and immutable inbound telemetry snapshots |

## Non-negotiable software contracts
- Only the radio worker may own and call RF24/E22/SC16IS750/SC18IS606 transports after migration; no direct loop-thread calls to those instances.
- LVGL/display/SD, I2C/SPI buses and shared `boatState` remain single-owner unless a documented mutex/queue handoff is introduced.
- Authenticate and sequence-check STOP **before** inserting it into the priority queue. A queue flag is not authorization.
- A STOP event must invalidate/drain previously queued motion/release commands; subsequent commands require explicit existing STOP-clear policy. This is not yet implemented.
- Preserve STOP ACK and subsequent STOP status; do not infer success from queue admission alone.
- Never block STOP on a full ordinary queue; bound latency under primary/backup loss, session rollover and queue saturation.
- Start tasks only when both queues and transport drivers initialize; failure leaves current single-loop behavior and disabled outputs, not a partial dual-core mode.
- Software-only STOP/RTH is the chosen design. No dedicated hardware failsafe components or hardware safety tests are introduced.

## R30H-66 next integration gate
1. Capture baseline radio `begin/update/send` call graphs on both endpoints, including callback entry points.
2. Introduce a *single* worker-owned RF interface and immutable command/telemetry DTOs.
3. Add tests for queue overflow, STOP stale-command invalidation, ACK ordering, 10-second both-radio loss and LoRa recovery.
4. Compile Boat and Remote, run portable host tests, then enable the pinned RF worker behind a feature flag only after ownership tests pass.
5. On physical hardware, log both core IDs and measure STOP and telemetry latency; no physical measurements are claimed here.

**Release policy:** Boat VER014 / Remote VER028 remain unchanged until physical acceptance.

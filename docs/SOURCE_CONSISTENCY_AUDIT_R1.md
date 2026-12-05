# Source Consistency & Compile Preparation Audit R1

> **Current branch update (2026-12-01):** this R1 audit contains historical findings. Primary Boat and Remote PlatformIO targets and Remote portable host checks now pass at implementation commit `a2e88197d0cec4d85db8d8362e9b262015ce479d`. Physical hardware acceptance, authentication provisioning, actuator operation, sonar acquisition and full radio-system acceptance remain open. See `MAP_CONTINUATION_CHECKPOINT_VER001.md` and `Sonar/CONTINUATION.md` for current subsystem gates.

**Date:** 2026-11-20  
**Branch:** `hardware-ready-dual-radio-r1`  
**Audited head before changes:** `1f75a2ecb2d364d56340e0050c07d50e7e71cbe6`  
**Status:** Historical audit text below is retained for traceability. The current-branch build and host-test result is recorded in the update above; physical runtime acceptance remains incomplete.

## Scope and method

The original review was source inspection only. Current branch CI now adds a successful primary Boat/Remote target compile and Remote host suite, but neither result validates actual display, SD, radio, sonar or actuator hardware.

## Findings

### F-01 — Target build definition exists; physical board match remains open (OPEN)
The current primary PlatformIO Boat and Remote targets compile and link successfully in GitHub Actions run [#46706565438](https://github.com/vankatad4-hue/BaitBoat-Update/actions/runs/46706565438), on implementation commit `a2e88197d0cec4d85db8d8362e9b262015ce479d`. Exact purchased board revisions and physical pin/resource matching still require owner confirmation.

**Action required:** retain the passing exact-head build record and verify APIs, pin routing and behavior on the actual boards.

### F-02 — Session-start handshake could strand after a lost first packet (FIXED IN SOURCE)
Remote originally sent its session-start marker once at startup. If the marker or the Boat reply was lost, the peers could remain unpaired for the entire boot. Boat also ignored same-session marker duplicates after the first one, preventing it from retransmitting a lost reply.

**Fix applied:** Remote retries authenticated session markers independently per link until that link's response is observed (nRF retry interval 500 ms; E22 interval 3 s and subject to the existing duty limiter). Boat responds idempotently to repeated authenticated same-epoch markers. This is source-level correction only; the retry/response path has not yet been built or integration-tested.

### F-03 — Authentication deliberately unavailable (BLOCKER BY DESIGN)
Both key-store implementations return false and clear output; no secure provisioning or persistent anti-replay mechanism exists. Radio command transmission/authenticated receive remains fail-closed. The session retry fix is therefore dormant until key provisioning is implemented.

**Action required:** design and review provisioning, storage protection, session uniqueness/replay protection, and reboot behavior before enabling command traffic.

### F-04 — Boat receive/queue/ACK path lacks integration tests (HIGH)
Portable tests cover codecs, sequence guard, queue, dedupe/policy and ACK/payload utilities. They do not exercise `BoatDualRadioPort` session reset, radio-origin provenance, cross-radio duplicate command IDs, queue-full ACK, ACK envelope sealing, or queue-clearing behavior end-to-end. ACCEPTED remains queue receipt, not execution.

**Action required:** add fake transport tests around the dual-radio port and explicitly verify ACCEPTED, DUPLICATE, BUSY and future EXECUTED lifecycle.

### F-05 — Host test automation is asymmetric (OPEN — IMPROVED)
Boat portable tests have a GitHub Actions workflow with strict warnings. Remote host tests now run through `.github/workflows/remote-host-tests.yml`; the current branch run passed, including physical input debounce/release arbitration, sonar-independent payload and map policy tests.

**Action required:** keep expanding integration coverage, especially joystick UI focus arbitration and source-level sonar runtime seams.

### F-06 — Target compilation passes; UI behavior remains unverified (HIGH)
The primary Boat/Remote compile/link passed in CI. The Remote map renderer, PNGdec dependency and LVGL source integration therefore pass the current target compiler. Menu/map interaction, cache and TLS behavior, touch targets, Cyrillic text, PSRAM pressure, display refresh and lifecycle still need hardware/simulator acceptance.

**Action required:** exercise LVGL flows and map switching on the actual Waveshare display; measure memory and refresh under online tile load.

### F-07 — Boat firmware remains a guarded diagnostic target (OPEN — NOT OPERATIONAL)
**Historical finding corrected 2026-12-05:** the current `Boat/source/firmware/Flytec_Boat.ino` does construct `BoatDualRadioPort` and `BoatApplicationPort`, calls `radio.begin()` and `application.tick()`, and conditionally runs sensor/sonar diagnostics when a private `tracker_commissioned_config.h` is present. The old statement that the sketch did not assemble or call these modules is stale.

The current sketch still does **not** make Boat operational: no commissioned independent physical STOP/current-zero reader is attached, no commissioned actuator driver is attached, actuator GPIO remains unassigned, and authentication key provisioning/accepted physical radio setup remain unavailable. Application calls therefore operate under fail-closed diagnostic gates; they do not prove motor/release operation. Keep outputs disconnected until the independent interlocks and bench acceptance gates are implemented and signed.

**Action required:** finish safe application integration and production key/transport provisioning only after physical safety inputs, actuator hardware, pin allocation and dummy-load acceptance are ready. Do not remove the guarded target behavior or infer operational readiness from source construction or a successful compile.

### F-08 — E22 airtime accounting is RAM-only (HIGH FOR RF COMPLIANCE)
The 60-minute bucket limiter resets when the MCU restarts and uses estimated airtime. A reboot could reset the duty accounting window. The selected E22 profile and allowed band/duty rules still require country-specific review and actual airtime measurement.

**Action required:** persistent conservative duty accounting or a documented regulatory-safe boot lockout; verify radio profile and actual TX time before RF use.

### F-09 — Online map source passes target build; physical acceptance remains open
The 2026-12-01 integration connects the OSM tile client, persistent cache, PNGdec row decoder and visible tile slots. It gates AUTO selection on workers, hotspot, GPS UTC and reachability and adds visible attribution. The exact dependency build passed at `a2e88197d0cec4d85db8d8362e9b262015ce479d`; no physical Remote acceptance run has occurred. Standard OSM raster is the only online style in this implementation.

**Action required:** validate cache, network, decoder memory, display responsiveness and source-switch failure paths on the physical Remote. Keep offline SD packs as the dependable fallback path.

### F-10 — Unused compatibility hooks and placeholders (LOW / CLEANUP)
The unused Remote radio adapter hooks `boatRadio_setTransport`, `boatRadio_setReady`, `boatRadio_reportValidPacket`, and `boatRadio_reportFailure` and the uncalled combined-release APIs `boatCommands_releaseBait` / `boatCommands_releaseHook` were removed on 2026-12-05 after repository-wide reference searches found no callers. This removes a no-op transport setter, stale external-owner seams, and disabled ambiguous release wrappers; authenticated frame dispatch and the four independent release APIs remain authoritative. Other UI/telemetry/sonar/map placeholders must be reviewed individually before removal.

## Source-level consistency observations

- The 32-byte packed frame layout and CRC/HMAC field ordering are mirrored in Remote and Boat source. Portable codec tests use authentication/freshness stubs; they do **not** validate cryptography.
- Radio command encoder/decoder policy mirrors backup-link restrictions and rejects combined legacy releases.
- Remote display source has a strict LVGL 9.6 check; there is no manifest to guarantee that version.
- The map import validates staged manifest/index shape, ordered rows, declared count and RGB565 tile byte size, then copies in chunks. Failure paths are fail-closed; import integrity/atomic activation has not been tested on SD hardware.
- Mission storage uses CRC validation and SD/NVS fallback/migration source paths; filesystem power-loss behavior and actual SD hardware are not tested.
- The primary Boat/Remote PlatformIO profile and linked source set passed CI at the recorded implementation commit; compilation of every optional environment and physical behavior remains separate acceptance work.

## Session-start retry verification plan

1. With a test harness and provisioned test key, drop the first Remote SESSION_START frame; verify retry causes Boat to establish the session.
2. Drop the first Boat SESSION_START reply; verify duplicate Remote marker causes Boat to resend and Remote marks that link confirmed.
3. Drop all nRF traffic while E22 is available; verify E22 marker retries obey duty limiter and the backup session is confirmed.
4. Drop E22 reply but keep nRF functioning; verify per-link state does not cause repeated resets of the established epoch.
5. Inject a different authenticated epoch and stale sequence; verify expected session-reset/replay policy is explicit.
6. Confirm no actuator path is connected and no command is executed during these tests.

## Gate before target compilation — historical checklist; now superseded by the target-compile follow-up below

- [ ] Exact Remote display SKU/revision and board package confirmed.
- [ ] Exact Boat ESP32-S3 board revision and pin/resource audit frozen.
- [ ] Dependency versions and build configuration pinned.
- [ ] Remote host tests run and CI workflow added.
- [ ] Boat host workflow observed green on current source.
- [ ] Session retry fix integration test added.
- [ ] Compiler build of all Remote source modules and Boat transport modules attempted.
- [ ] Compile diagnostics corrected and retained in build log.
- [ ] No claims of target/hardware validation until an actual board test is recorded.

## Change made during this audit

- Remote session-start markers now retry on each configured radio until that radio's reply is seen.
- Boat same-session marker handling now re-sends its response for idempotent retries.
- No release marker was bumped; these are development-branch source changes, not a hardware-ready release.


## Target Compile #14 error and correction
- **F-03 (compile blocker, corrected in source):** `Remote/source/offline_map.cpp` used `g_map_attribution` without declaring it. Target Compile #14 logged repeated compiler errors at attribution reset, manifest parsing, and getter/copy sites.
- Correction: module-private `static char g_map_attribution[256] = {0};` added at file scope. Commit `9aa20b0d987f94ea5b49e46509ae0ba10cc9d36b`.
- Verification gate: Target Compile #15 must compile/link successfully before marking this finding validated.



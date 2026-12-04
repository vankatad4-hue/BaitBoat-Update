# Flytec V080 modular bait-boat retrofit

This repository contains the Boat controller, handheld Remote, firmware, hardware decisions, tests, and commissioning procedures for the Flytec V080 retrofit.

## Project guide

- [Boat firmware and hardware](Boat/README.md)
- [Remote firmware and hardware](Remote/README.md)
- [Project revision and updates](PROJECT_REVISION_AND_UPDATES.md)
- [Master project specification — what we are building](docs/MASTER_PROJECT_SPECIFICATION.md)
- [Active continuation checkpoint — where we are](docs/CONTINUATION_CHECKPOINT_VER001.md)
- [Project progress review](docs/PROJECT_PROGRESS_REVIEW_R1.md)

## Development setup

VS Code with PlatformIO is the primary build and CI path for both endpoints. See [the PlatformIO workflow](docs/PLATFORMIO_PRIMARY_WORKFLOW_R30H10.md) and [workspace file](Flytec_V080.code-workspace).

```powershell
pio run -d Boat -e boat_n32r16v_diagnostic
pio run -d Remote -e remote_waveshare_43_diagnostic
```

These are compile-only targets. A successful build or host simulation does not establish physical commissioning or hardware acceptance.

## System overview

- **Boat:** ESP32-S3 controller, GNSS/compass, nRF24 primary radio, E22 backup radio, motor driver, and release controller.
- **Remote:** Waveshare ESP32-S3 touchscreen controller with LVGL, primary and backup radio links, joysticks, and SD-backed offline maps.
- **Official firmware markers:** Boat VER014 and Remote VER028.

**Sonar design — 2026-12-01 update:** The current concept is one custom shield combining a dedicated ESP32 sonar coprocessor and TUSS4470 circuit. The separate Open Echo shield is superseded; its repository remains a software/reference source only. The Lucky D+T 200 kHz / 45° transducer and its digital temperature output remain unverified against the selected monitor and have no confirmed pinout/protocol. The shield is still a concept, not a fabrication-ready PCB.

## Operational status

Firmware upload and physical RF/hardware commissioning remain controlled by unsigned project gates. Do not treat compilation, simulated tests, software acknowledgements, or GPIO register readback as proof of physical operation. Keep actuators disconnected unless the applicable approved commissioning procedure authorizes a specific test.

For current decisions, test evidence, open work, and revision history, use the linked project documents above.

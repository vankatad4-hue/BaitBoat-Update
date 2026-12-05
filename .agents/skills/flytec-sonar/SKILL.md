---
name: flytec-sonar
description: Develop and review Flytec Sonar acquisition, coprocessor transport, sleep control, and Remote display paths.
---

# Flytec Sonar

Use for Sonar ESP32 firmware, TUSS4470 acquisition, echo-profile transport, Sonar power or auxiliary-light control, water-temperature input, and the Remote sonar screen.

## Source and data boundaries

- Read docs/MASTER_PROJECT_SPECIFICATION.md, docs/CONTINUATION_CHECKPOINT_VER001.md, Sonar/CONTINUATION.md, the shared sonar protocol headers, and the relevant Boat/Remote integration before changing a wire contract.
- Keep simulated sonar profiles distinct from measured profiles through Boat transport and Remote rendering. Simulation must remain visibly marked not-live and must not set measured validity, live sonar state, alarms, or actuator permissions.
- Treat host protocol coverage and PlatformIO profiles as software evidence. They do not prove transducer drive, echo timing, calibrated depth, UART voltage, sleep current, wake behavior, or physical detection.
- Do not infer the Lucky D+T cable interface is digital, RS-232, RS-485, or NMEA. Choose no decoder or transceiver without exact probe/monitor documentation and model identification.
- Preserve single-owner UART parsing and STOP/control priority. Binary payload bytes must not leak into the ASCII DBT parser.

## Activation gates

- Keep runtime gates disarmed until exact board, pin routing, signal levels, power switch/default state, and associated schematic have been reviewed.
- A correlated command ACK is software application evidence, not proof of lamp illumination, AFE current, or output state.
- Keep TUSS AFE and auxiliary-light power states independent. Unknown output state must never be treated as confirmed OFF.
- For profile chunk/retry limits, history depth, or command IDs, inspect the current protocol headers and tests instead of copying old checkpoint values.
# Board simulation checks

This folder contains a repeatable LTspice check for candidate Boat-to-Sonar
wake and UART logic timing.

## Run

On Windows with LTspice installed:

```powershell
powershell -ExecutionPolicy Bypass -File .\docs\PCB_DESIGN\simulation\run_boat_sonar_wake_uart.ps1
```

The script runs the netlist in a temporary directory, checks the 20 ms wake
pulse, 500 ms boot settle, translated logic levels, and an 8.68 µs UART start
bit, then deletes temporary simulator output.

## What this simulation establishes

`boat_sonar_wake_uart_logic.cir` is a behavioral/ideal translator model. It
checks timing and logic behavior under the stated 50 pF load. The B source
forces a 3.3 V output from a 1.8 V command and is **not** a model of the
candidate SN74AXC1T45 silicon. It does not check the actual ESP32 pins, board
power sequencing, translator propagation/drive, cable noise, current,
regulator/rail stability, TUSS4470 acquisition, transducer acoustics, sonar
temperature, radio throughput, STOP latency, or motor/solenoid loads.

LTspice simulation is useful for software timing contracts and selected
modeled circuits. It cannot replace pinout confirmation or electrical and
mechanical acceptance. Keep synthetic sensor values marked as synthetic; do
not use them as live temperature, sonar, or vessel-readiness evidence.

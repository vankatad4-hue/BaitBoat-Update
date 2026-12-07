# Lucky D+T digital temperature input — R1

**Status:** transducer-to-Sonar electrical output/protocol not documented; no hardware decoder enabled. Reviewed 2026-12-07.

## Requested behavior

Read the water temperature associated with the Lucky D+T sonar assembly as a digital thermometer value, then carry it over the existing Sonar → Boat → Remote digital telemetry path.

## Confirmed software path

- `Common/source/sonar_data_protocol.h` defines a framed water-temperature message with signed centi-degrees and a sample number.
- Sonar's UART transmitter can encode that message. Boat validates and receives it; the existing Boat radio telemetry and Remote UI carry and display the normalized value with stale-data expiry.
- These are digital transport and presentation contracts. They do not acquire a reading from the Lucky transducer.

## Lucky hardware evidence and limit

The manufacturer describes its [718LIC wired D+T](https://www.luckylaker.com/products/luckylaker-sensor-718lic) as a transducer that requires a fish-finder monitor. Its [D+T transducer listing](https://www.luckylaker.com/products/luckylaker-sensor-1108) specifies sonar range, beam angles, and cable length, while the manufacturer's [wired-versus-wireless explanation](https://www.luckylaker.com/pages/wireless-sonar-vs-wired-sonar) says the DT interface supports both depth and water-temperature measurement. These sources document capability, not an electrical digital stream from the transducer cable. The official [manual download page](https://www.luckysonar.com/pages/lucky-download) links a 718LIC-T manual, but its available content does not establish conductor mapping, a temperature pin, signal levels, waveform, framing, or conversion protocol for a third-party ESP32.

The owner's selected design target is a normalized digital temperature sample on the existing Sonar → Boat → Remote data path. Treat that as the firmware contract only; it does not prove that the transducer emits a standalone digital temperature output. The signal may require processing by a compatible Lucky monitor, and no direct-probe acquisition driver should be enabled until that interface is documented for the exact hardware.

## Manufacturer source recheck — 2026-12-07

The official [Lucky manual download page](https://www.luckysonar.com/pages/lucky-download) lists an FF718LIC-T manual, but the public listing provides no probe cable pinout or host data-output protocol. The official [LUCKYLAKER D+T cable-transducer listing](https://www.luckylaker.com/products/luckylaker-sensor-1108) advertises depth plus temperature capability and explicitly says the cable transducer needs to work with a fish-finder monitor. That supports the D+T feature, but does not identify a digital serial output on the cable. It also describes the 1108 transducer, so it must not be used as a pinout specification for a different Lucky model. No reviewed manufacturer source specifies RS-232, RS-485, UART, I²C, 1-Wire, conductor colors, voltage levels, or message encoding for the exact project probe.

Interpret the owner's phrase “Lucky D+T digital output” as the selected normalized telemetry format, not a confirmed hardware bus. The software decoder remains unselected and gated until the exact transducer model and monitor/interface documentation are available.

## RS-232 / RS-485 assessment — 2026-12-03

Neither interface can currently be assumed for this probe:

| Candidate link | What the project/manufacturer material establishes | Status |
| --- | --- | --- |
| Lucky transducer cable → compatible fish-finder monitor | The manufacturer describes a wired acoustic transducer; its D+T label means depth plus temperature capability. No RS-232, RS-485, NMEA, pinout, voltage, or serial framing is published. | Proprietary/unknown transducer interface; do not connect it to ESP32 UART pins. |
| Lucky monitor → Flytec controller | The reviewed FF718LIC-T listing/manual describes the monitor and display functions, but no host data-output port or serial protocol is documented. | No usable monitor data interface identified. |
| Sonar ESP32 → Boat controller | This is Flytec's own candidate UART link: 115200-8N1 with a framed project protocol. Candidate Sonar GPIO22 TX connects to Boat GPIO21 RX; hardware and pin-level audits remain unsigned. | Separate from the Lucky transducer link; it does not imply RS-232 or RS-485. |

RS-232 is single-ended bipolar signaling and would require a suitable RS-232 line transceiver before an ESP32 UART. RS-485 is differential and would require an RS-485 transceiver, direction control or an auto-direction part, bus bias/termination as appropriate, and a documented protocol. No such Lucky interface or transceiver is present in the current Sonar design. Do not select either transceiver or add termination from a guess.

To reopen this branch, identify the exact transducer and compatible monitor model and obtain a manufacturer pinout/data-output specification. If a monitor output is confirmed, select the matching physical transceiver from its voltage/electrical standard and implement that monitor's documented data format. If only the transducer cable is available, a safe analog/digital sensing design needs its exact cable pinout and signal specification first.

Therefore, do not invent a UART, I²C, 1-Wire, or other decoder for the probe. A software simulator can validate the normalized frame and downstream Boat/Remote behavior with synthetic values, but cannot establish that the Lucky unit emits such values or determine its wiring. A live digital-source driver needs a documented matching monitor/module output or a captured, electrically safe protocol trace from the exact assembly.

## Operational acceptance policy

Software may be built and exercised using explicitly marked synthetic sensor values. The user interface must keep missing or stale water temperature unavailable rather than presenting simulated values as real. Software-only success does not verify sonar acquisition, electrical compatibility, motor/solenoid load paths, or physical vessel readiness. Keep unverified physical outputs behind their existing fail-safe gates.

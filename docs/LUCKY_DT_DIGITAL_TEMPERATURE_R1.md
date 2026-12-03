# Lucky D+T digital temperature input — R1

**Status:** transducer-to-Sonar electrical output/protocol not documented; no hardware decoder enabled. Reviewed 2026-12-03.

## Requested behavior

Read the water temperature associated with the Lucky D+T sonar assembly as a digital thermometer value, then carry it over the existing Sonar → Boat → Remote digital telemetry path.

## Confirmed software path

- `Common/source/sonar_data_protocol.h` defines a framed water-temperature message with signed centi-degrees and a sample number.
- Sonar's UART transmitter can encode that message. Boat validates and receives it; the existing Boat radio telemetry and Remote UI carry and display the normalized value with stale-data expiry.
- These are digital transport and presentation contracts. They do not acquire a reading from the Lucky transducer.

## Lucky hardware evidence and limit

The manufacturer describes its [718LIC wired D+T](https://www.luckylaker.com/products/luckylaker-sensor-718lic) as a transducer that requires a fish-finder monitor. Its [D+T transducer listing](https://www.luckylaker.com/products/luckylaker-sensor-1108) specifies sonar range, beam angles, and cable length, while the manufacturer's [wired-versus-wireless explanation](https://www.luckylaker.com/pages/wireless-sonar-vs-wired-sonar) says the DT interface supports both depth and water-temperature measurement. These sources document capability, not an electrical digital stream from the transducer cable. The official [manual download page](https://www.luckysonar.com/pages/lucky-download) links a 718LIC-T manual, but its available content does not establish conductor mapping, a temperature pin, signal levels, waveform, framing, or conversion protocol for a third-party ESP32.

The owner's selected design target is a normalized digital temperature sample on the existing Sonar → Boat → Remote data path. Treat that as the firmware contract only; it does not prove that the transducer emits a standalone digital temperature output. The signal may require processing by a compatible Lucky monitor, and no direct-probe acquisition driver should be enabled until that interface is documented for the exact hardware.

Therefore, do not invent a UART, I²C, 1-Wire, or other decoder for the probe. A software simulator can validate the normalized frame and downstream Boat/Remote behavior with synthetic values, but cannot establish that the Lucky unit emits such values or determine its wiring. A live digital-source driver needs a documented matching monitor/module output or a captured, electrically safe protocol trace from the exact assembly.

## Operational acceptance policy

Software may be built and exercised using explicitly marked synthetic sensor values. The user interface must keep missing or stale water temperature unavailable rather than presenting simulated values as real. Software-only success does not verify sonar acquisition, electrical compatibility, motor/solenoid load paths, or physical vessel readiness. Keep unverified physical outputs behind their existing fail-safe gates.

# Lucky D+T digital temperature input — R1

**Status:** digital acquisition protocol not documented; no hardware decoder enabled. Reviewed 2026-12-02.

## Requested behavior

Read the water temperature associated with the Lucky D+T sonar assembly as a digital thermometer value, then carry it over the existing Sonar → Boat → Remote digital telemetry path.

## Confirmed software path

- `Common/source/sonar_data_protocol.h` defines a framed water-temperature message with signed centi-degrees and a sample number.
- Sonar's UART transmitter can encode that message. Boat validates and receives it; the existing Boat radio telemetry and Remote UI carry and display the normalized value with stale-data expiry.
- These are digital transport and presentation contracts. They do not acquire a reading from the Lucky transducer.

## Lucky hardware evidence and limit

The official [718LIC wired D+T product listing](https://www.luckylaker.com/products/luckylaker-sensor-718lic) describes a cable transducer that must work with a fish-finder monitor and advertises depth/temperature capability. It does not publish conductor mapping, a digital bus, voltage levels, message format, or a temperature conversion protocol. The official [manual download page](https://www.luckysonar.com/pages/lucky-download) links the 718LIC-T operator manual, but the available documentation does not establish a digital electrical interface from the transducer to a third-party ESP32.

Therefore, do not invent a UART, I²C, 1-Wire, or other decoder for the probe. A software simulator can validate the normalized frame and downstream Boat/Remote behavior with synthetic values, but cannot establish that the Lucky unit emits such values or determine its wiring. A live digital-source driver needs a documented matching monitor/module output or a captured, electrically safe protocol trace from the exact assembly.

## Operational acceptance policy

Software may be built and exercised using explicitly marked synthetic sensor values. The user interface must keep missing or stale water temperature unavailable rather than presenting simulated values as real. Software-only success does not verify sonar acquisition, electrical compatibility, motor/solenoid load paths, or physical vessel readiness. Keep unverified physical outputs behind their existing fail-safe gates.

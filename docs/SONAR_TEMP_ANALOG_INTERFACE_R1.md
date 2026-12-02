# Sonar water-temperature analog interface — R1

> Historical request superseded 2026-12-02. Current owner target and evidence are recorded in [Lucky D+T digital temperature input R1](LUCKY_DT_DIGITAL_TEMPERATURE_R1.md); the R1 ADC scaffold is not a selected or enabled Lucky sensor interface.

**Status:** discovery required; no ADC runtime enabled. Updated 2026-11-30.

## Owner request

Read the Sonar water temperature as an analog value from a transistor and report it through the existing Sonar → Boat → Remote telemetry path.

## What is known

- The candidate is the wired Lucky 718LIC D+T transducer. The official listing advertises water temperature, 200 kHz sonar, a 45-degree beam, and a 7.62 m cable.
- Current firmware already has a normalized signed centi-degree temperature payload and Remote display support.
- The Sonar target is statically disarmed. GPIO34 (ADC1_CH6) is the candidate for shield echo VOUT; GPIO35 (ADC1_CH7) is now a separate, unsigned temperature-ADC candidate. The [official DevKitC V4 header table](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html) lists IO35 as GPIO35/ADC1_CH7/input-only. Neither lead may be connected until the exact sensor conductor, signal range, and conditioning are checked.
- Public manufacturer material reviewed for this snapshot does not identify a transistor, thermistor, conductor mapping, bias current/voltage, transfer function, or calibration curve for the wired probe.

## Software now prepared

- `Sonar/src/water_temperature_calibration.h` converts measured ADC codes through a two-to-five-point monotonic calibration table. It rejects missing/invalid calibration, ADC rails, and samples outside the calibrated range; it makes no assumption that the Lucky element is a transistor, thermistor, or linear device.
- `Sonar/src/esp32_water_temperature_adc.*` is a compile-gated GPIO35 reader scaffold. It averages eight samples once per second and returns calibrated samples only. It cannot start while the signed pin-audit or Sonar hardware flag is false.
- Synthetic host cases cover endpoints, interpolation, range rejection, and invalid non-monotonic calibration. They do not represent measured Lucky transducer data.
- The existing Sonar→Boat frame transports signed centi-degrees and a sample number at 115200-8N1. That interface is not driven by an ADC reader yet.

## Required before live measurement

1. Record the exact transducer SKU and label, then obtain a manufacturer wiring diagram or identify each conductor without applying ESP32 voltage to an unknown lead.
2. Determine whether the temperature element is a transistor junction, thermistor, or another device. For a transistor-junction sensor, record the transistor type and its required, current-limited bias arrangement; a voltage-to-temperature formula cannot be assumed without those details.
3. Verify the signal range and ground reference with suitable measurement equipment. Keep the ESP32 ADC input inside its documented range and add conditioning/protection as required.
4. Calibrate against a reference thermometer at multiple stable water temperatures, recording raw ADC codes, measured voltage, reference temperature, and calibration coefficients.
5. After the actual sensor has been identified and calibrated, instantiate the reader, add freshness/range checks, publish through the existing centi-degree Sonar UART frame, and only then enable the hardware gate after the pin audit.

## Current safe software boundary

No live sensor driver, analog bias circuit, or Lucky-specific conversion is enabled yet. GPIO35 is a candidate, not an approved wiring assignment. The telemetry path accepts calibrated normalized temperature from the gated reader and remains independent from actuator control. Do not report BMP280 ambient/sensor temperature as water temperature.


# Sonar water-temperature analog interface — R1

**Status:** discovery required; no ADC runtime enabled. Updated 2026-11-30.

## Owner request

Read the Sonar water temperature as an analog value from a transistor and report it through the existing Sonar → Boat → Remote telemetry path.

## What is known

- The candidate is the wired Lucky 718LIC D+T transducer. The official listing advertises water temperature, 200 kHz sonar, a 45-degree beam, and a 7.62 m cable.
- Current firmware already has a normalized signed centi-degree temperature payload and Remote display support.
- The Sonar target is statically disarmed. GPIO34 is only a candidate ADC1 input for the shield's sonar VOUT; it is not assigned to a temperature element.
- Public manufacturer material reviewed for this snapshot does not identify a transistor, thermistor, conductor mapping, bias current/voltage, transfer function, or calibration curve for the wired probe.

## Required before implementing conversion

1. Record the exact transducer SKU and label, then obtain a manufacturer wiring diagram or identify each conductor without applying ESP32 voltage to an unknown lead.
2. Determine whether the temperature element is a transistor junction, thermistor, or another device. For a transistor-junction sensor, record the transistor type and its required, current-limited bias arrangement; a voltage-to-temperature formula cannot be assumed without those details.
3. Verify the signal range and ground reference with suitable measurement equipment. Keep the ESP32 ADC input inside its documented range and add conditioning/protection as required.
4. Calibrate against a reference thermometer at multiple stable water temperatures, recording raw ADC codes, measured voltage, reference temperature, and calibration coefficients.
5. Implement a gated ADC reader and conversion, add bounded freshness/range checks, publish through the existing centi-degree Sonar UART frame, and only then enable the hardware gate after the pin audit.

## Current safe software boundary

No transistor-to-temperature conversion or GPIO assignment is added yet. The current telemetry path can accept normalized temperature from a future driver, and that path remains independent from actuator control. Do not report BMP280 ambient/sensor temperature as water temperature.

#include "esp32_water_temperature_adc.h"

#if FLYTEC_SONAR_TEMP_ADC_DRIVER_COMPILE

#include "sonar_pin_map.h"

#ifndef FLYTEC_SONAR_HARDWARE_ENABLED
#define FLYTEC_SONAR_HARDWARE_ENABLED 0
#endif

// Configure the ADC pin only after signed pin/hardware gates and calibration validation pass.
bool Esp32WaterTemperatureAdc::begin(
    const sonar_temperature::Calibration &calibration,
    bool commissioningApproved) {
  end();
  if (!commissioningApproved || !sonar_pins::WATER_TEMP_ADC_AUDIT_SIGNED ||
      FLYTEC_SONAR_HARDWARE_ENABLED != 1 ||
      !sonar_temperature::validCalibration(calibration))
    return false;

  calibration_ = calibration;
  analogReadResolution(12U);
  analogSetPinAttenuation(sonar_pins::WATER_TEMP_ADC, ADC_11db);
  pinMode(sonar_pins::WATER_TEMP_ADC, INPUT);
  ready_ = true;
  return true;
}

// Revoke ADC readiness and clear calibration/sample cadence before reuse.
void Esp32WaterTemperatureAdc::end() {
  ready_ = false;
  haveSampleTime_ = false;
  nextSequence_ = 0U;
  calibration_ = {};
}

// Sample/average the analog probe on cadence, then publish only calibrated bounded readings.
WaterTemperaturePollStatus Esp32WaterTemperatureAdc::poll(
    uint32_t nowMs, WaterTemperatureSample &sample) {
  sample = {};
  if (!ready_) return WaterTemperaturePollStatus::NOT_READY;
  if (haveSampleTime_ && static_cast<uint32_t>(nowMs - lastSampleAtMs_) <
                             SAMPLE_INTERVAL_MS)
    return WaterTemperaturePollStatus::WAITING;

  uint32_t total = 0U;
  for (uint8_t i = 0U; i < AVERAGE_COUNT; ++i) {
    const int raw = analogRead(sonar_pins::WATER_TEMP_ADC);
    if (raw <= 0 || raw >= sonar_temperature::ADC_RAW_MAX) {
      haveSampleTime_ = true;
      lastSampleAtMs_ = nowMs;
      return WaterTemperaturePollStatus::INVALID_SENSOR;
    }
    total += static_cast<uint16_t>(raw);
  }

  const uint16_t averagedRaw = static_cast<uint16_t>(
      (total + (AVERAGE_COUNT / 2U)) / AVERAGE_COUNT);
  int16_t converted = 0;
  if (sonar_temperature::convert(calibration_, averagedRaw, converted) !=
      sonar_temperature::Status::OK) {
    haveSampleTime_ = true;
    lastSampleAtMs_ = nowMs;
    return WaterTemperaturePollStatus::INVALID_SENSOR;
  }

  lastSampleAtMs_ = nowMs;
  haveSampleTime_ = true;
  sample.temperatureCentiC = converted;
  sample.sequence = nextSequence_++;
  sample.sampledAtMs = nowMs;
  return WaterTemperaturePollStatus::SAMPLE_READY;
}

#endif // FLYTEC_SONAR_TEMP_ADC_DRIVER_COMPILE


#pragma once

#ifndef FLYTEC_SONAR_TEMP_ADC_DRIVER_COMPILE
#define FLYTEC_SONAR_TEMP_ADC_DRIVER_COMPILE 0
#endif

#if FLYTEC_SONAR_TEMP_ADC_DRIVER_COMPILE

#include <Arduino.h>
#include "water_temperature_calibration.h"

struct WaterTemperatureSample {
  int16_t temperatureCentiC = 0;
  uint8_t sequence = 0U;
  uint32_t sampledAtMs = 0U;
};

enum class WaterTemperaturePollStatus : uint8_t {
  NOT_READY,
  WAITING,
  SAMPLE_READY,
  INVALID_SENSOR,
};

// Candidate ADC1 reader. It is compile-gated and remains impossible to start
// until the sensor pin/voltage audit, hardware flag, runtime approval, and
// measured calibration all agree. It adds no sensor bias voltage.
class Esp32WaterTemperatureAdc {
 public:
  Esp32WaterTemperatureAdc() = default;
  Esp32WaterTemperatureAdc(const Esp32WaterTemperatureAdc &) = delete;
  Esp32WaterTemperatureAdc &operator=(const Esp32WaterTemperatureAdc &) = delete;

  // Configure GPIO35 ADC1 only after the hardware gate, pin audit, owner
  // approval and measured calibration are all valid. Failed setup stays off.
  bool begin(const sonar_temperature::Calibration &calibration,
             bool commissioningApproved);
  // Forget calibration and sample cadence; the next begin() must revalidate them.
  void end();
  // Produce at most one averaged, calibrated sample per interval; reject open,
  // short, out-of-range and not-yet-due readings without fabricating a value.
  WaterTemperaturePollStatus poll(uint32_t nowMs,
                                  WaterTemperatureSample &sample);
  // Report whether all begin() gates passed and ADC reads may be attempted.
  bool ready() const { return ready_; }

 private:
  static constexpr uint8_t AVERAGE_COUNT = 8U;
  static constexpr uint32_t SAMPLE_INTERVAL_MS = 1000U;

  sonar_temperature::Calibration calibration_{};
  uint32_t lastSampleAtMs_ = 0U;
  uint8_t nextSequence_ = 0U;
  bool haveSampleTime_ = false;
  bool ready_ = false;
};

#endif // FLYTEC_SONAR_TEMP_ADC_DRIVER_COMPILE


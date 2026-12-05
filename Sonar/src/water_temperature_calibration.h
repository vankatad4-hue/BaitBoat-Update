#pragma once

#include <stddef.h>
#include <stdint.h>

// Calibrated raw-ADC to water-temperature conversion. This helper has no GPIO,
// sensor bias, ADC, UART, or default calibration; field readings are rejected
// until measured calibration points are supplied for the actual transducer.
namespace sonar_temperature {

constexpr uint8_t MAX_CALIBRATION_POINTS = 5U;
constexpr uint16_t ADC_RAW_MAX = 4095U;
constexpr int16_t MIN_WATER_TEMPERATURE_CENTI_C = -500;
constexpr int16_t MAX_WATER_TEMPERATURE_CENTI_C = 5000;

struct CalibrationPoint {
  uint16_t adcRaw;
  int16_t temperatureCentiC;
};

struct Calibration {
  CalibrationPoint points[MAX_CALIBRATION_POINTS]{};
  uint8_t count = 0U;
};

enum class Status : uint8_t {
  OK,
  INVALID_CALIBRATION,
  INVALID_ADC_SAMPLE,
  OUTSIDE_CALIBRATED_RANGE,
};

// Validate a strictly ordered ADC table with at least two points and a single
// monotonic temperature direction. This rejects duplicate, out-of-range, and
// non-monotonic points before interpolation can produce a sensor value.
inline bool validCalibration(const Calibration &calibration) {
  if (calibration.count < 2U || calibration.count > MAX_CALIBRATION_POINTS)
    return false;

  int8_t temperatureDirection = 0;
  for (uint8_t i = 0U; i < calibration.count; ++i) {
    const CalibrationPoint &point = calibration.points[i];
    if (point.adcRaw == 0U || point.adcRaw >= ADC_RAW_MAX ||
        point.temperatureCentiC < MIN_WATER_TEMPERATURE_CENTI_C ||
        point.temperatureCentiC > MAX_WATER_TEMPERATURE_CENTI_C)
      return false;
    if (i == 0U) continue;

    const CalibrationPoint &previous = calibration.points[i - 1U];
    if (point.adcRaw <= previous.adcRaw ||
        point.temperatureCentiC == previous.temperatureCentiC)
      return false;
    const int8_t direction = point.temperatureCentiC > previous.temperatureCentiC ? 1 : -1;
    if (temperatureDirection != 0 && direction != temperatureDirection)
      return false;
    temperatureDirection = direction;
  }
  return true;
}

// Interpolate only between measured points; no extrapolation invents a valid
// temperature for an open, shorted, or out-of-calibration sensor.
inline Status convert(const Calibration &calibration, uint16_t adcRaw,
                      int16_t &temperatureCentiC) {
  if (!validCalibration(calibration)) return Status::INVALID_CALIBRATION;
  if (adcRaw == 0U || adcRaw > ADC_RAW_MAX) return Status::INVALID_ADC_SAMPLE;
  if (adcRaw < calibration.points[0].adcRaw ||
      adcRaw > calibration.points[calibration.count - 1U].adcRaw)
    return Status::OUTSIDE_CALIBRATED_RANGE;

  for (uint8_t i = 1U; i < calibration.count; ++i) {
    const CalibrationPoint &upper = calibration.points[i];
    if (adcRaw > upper.adcRaw) continue;
    const CalibrationPoint &lower = calibration.points[i - 1U];
    const int64_t adcSpan = static_cast<int64_t>(upper.adcRaw - lower.adcRaw);
    const int64_t tempSpan = static_cast<int64_t>(upper.temperatureCentiC) -
                             lower.temperatureCentiC;
    const int64_t numerator = static_cast<int64_t>(adcRaw - lower.adcRaw) * tempSpan;
    const int64_t roundedOffset = numerator >= 0
        ? (numerator + adcSpan / 2) / adcSpan
        : (numerator - adcSpan / 2) / adcSpan;
    const int64_t result = static_cast<int64_t>(lower.temperatureCentiC) + roundedOffset;
    if (result < MIN_WATER_TEMPERATURE_CENTI_C ||
        result > MAX_WATER_TEMPERATURE_CENTI_C)
      return Status::OUTSIDE_CALIBRATED_RANGE;
    temperatureCentiC = static_cast<int16_t>(result);
    return Status::OK;
  }
  return Status::INVALID_CALIBRATION;
}

} // namespace sonar_temperature


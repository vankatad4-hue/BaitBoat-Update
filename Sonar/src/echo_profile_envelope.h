#pragma once

#include <stddef.h>
#include <stdint.h>
#include "adc_capture_buffer.h"

namespace sonar_profile {

constexpr uint8_t BIN_COUNT = 128U;

enum class EnvelopeStatus : uint8_t {
  OK,
  INVALID_CAPTURE,
  INVALID_CALIBRATION,
};

// Convert a complete raw ADC capture into the 128-byte UART display profile.
// Each output bin is the strongest sample in its contiguous range window.
// Baseline and scale are explicit inputs because the analog front end has not
// yet been measured; no factory/default calibration is assumed here.
inline EnvelopeStatus buildEnvelope(
    const sonar_capture::AdcCaptureBuffer &capture, uint16_t baselineAdc,
    uint16_t adcCountsPerOutputUnit, uint8_t output[BIN_COUNT]) {
  if (!output || baselineAdc > sonar_capture::ADC_RAW_MAX ||
      adcCountsPerOutputUnit == 0U) {
    return EnvelopeStatus::INVALID_CALIBRATION;
  }

  const sonar_capture::CaptureSummary summary = capture.summary();
  if (!summary.complete || summary.overflow || summary.invalidSample ||
      summary.driverFailure ||
      summary.sampleCount != sonar_capture::SAMPLE_CAPACITY) {
    return EnvelopeStatus::INVALID_CAPTURE;
  }

  const uint16_t *samples = capture.samples();
  for (uint16_t bin = 0U; bin < BIN_COUNT; ++bin) {
    // Keep sample indexing in size_t so host builds do not narrow the
    // platform-width capture count before calculating each bin boundary.
    const size_t first =
        (static_cast<size_t>(bin) * summary.sampleCount) / BIN_COUNT;
    const size_t end =
        (static_cast<size_t>(bin + 1U) * summary.sampleCount) / BIN_COUNT;
    uint16_t peak = 0U;
    for (size_t index = first; index < end; ++index) {
      if (samples[index] > sonar_capture::ADC_RAW_MAX)
        return EnvelopeStatus::INVALID_CAPTURE;
      if (samples[index] > peak) peak = samples[index];
    }

    const uint16_t aboveBaseline = peak > baselineAdc
        ? static_cast<uint16_t>(peak - baselineAdc) : 0U;
    const uint32_t scaled =
        (static_cast<uint32_t>(aboveBaseline) + adcCountsPerOutputUnit / 2U) /
        adcCountsPerOutputUnit;
    output[bin] = static_cast<uint8_t>(scaled > 255U ? 255U : scaled);
  }
  return EnvelopeStatus::OK;
}

} // namespace sonar_profile

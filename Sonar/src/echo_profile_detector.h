#pragma once

#include <stdint.h>
#include "adc_capture_buffer.h"

// Pure software classifier for a completed VOUT envelope capture. It has no
// peripheral access and deliberately has no default threshold/calibration.
struct EchoDetectorConfig {
  uint16_t transmitSampleIndex;  // Measured sample coordinate of acoustic burst start.
  uint16_t blankingSamples;      // Ignore this many samples after the burst origin.
  uint16_t thresholdAdcRaw;      // Calibrated VOUT ADC code, not TUSS OUT4 register data.
  uint8_t consecutiveSamples;    // Require a short run to reject single-sample spikes.
  uint32_t sampleIntervalNs;     // Measured conversion interval, not the requested ADC rate.
  uint32_t soundSpeedMmPerSecond;
};

enum class EchoDetectionStatus : uint8_t {
  FOUND,
  NO_ECHO,
  INVALID_CONFIG,
  INVALID_CAPTURE,
  DEPTH_OUT_OF_RANGE,
};

struct EchoDetectionResult {
  EchoDetectionStatus status;
  uint16_t sampleIndex;
  uint16_t depthCm;
  uint16_t peakAdcRaw;
};

class EchoProfileDetector {
 public:
  // Classify a complete fixed-size capture using caller-supplied, measured
  // timing and calibration. The scan starts after the transmit sample and
  // blanking interval, then accepts the first run of consecutive samples at
  // or above threshold; the run's peak is included in the result. Depth is a
  // rounded time-of-flight estimate from the transmit sample coordinate and
  // configured sound speed, limited to 50 cm..100 m. Invalid or incomplete
  // captures/configuration are rejected, and this calculation does not replace
  // real transducer, front-end, sound-speed, or tank/water calibration.
  EchoDetectionResult detect(const sonar_capture::AdcCaptureBuffer &capture,
                             const EchoDetectorConfig &config) const;
};

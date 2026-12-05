#pragma once

#ifndef FLYTEC_SONAR_UART_DRIVER_COMPILE
#define FLYTEC_SONAR_UART_DRIVER_COMPILE 0
#endif

#if FLYTEC_SONAR_UART_DRIVER_COMPILE

#include <Arduino.h>
#include "echo_profile_detector.h"
#include "echo_profile_envelope.h"
#include "sonar_data_protocol.h"

// Status for the compact depth-only link from sonar coprocessor to Boat.
enum class SonarDbtTransmitStatus : uint8_t {
  SENT,
  NOT_READY,
  NO_VALID_DEPTH,
  FORMAT_ERROR,
  UART_WRITE_ERROR,
};

// Result of processing one complete ADC capture. A true profile flag means
// only that the UART accepted the framed bytes; it is not a Boat receipt.
struct SonarCapturePublishResult {
  EchoDetectionResult detection;
  SonarDbtTransmitStatus depthTransmitStatus;
  bool profileFrameWritten;
};

// Gated 115200-8N1 UART output. DBT depth still accepts only a FOUND detector
// result so invalid captures and no-echo results cannot become stale depths.
class Esp32DbtUartTransmitter {
 public:
  Esp32DbtUartTransmitter() = default;
  Esp32DbtUartTransmitter(const Esp32DbtUartTransmitter &) = delete;
  Esp32DbtUartTransmitter &operator=(const Esp32DbtUartTransmitter &) = delete;

  // Start UART1 only after the hardware enable, pin audit, and approval gates pass.
  bool begin(bool commissioningApproved);

  // Stop the UART after raising no other GPIO or transducer controls.
  void end();

  // Send one checksummed DBT sentence only for a validated detector result.
  SonarDbtTransmitStatus sendDetectedDepth(const EchoDetectionResult &result);

  // Send a complete 128-bin processed echo profile for Remote rendering.
  bool sendEchoProfile(uint8_t profileId, const uint8_t bins[128]);

  // Reduce a valid capture with measured front-end calibration, then send it.
  // The caller must not provide guessed baseline/scale values.
  bool sendCapturedEchoProfile(uint8_t profileId,
      const sonar_capture::AdcCaptureBuffer &capture, uint16_t baselineAdc,
      uint16_t adcCountsPerOutputUnit);

  // Process a full capture using caller-measured timing, threshold, sound
  // speed, baseline and envelope scale. A valid profile can still be sent
  // when the depth threshold finds no echo; stale/invalid captures are rejected.
  SonarCapturePublishResult publishCapture(uint8_t profileId,
      const sonar_capture::AdcCaptureBuffer &capture,
      const EchoDetectorConfig &detectorConfig, uint16_t baselineAdc,
      uint16_t adcCountsPerOutputUnit);

  // Send signed centi-degrees Celsius and the sensor sample counter.
  bool sendWaterTemperature(int16_t temperatureCentiC, uint8_t sample);

  // Report whether UART1 was configured after all independent hardware gates passed.
  bool ready() const { return ready_; }

 private:
  static constexpr uint32_t BAUD_RATE = sonar_data_v1::LINK_BAUD_RATE;
  // Encode and write one bounded sonar data frame; false means no complete
  // frame was accepted by UART, not that Boat received or applied the data.
  bool sendDataFrame(uint8_t type, uint8_t sequence, const uint8_t *payload,
                     uint8_t length);
  bool ready_ = false;
};

#endif // FLYTEC_SONAR_UART_DRIVER_COMPILE

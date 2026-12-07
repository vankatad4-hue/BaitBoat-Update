#include "esp32_dbt_uart_transmitter.h"

#if FLYTEC_SONAR_UART_DRIVER_COMPILE

#include <string.h>
#include "dbt_sentence.h"
#include "sonar_pin_map.h"

#ifndef FLYTEC_SONAR_HARDWARE_ENABLED
#define FLYTEC_SONAR_HARDWARE_ENABLED 0
#endif

// Configure the UART TX pin only after both source and hardware commissioning gates are signed.
bool Esp32DbtUartTransmitter::begin(bool commissioningApproved) {
  end();

  // Candidate TX stays untouched until code and board-level reviews are signed.
  if (!commissioningApproved || !sonar_pins::BOAT_UART_TX_AUDIT_SIGNED ||
      FLYTEC_SONAR_HARDWARE_ENABLED != 1) {
    return false;
  }

  Serial1.begin(BAUD_RATE, SERIAL_8N1, -1, sonar_pins::BOAT_UART_TX);
  ready_ = true;
  return true;
}

// End the UART and revoke readiness when the transmitter had been started.
void Esp32DbtUartTransmitter::end() {
  if (!ready_) return;
  Serial1.end();
  ready_ = false;
}

// Format a valid detected depth as a DBT sentence and report the UART write outcome.
SonarDbtTransmitStatus Esp32DbtUartTransmitter::sendDetectedDepth(
    const EchoDetectionResult &result) {
  if (!ready_) return SonarDbtTransmitStatus::NOT_READY;
  if (result.status != EchoDetectionStatus::FOUND)
    return SonarDbtTransmitStatus::NO_VALID_DEPTH;

  char sentence[64]{};
  if (!openEchoFormatDbt(result.depthCm, sentence, sizeof(sentence)))
    return SonarDbtTransmitStatus::FORMAT_ERROR;

  const size_t length = strlen(sentence);
  const size_t written = Serial1.write(
      reinterpret_cast<const uint8_t *>(sentence), length);
  Serial1.flush(); // Finish this bounded sentence before another sonar cycle.
  return written == length ? SonarDbtTransmitStatus::SENT
                           : SonarDbtTransmitStatus::UART_WRITE_ERROR;
}

// Send one complete 128-bin echo envelope with a nonzero profile identifier.
bool Esp32DbtUartTransmitter::sendEchoProfile(uint8_t profileId,
                                               const uint8_t bins[128]) {
  // Boat reserves profile ID zero to mean "no outstanding profile" in its
  // authenticated heartbeat receipt, so reject it at the Sonar source too.
  if (profileId == 0U || !bins) return false;
  return sendDataFrame(sonar_data_v1::ECHO_PROFILE, profileId, bins, 128U);
}

// Build a normalized echo envelope from a completed ADC capture and send it as a profile frame.
bool Esp32DbtUartTransmitter::sendCapturedEchoProfile(
    uint8_t profileId, const sonar_capture::AdcCaptureBuffer &capture,
    uint16_t baselineAdc, uint16_t adcCountsPerOutputUnit) {
  if (!ready_) return false;
  uint8_t bins[sonar_profile::BIN_COUNT]{};
  if (sonar_profile::buildEnvelope(capture, baselineAdc,
          adcCountsPerOutputUnit, bins) != sonar_profile::EnvelopeStatus::OK)
    return false;
  return sendEchoProfile(profileId, bins);
}

// Detect depth and publish the measured envelope from one completed capture.
SonarCapturePublishResult Esp32DbtUartTransmitter::publishCapture(
    uint8_t profileId, const sonar_capture::AdcCaptureBuffer &capture,
    const EchoDetectorConfig &detectorConfig, uint16_t baselineAdc,
    uint16_t adcCountsPerOutputUnit) {
  SonarCapturePublishResult result{
      {EchoDetectionStatus::INVALID_CAPTURE, 0U, 0U, 0U},
      ready_ ? SonarDbtTransmitStatus::NO_VALID_DEPTH
             : SonarDbtTransmitStatus::NOT_READY,
      false};
  if (!ready_) return result;

  EchoProfileDetector detector;
  result.detection = detector.detect(capture, detectorConfig);
  if (result.detection.status == EchoDetectionStatus::FOUND)
    result.depthTransmitStatus = sendDetectedDepth(result.detection);

  // Keep the amplitude profile useful even when the stricter depth threshold
  // reports no echo; the Boat/Remote can display the measured envelope.
  if (profileId != 0U)
    result.profileFrameWritten = sendCapturedEchoProfile(profileId, capture,
        baselineAdc, adcCountsPerOutputUnit);
  return result;
}

// Encode and transmit one signed centi-Celsius reading with its sample sequence.
bool Esp32DbtUartTransmitter::sendWaterTemperature(int16_t temperatureCentiC,
                                                    uint8_t sample) {
  if (!sonar_data_v1::validWaterTemperatureCentiC(temperatureCentiC))
    return false;
  const uint16_t encoded = static_cast<uint16_t>(temperatureCentiC);
  const uint8_t payload[3] = {static_cast<uint8_t>(encoded >> 8U),
                              static_cast<uint8_t>(encoded), sample};
  return sendDataFrame(sonar_data_v1::WATER_TEMPERATURE, sample, payload, 3U);
}

// Encode one bounded sonar data frame and write it atomically to the configured UART.
bool Esp32DbtUartTransmitter::sendDataFrame(uint8_t type, uint8_t sequence,
                                            const uint8_t *payload,
                                            uint8_t length) {
  if (!ready_) return false;
  uint8_t bytes[sonar_data_v1::MAX_FRAME]{};
  uint8_t written = 0U;
  if (!sonar_data_v1::encode(type, sequence, payload, length, bytes,
                             sizeof(bytes), written)) return false;
  return Serial1.write(bytes, written) == written;
}

#endif // FLYTEC_SONAR_UART_DRIVER_COMPILE

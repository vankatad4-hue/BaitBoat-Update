#include <array>
#include <cassert>
#include <cstdint>
#include "adc_capture_buffer.h"
#include "dbt_sentence.h"
#include "echo_profile_detector.h"
#include "echo_profile_envelope.h"
#include "open_echo_dbt.h"
#include "sonar_pin_map.h"
#include "sonar_data_protocol.h"
#include "sonar_power_protocol.h"
#include "water_temperature_calibration.h"

int main() {
  // Boat and Sonar must use one framing rate for depth, power, profile, and
  // temperature traffic on the shared coprocessor UART.
  static_assert(sonar_data_v1::LINK_BAUD_RATE == 115200UL,
                "Update UART timing and both endpoint configurations together");
  // Keep the written GPIO/UART allocation synchronized with the build target.
  static_assert(sonar_pins::IO1 == 25 && sonar_pins::IO2 == 26 &&
                    sonar_pins::OUT3 == 27 && sonar_pins::OUT4 == 32,
                "Shield GPIO assignments changed; update the hardware crosswalk");
  static_assert(sonar_pins::TUSS_CS == 21 && sonar_pins::SPI_SCK == 18 &&
                    sonar_pins::SPI_MISO == 19 && sonar_pins::SPI_MOSI == 23,
                "TUSS4470 SPI allocation changed; update the bus crosswalk");
  static_assert(sonar_pins::VOUT_ADC == 34 && sonar_pins::BOAT_UART_TX == 22,
                "ADC/UART allocation changed; update the endpoint crosswalk");
  static_assert(sonar_pins::WATER_TEMP_ADC == 35,
                "Temperature ADC candidate changed; update the hardware crosswalk");

  // The actual temperature element has no published transfer curve. Exercise
  // the calibrated interpolation helper with synthetic points only; firmware
  // has no default values and cannot claim these are Lucky sensor readings.
  sonar_temperature::Calibration temperatureCalibration{};
  temperatureCalibration.count = 3U;
  temperatureCalibration.points[0] = {500U, 0};
  temperatureCalibration.points[1] = {1500U, 2000};
  temperatureCalibration.points[2] = {2500U, 4000};
  int16_t temperatureCentiC = 0;
  assert(sonar_temperature::convert(temperatureCalibration, 500U,
             temperatureCentiC) == sonar_temperature::Status::OK);
  assert(temperatureCentiC == 0);
  assert(sonar_temperature::convert(temperatureCalibration, 2000U,
             temperatureCentiC) == sonar_temperature::Status::OK);
  assert(temperatureCentiC == 3000);
  assert(sonar_data_v1::validWaterTemperatureCentiC(-500));
  assert(sonar_data_v1::validWaterTemperatureCentiC(0));
  assert(sonar_data_v1::validWaterTemperatureCentiC(5000));
  assert(!sonar_data_v1::validWaterTemperatureCentiC(-501));
  assert(!sonar_data_v1::validWaterTemperatureCentiC(5001));
  assert(sonar_temperature::convert(temperatureCalibration, 400U,
             temperatureCentiC) == sonar_temperature::Status::OUTSIDE_CALIBRATED_RANGE);
  temperatureCalibration.points[2].temperatureCentiC = 1000;
  assert(sonar_temperature::convert(temperatureCalibration, 2000U,
             temperatureCentiC) == sonar_temperature::Status::INVALID_CALIBRATION);

  // A full DMA-equivalent sample block is required before depth detection.
  std::array<uint16_t, sonar_capture::SAMPLE_CAPACITY> samples{};
  samples[1300] = 2400U;
  samples[1301] = 2500U;
  samples[1302] = 2300U;

  sonar_capture::AdcCaptureBuffer capture;
  capture.begin(0xFFFFFF00U);
  assert(capture.append(samples.data(), samples.size()));
  assert(capture.finish(0x00000100U)); // Elapsed time must survive uint32 wrap.
  assert(capture.summary().durationUs == 512U);

  const EchoDetectorConfig config{0U, 40U, 2000U, 3U, 13200U, 1500000U};
  const EchoProfileDetector detector;
  const auto found = detector.detect(capture, config);
  assert(found.status == EchoDetectionStatus::FOUND);
  assert(found.sampleIndex == 1300U);
  assert(found.depthCm == 1287U);
  assert(found.peakAdcRaw == 2500U);

  // The display envelope uses calibrated baseline/scale inputs and preserves
  // the strongest return in each contiguous range window. These values are
  // synthetic until VOUT is measured on the commissioned shield.
  std::array<uint8_t, sonar_profile::BIN_COUNT> envelope{};
  assert(sonar_profile::buildEnvelope(capture, 1000U, 16U,
      envelope.data()) == sonar_profile::EnvelopeStatus::OK);
  const uint16_t peakBin = static_cast<uint16_t>(
      (1300U * sonar_profile::BIN_COUNT) / sonar_capture::SAMPLE_CAPACITY);
  assert(envelope[peakBin] == 94U); // (2500 - 1000) / 16, rounded.
  assert(envelope[0] == 0U && envelope[127] == 0U);
  assert(sonar_profile::buildEnvelope(capture, 1000U, 0U,
      envelope.data()) == sonar_profile::EnvelopeStatus::INVALID_CALIBRATION);

  std::array<uint16_t, sonar_capture::SAMPLE_CAPACITY> saturatedSamples{};
  saturatedSamples[sonar_capture::SAMPLE_CAPACITY - 1U] =
      sonar_capture::ADC_RAW_MAX;
  sonar_capture::AdcCaptureBuffer saturatedCapture;
  saturatedCapture.begin(0U);
  assert(saturatedCapture.append(saturatedSamples.data(), saturatedSamples.size()));
  assert(saturatedCapture.finish(1U));
  assert(sonar_profile::buildEnvelope(saturatedCapture, 0U, 1U,
      envelope.data()) == sonar_profile::EnvelopeStatus::OK);
  assert(envelope[127] == 255U);

  // A single high sample must not qualify as a stable echo crossing.
  samples[1301] = 0U;
  sonar_capture::AdcCaptureBuffer noisy;
  noisy.begin(10U);
  assert(noisy.append(samples.data(), samples.size()));
  assert(noisy.finish(20U));
  assert(detector.detect(noisy, config).status == EchoDetectionStatus::NO_ECHO);

  // Incomplete and malformed captures fail closed and never yield a depth.
  sonar_capture::AdcCaptureBuffer incomplete;
  incomplete.begin(0U);
  assert(incomplete.append(samples.data(), samples.size() - 1U));
  assert(!incomplete.finish(1U));
  assert(detector.detect(incomplete, config).status ==
         EchoDetectionStatus::INVALID_CAPTURE);
  assert(sonar_profile::buildEnvelope(incomplete, 1000U, 16U,
      envelope.data()) == sonar_profile::EnvelopeStatus::INVALID_CAPTURE);

  std::array<uint16_t, sonar_capture::SAMPLE_CAPACITY + 1U> tooMany{};
  sonar_capture::AdcCaptureBuffer overflow;
  overflow.begin(0U);
  assert(!overflow.append(tooMany.data(), tooMany.size()));
  assert(overflow.summary().overflow);

  samples[1301] = 2500U;
  samples[1302] = 5000U;
  sonar_capture::AdcCaptureBuffer invalid;
  invalid.begin(0U);
  assert(!invalid.append(samples.data(), samples.size()));
  assert(invalid.summary().invalidSample);

  // Validate the encoded DBT sentence through Boat's real parser. It shares
  // the 115200-8N1 UART with the binary profile and power frames.
  char sentence[80]{};
  assert(openEchoFormatDbt(1287U, sentence, sizeof(sentence)));
  OpenEchoDbtDecoder decoder;
  uint16_t decodedCm = 0U;
  bool decoded = false;
  uint32_t now = 0U;
  for (const char byte : sentence) {
    if (byte == '\0') break;
    decoded = decoder.feed(byte, now++, decodedCm) || decoded;
  }
  assert(decoded);
  assert(decodedCm == 1287U);

  // Tampered UART data must fail the NMEA checksum and produce no depth.
  sentence[10] = sentence[10] == '9' ? '8' : '9';
  decoder.reset();
  decoded = false;
  for (const char byte : sentence) {
    if (byte == '\0') break;
    decoded = decoder.feed(byte, now++, decodedCm) || decoded;
  }
  assert(!decoded);

  // Full 128-bin echo frames survive encode/decode with sequence and samples.
  uint8_t bins[128]{};
  for (uint8_t i = 0U; i < 128U; ++i) bins[i] = static_cast<uint8_t>(i * 3U);
  uint8_t frameBytes[sonar_data_v1::MAX_FRAME]{};
  uint8_t frameLength = 0U;
  assert(sonar_data_v1::encode(sonar_data_v1::ECHO_PROFILE, 42U, bins,
                               sizeof(bins), frameBytes, sizeof(frameBytes),
                               frameLength));
  assert(frameLength == 136U);
  sonar_data_v1::Parser dataParser;
  sonar_data_v1::Frame dataFrame{};
  bool frameReady = false;
  for (uint8_t i = 0U; i < frameLength; ++i)
    frameReady = dataParser.feed(frameBytes[i], dataFrame) || frameReady;
  assert(frameReady && dataFrame.type == sonar_data_v1::ECHO_PROFILE);
  assert(dataFrame.sequence == 42U && dataFrame.length == sizeof(bins));
  for (uint8_t i = 0U; i < 128U; ++i) assert(dataFrame.payload[i] == bins[i]);

  // Sleep/wake control uses a distinct fixed-size frame on the shared UART.
  // Test framing only; GPIO pulse and deep-sleep behavior require the audited
  // Boat/Sonar wiring and remain compile-disabled in production profiles.
  uint8_t powerBytes[sonar_power_v1::FRAME_SIZE]{};
  assert(sonar_power_v1::encode(sonar_power_v1::REQUEST, sonar_power_v1::OFF,
      0x1234U, powerBytes));
  sonar_power_v1::Parser powerParser;
  sonar_power_v1::Frame powerFrame{};
  bool powerReady = false;
  for (uint8_t i = 0U; i < sizeof(powerBytes); ++i)
    powerReady = powerParser.feed(powerBytes[i], powerFrame) || powerReady;
  assert(powerReady && powerFrame.type == sonar_power_v1::REQUEST &&
         powerFrame.state == sonar_power_v1::OFF && powerFrame.commandId == 0x1234U);

  assert(sonar_power_v1::encode(sonar_power_v1::ACK, sonar_power_v1::ON,
      0x4321U, powerBytes));
  powerParser.reset();
  powerReady = false;
  for (uint8_t i = 0U; i < sizeof(powerBytes); ++i)
    powerReady = powerParser.feed(powerBytes[i], powerFrame) || powerReady;
  assert(powerReady && powerFrame.type == sonar_power_v1::ACK &&
         powerFrame.state == sonar_power_v1::ON && powerFrame.commandId == 0x4321U);

  powerBytes[sonar_power_v1::FRAME_SIZE - 1U] ^= 0x01U;
  powerParser.reset();
  powerReady = false;
  for (uint8_t i = 0U; i < sizeof(powerBytes); ++i)
    powerReady = powerParser.feed(powerBytes[i], powerFrame) || powerReady;
  assert(!powerReady && !powerParser.pending());

  // A repeated magic byte must resync instead of consuming the next frame.
  powerParser.reset();
  assert(!powerParser.feed(sonar_power_v1::MAGIC0, powerFrame));
  assert(!powerParser.feed(sonar_power_v1::MAGIC0, powerFrame));
  assert(powerParser.pending()); // the second 0xA5 is retained as a new prefix
  assert(sonar_power_v1::encode(sonar_power_v1::REQUEST, sonar_power_v1::ON,
      0x0001U, powerBytes));
  powerReady = false;
  for (uint8_t i = 1U; i < sizeof(powerBytes); ++i)
    powerReady = powerParser.feed(powerBytes[i], powerFrame) || powerReady;
  assert(powerReady && powerFrame.commandId == 1U &&
         powerFrame.type == sonar_power_v1::REQUEST && powerFrame.state == sonar_power_v1::ON);

  // Temperature uses signed centi-degrees and a separate sample counter.
  const uint8_t temperaturePayload[3] = {0xFCU, 0x18U, 9U}; // -10.00 C
  assert(sonar_data_v1::encode(sonar_data_v1::WATER_TEMPERATURE, 9U,
                               temperaturePayload, sizeof(temperaturePayload),
                               frameBytes, sizeof(frameBytes), frameLength));
  dataParser.reset();
  frameReady = false;
  for (uint8_t i = 0U; i < frameLength; ++i)
    frameReady = dataParser.feed(frameBytes[i], dataFrame) || frameReady;
  assert(frameReady && dataFrame.type == sonar_data_v1::WATER_TEMPERATURE);
  assert(dataFrame.length == 3U && dataFrame.payload[0] == 0xFCU &&
         dataFrame.payload[1] == 0x18U && dataFrame.payload[2] == 9U);

  // CRC corruption drops the complete frame and leaves the parser reusable.
  frameBytes[frameLength - 1U] ^= 0x01U;
  dataParser.reset();
  frameReady = false;
  for (uint8_t i = 0U; i < frameLength; ++i)
    frameReady = dataParser.feed(frameBytes[i], dataFrame) || frameReady;
  assert(!frameReady && !dataParser.pending());
}


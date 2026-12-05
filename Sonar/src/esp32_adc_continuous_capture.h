#pragma once

#ifndef FLYTEC_SONAR_ADC_DRIVER_COMPILE
#define FLYTEC_SONAR_ADC_DRIVER_COMPILE 0
#endif

#if FLYTEC_SONAR_ADC_DRIVER_COMPILE

#include <Arduino.h>
#include <esp_adc/adc_continuous.h>
#include <soc/soc_caps.h>
#include "adc_capture_buffer.h"

// ESP32 classic ADC1/DMA acquisition adapter. It is compiled only in the
// dedicated API-compile environment and cannot start until the VOUT pin audit
// is changed by a separately reviewed hardware commissioning step.
class Esp32AdcContinuousCapture {
 public:
  enum class PollResult : uint8_t {
    IDLE,
    NO_DATA,
    CAPTURING,
    COMPLETE,
    FAILED,
  };

  Esp32AdcContinuousCapture() = default;
  Esp32AdcContinuousCapture(const Esp32AdcContinuousCapture &) = delete;
  Esp32AdcContinuousCapture &operator=(const Esp32AdcContinuousCapture &) = delete;

  // Driver setup is harmless until the VOUT pin audit constant is signed.
  bool begin(bool commissioningApproved);
  // Drain one available DMA frame and report progress, completion or a latched
  // capture failure. This is nonblocking when the ADC pool has no new frame.
  PollResult poll();
  // Stop acquisition and release the ESP-IDF handle; an unfinished capture is
  // marked failed so partial samples cannot be published as a full profile.
  void stop();

  // Provide read-only access to the completed/partial fixed capture for callers
  // that first inspect summary().complete and its failure flags.
  const sonar_capture::AdcCaptureBuffer &capture() const { return capture_; }
  // Return the most recent ESP-IDF setup/read/stop error, or ESP_OK on success.
  esp_err_t lastError() const { return lastError_; }
  // Indicate whether the continuous conversion driver is currently running.
  bool running() const { return running_; }

 private:
  static constexpr uint32_t SAMPLE_RATE_HZ = 75800U; // Candidate: 13.2 us/sample.
  static constexpr uint32_t ADC_POOL_BYTES = 32768U;
  static constexpr uint32_t FRAME_BYTES = 256U;

  // ISR/task callback records pool overflow only; cleanup is deferred to poll().
  static bool onPoolOverflow(adc_continuous_handle_t handle,
                             const adc_continuous_evt_data_t *event,
                             void *context);
  // Mark the capture invalid and unwind any handle created by a partial setup.
  bool setupFailed();
  // Stop and deinitialize the driver, converting cleanup failures into capture failure.
  void releaseDriver();
  // Latch an acquisition error, invalidate the capture, and release driver resources.
  PollResult fail(esp_err_t error);

  adc_continuous_handle_t handle_ = nullptr;
  adc_channel_t channel_{};
  sonar_capture::AdcCaptureBuffer capture_{};
  uint8_t rawFrame_[FRAME_BYTES]{};
  adc_continuous_data_t decoded_[FRAME_BYTES / SOC_ADC_DIGI_RESULT_BYTES]{};
  volatile bool poolOverflow_ = false;
  bool running_ = false;
  esp_err_t lastError_ = ESP_OK;
};

#endif // FLYTEC_SONAR_ADC_DRIVER_COMPILE

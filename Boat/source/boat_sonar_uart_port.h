#pragma once

#include <Arduino.h>
#include "boat_radio_hw_config.h"
#include "tracker_sensor_port.h"
#include "sonar_power_protocol.h"
#include "sonar_data_protocol.h"

// Optional UART0 sonar-coprocessor adapter for framed profile, temperature,
// and power messages; legacy checksum-validated DBT input remains supported.
// It cannot start until its physical pin audit is explicitly signed.
class BoatSonarUartPort {
public:
  // Bind the UART adapter to the Boat sensor snapshot that receives validated data.
  explicit BoatSonarUartPort(TrackerSensorPort &sensors) : sensors_(sensors) {}

  // Configure the sonar UART only when the sensor owner and GPIO audit permit it.
  bool begin(bool sensorOwnerReady);
  // Service bounded UART RX/TX, wake deadlines, acknowledgements and sensor updates.
  void poll(uint32_t now);
  // Start one correlated sonar power request; enabling first pulses the wake line.
  bool requestPower(uint16_t commandId, bool enabled, uint32_t now);
  // Consume the completed power-request result without implying hardware feedback.
  bool takePowerResult(uint16_t &commandId, bool &success);
  // Request the separately gated light service and wake the coprocessor if needed.
  bool requestLights(uint16_t commandId, bool enabled, uint32_t now);
  // Consume the correlated light result; applied state is GPIO-command evidence only.
  bool takeLightResult(uint16_t &commandId, sonar_light_v1::Outcome &result);
  // Cancel outstanding light state when link/session authority is lost.
  void invalidateLights() { lightTx_.invalidate(); }
  // Report whether begin() configured the UART under the signed pin profile.
  bool active() const { return active_; }

private:
  TrackerSensorPort &sensors_;
  bool active_ = false;
  bool powerPending_ = false;
  bool powerFrameSent_ = false;
  bool wakePulseActive_ = false;
  bool powerResultReady_ = false;
  bool requestedEnabled_ = false;
  bool powerResultSuccess_ = false;
  uint16_t powerCommandId_ = 0U, powerResultId_ = 0U;
  uint32_t controlSendAtMs_ = 0U, powerDeadlineMs_ = 0U;
  uint32_t wakePulseEndMs_ = 0U;
  uint8_t powerFrame_[sonar_power_v1::FRAME_SIZE]{};
  sonar_light_v1::ReceiveParser receiveParser_{};
  sonar_light_v1::Transaction lightTx_{};
  bool lightFrameSent_ = false;
  // Drive the shared Boat TX/wake conductor low for the classic ESP32 RTC wake pulse.
  void startWakePulse(uint32_t now);
};

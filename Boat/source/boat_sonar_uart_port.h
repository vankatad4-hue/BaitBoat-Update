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
  explicit BoatSonarUartPort(TrackerSensorPort &sensors) : sensors_(sensors) {}

  bool begin(bool sensorOwnerReady);
  void poll(uint32_t now);
  bool requestPower(uint16_t commandId, bool enabled, uint32_t now);
  bool takePowerResult(uint16_t &commandId, bool &success);
  bool requestLights(uint16_t commandId, bool enabled, uint32_t now);
  bool takeLightResult(uint16_t &commandId, sonar_light_v1::Outcome &result);
  void invalidateLights() { lightTx_.invalidate(); }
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
  void startWakePulse(uint32_t now);
};

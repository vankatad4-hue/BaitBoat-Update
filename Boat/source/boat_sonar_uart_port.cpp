#include "boat_sonar_uart_port.h"

#ifndef BOAT_SONAR_UART_ENABLED
#define BOAT_SONAR_UART_ENABLED 0
#endif
#ifndef BOAT_SONAR_LIGHT_UART_ENABLED
#define BOAT_SONAR_LIGHT_UART_ENABLED 0
#endif
static_assert(BOAT_SONAR_LIGHT_UART_ENABLED == 0,
              "Auxiliary light runtime requires reviewed hardware and RF/session integration");

#if BOAT_SONAR_UART_ENABLED
#if !defined(ARDUINO_USB_CDC_ON_BOOT) || ARDUINO_USB_CDC_ON_BOOT != 1
#error "Sonar UART0 requires native USB CDC for the diagnostic Serial console"
#endif

namespace {
// A 20 ms active-low pulse wakes the RTC GPIO and the ESP32 then cold-boots
// from deep sleep. Send the framed command only after a conservative settle.
constexpr uint32_t kSonarBootSettleMs = 500U;
constexpr uint32_t kSonarWakePulseMs = 20U;
}
#endif

// Reset parser, wake and correlated command state, then configure UART only under signed gates.
bool BoatSonarUartPort::begin(bool sensorOwnerReady) {
  active_ = false;
  wakePulseActive_ = false;
  receiveParser_.reset();
  lightTx_ = {};
  lightFrameSent_ = false;
  powerPending_ = powerFrameSent_ = powerResultReady_ = false;
#if BOAT_SONAR_UART_ENABLED
  // A compile-only profile is not physical pin approval. Refuse to configure
  // UART0 unless both the sensor owner and separate GPIO audit are approved.
  if (!sensorOwnerReady || BOAT_SONAR_UART_PIN_AUDIT_SIGNED != 1) return false;
  Serial0.begin(sonar_data_v1::LINK_BAUD_RATE, SERIAL_8N1, BOAT_SONAR_UART_RX_PIN,
                BOAT_SONAR_UART_TX_PIN);
  active_ = true;
#else
  (void)sensorOwnerReady;
#endif
  return active_;
}

// Service wake timing, command TX/ACK deadlines and bounded mixed binary/DBT sensor reception.
void BoatSonarUartPort::poll(uint32_t now) {
#if BOAT_SONAR_UART_ENABLED
  if (!active_) return;
  if (wakePulseActive_ && static_cast<int32_t>(now - wakePulseEndMs_) >= 0) {
    // Return the shared command/wake wire to UART idle-high, then restore the
    // UART peripheral before the post-boot command delay begins.
    digitalWrite(BOAT_SONAR_UART_TX_PIN, HIGH);
    Serial0.begin(sonar_data_v1::LINK_BAUD_RATE, SERIAL_8N1,
                  BOAT_SONAR_UART_RX_PIN, BOAT_SONAR_UART_TX_PIN);
    wakePulseActive_ = false;
    // Shared post-wake deadline gates both power and auxiliary-light frames.
    controlSendAtMs_ = now + kSonarBootSettleMs;
  }
  if (powerPending_ && !wakePulseActive_ && !powerFrameSent_ &&
      static_cast<int32_t>(now - controlSendAtMs_) >= 0) {
    // Do not wait for an ACK to a frame that the local UART did not accept in
    // full. A short write is indeterminate; report failure and never resend a
    // partial binary request as though it were a valid command.
    const bool frameAccepted =
        Serial0.availableForWrite() >= static_cast<int>(sizeof(powerFrame_)) &&
        Serial0.write(powerFrame_, sizeof(powerFrame_)) == sizeof(powerFrame_);
    Serial0.flush();
    if (frameAccepted) {
      powerFrameSent_ = true;
      powerDeadlineMs_ = now + 1200U;
    } else {
      powerResultId_ = powerCommandId_;
      powerResultSuccess_ = false;
      powerResultReady_ = true;
      powerPending_ = false;
    }
  }
  lightTx_.update(now);
  if (!wakePulseActive_ && !lightFrameSent_ &&
      lightTx_.outcome() == sonar_light_v1::Outcome::WAITING &&
      static_cast<int32_t>(now - controlSendAtMs_) >= 0) {
    uint8_t bytes[sonar_light_v1::FRAME_SIZE]{};
    if (sonar_light_v1::encode(lightTx_.request(), bytes) &&
        Serial0.availableForWrite() >= static_cast<int>(sizeof(bytes)) &&
        Serial0.write(bytes, sizeof(bytes)) == sizeof(bytes)) {
      lightFrameSent_ = lightTx_.markSent(now);
    }
    // A partial/failed transmission is unknown; never retry a partial write.
    else lightTx_.invalidate();
  }
  for (uint8_t budget = 0U; budget < 96U && Serial0.available() > 0; ++budget) {
    const int readByte = Serial0.read();
    if (readByte < 0) continue;
    sonar_power_v1::Frame frame{};
    const uint8_t byte = static_cast<uint8_t>(readByte);
    sonar_data_v1::Frame dataFrame{};
    sonar_light_v1::Frame lightFrame{};
    const auto kind = receiveParser_.feed(byte, now, frame, lightFrame, dataFrame);
    if (kind == sonar_light_v1::ReceiveKind::LIGHT)
      (void)lightTx_.observe(lightFrame, now);
    if (kind == sonar_light_v1::ReceiveKind::POWER) {
      if (powerPending_ && powerFrameSent_ && frame.type == sonar_power_v1::ACK &&
          frame.commandId == powerCommandId_) {
        powerResultId_ = frame.commandId;
        powerResultSuccess_ = frame.state == (requestedEnabled_ ? sonar_power_v1::ON : sonar_power_v1::OFF);
        powerResultReady_ = true;
        powerPending_ = false;
      }
    }
    if (kind == sonar_light_v1::ReceiveKind::DATA) {
      if (dataFrame.type == sonar_data_v1::ECHO_PROFILE &&
          dataFrame.length == 128U) {
        sensors_.publishSonarEchoProfile(dataFrame.sequence, dataFrame.payload, now);
      } else if (dataFrame.type == sonar_data_v1::WATER_TEMPERATURE &&
                 dataFrame.length == 3U) {
        const int16_t temperature = static_cast<int16_t>(
            (static_cast<uint16_t>(dataFrame.payload[0]) << 8U) | dataFrame.payload[1]);
        sensors_.publishWaterTemperature(temperature, dataFrame.payload[2], now);
      }
    }
    // Never feed binary frame bytes (including malformed/incomplete frames)
    // into the ASCII NMEA parser.
    if (kind == sonar_light_v1::ReceiveKind::ASCII) {
      sensors_.feedOpenEchoDbtByte(static_cast<char>(byte), now);
    }
  }
  if (powerPending_ && powerFrameSent_ &&
      static_cast<int32_t>(now - powerDeadlineMs_) >= 0) {
    powerResultId_ = powerCommandId_;
    powerResultSuccess_ = false;
    powerResultReady_ = true;
    powerPending_ = false;
  }
#else
  (void)now;
#endif
}

// Queue one correlated Sonar On/Off request and start wake timing only when enabling power.
bool BoatSonarUartPort::requestPower(uint16_t commandId, bool enabled, uint32_t now) {
#if BOAT_SONAR_UART_ENABLED
  if (!active_ || !commandId || powerPending_ || powerResultReady_ || wakePulseActive_ ||
      lightTx_.outcome() != sonar_light_v1::Outcome::NONE) return false;
  if (!sonar_power_v1::encode(sonar_power_v1::REQUEST,
        enabled ? sonar_power_v1::ON : sonar_power_v1::OFF, commandId, powerFrame_))
    return false;
  requestedEnabled_ = enabled;
  powerCommandId_ = commandId;
  powerPending_ = true;
  powerFrameSent_ = false;
  powerDeadlineMs_ = 0U;
  if (enabled) {
    // A held low pulse on GPIO33 wakes the classic ESP32 from deep sleep. Do
    // this as a short nonblocking state in poll(), not as a UART start bit.
    startWakePulse(now);
  } else {
    // Sonar Off is sent directly while the coprocessor is awake; it replies
    // before disabling its AFE gate and entering deep sleep.
    controlSendAtMs_ = now;
  }
  return true;
#else
  (void)commandId; (void)enabled; (void)now;
  return false;
#endif
}

// Transfer one completed power request ID/result to the caller exactly once.
bool BoatSonarUartPort::takePowerResult(uint16_t &commandId, bool &success) {
  if (!powerResultReady_) return false;
  commandId = powerResultId_;
  success = powerResultSuccess_;
  powerResultReady_ = false;
  return true;
}

// Pulse the shared TX/wake conductor low and restore UART after a nonblocking deadline.
void BoatSonarUartPort::startWakePulse(uint32_t now) {
#if BOAT_SONAR_UART_ENABLED
  Serial0.flush();
  Serial0.end();
  receiveParser_.reset();
  pinMode(BOAT_SONAR_UART_TX_PIN, OUTPUT);
  digitalWrite(BOAT_SONAR_UART_TX_PIN, LOW);
  wakePulseEndMs_ = now + kSonarWakePulseMs;
  wakePulseActive_ = true;
#else
  (void)now;
#endif
}

// Queue a separately gated light command, waking the coprocessor before its framed request.
bool BoatSonarUartPort::requestLights(uint16_t commandId, bool enabled, uint32_t now) {
#if BOAT_SONAR_UART_ENABLED
  if (BOAT_SONAR_LIGHT_UART_ENABLED != 1 || !active_ || powerPending_ ||
      powerResultReady_ || wakePulseActive_ || !lightTx_.begin(commandId, enabled, now))
    return false;
  lightFrameSent_ = false;
  // Both ON and OFF may need to wake a sleeping peer to establish its state.
  // This pulse does not request the AFE to power up.
  startWakePulse(now);
  return true;
#else
  (void)commandId; (void)enabled; (void)now;
  return false;
#endif
}

// Transfer one correlated light command result without duplicating a previously consumed result.
bool BoatSonarUartPort::takeLightResult(uint16_t &commandId, sonar_light_v1::Outcome &result) {
  return lightTx_.take(commandId, result);
}

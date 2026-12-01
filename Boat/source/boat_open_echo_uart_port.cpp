#include "boat_open_echo_uart_port.h"

#ifndef BOAT_OPEN_ECHO_UART_ENABLED
#define BOAT_OPEN_ECHO_UART_ENABLED 0
#endif

#if BOAT_OPEN_ECHO_UART_ENABLED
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

bool BoatOpenEchoUartPort::begin(bool sensorOwnerReady) {
  active_ = false;
  wakePulseActive_ = false;
#if BOAT_OPEN_ECHO_UART_ENABLED
  // A compile-only profile is not physical pin approval. Refuse to configure
  // UART0 unless both the sensor owner and separate GPIO audit are approved.
  if (!sensorOwnerReady || BOAT_OPEN_ECHO_UART_PIN_AUDIT_SIGNED != 1) return false;
  Serial0.begin(sonar_data_v1::LINK_BAUD_RATE, SERIAL_8N1, BOAT_OPEN_ECHO_UART_RX_PIN,
                BOAT_OPEN_ECHO_UART_TX_PIN);
  active_ = true;
#else
  (void)sensorOwnerReady;
#endif
  return active_;
}

void BoatOpenEchoUartPort::poll(uint32_t now) {
#if BOAT_OPEN_ECHO_UART_ENABLED
  if (!active_) return;
  if (wakePulseActive_ && static_cast<int32_t>(now - wakePulseEndMs_) >= 0) {
    // Return the shared command/wake wire to UART idle-high, then restore the
    // UART peripheral before the post-boot command delay begins.
    digitalWrite(BOAT_OPEN_ECHO_UART_TX_PIN, HIGH);
    Serial0.begin(sonar_data_v1::LINK_BAUD_RATE, SERIAL_8N1,
                  BOAT_OPEN_ECHO_UART_RX_PIN, BOAT_OPEN_ECHO_UART_TX_PIN);
    wakePulseActive_ = false;
    powerSendAtMs_ = now + kSonarBootSettleMs;
  }
  if (powerPending_ && !wakePulseActive_ && !powerFrameSent_ &&
      static_cast<int32_t>(now - powerSendAtMs_) >= 0) {
    Serial0.write(powerFrame_, sizeof(powerFrame_));
    Serial0.flush();
    powerFrameSent_ = true;
    powerDeadlineMs_ = now + 1200U;
  }
  for (uint8_t budget = 0U; budget < 96U && Serial0.available() > 0; ++budget) {
    const int readByte = Serial0.read();
    if (readByte < 0) continue;
    sonar_power_v1::Frame frame{};
    const uint8_t byte = static_cast<uint8_t>(readByte);
    const bool powerWasPending = powerParser_.pending();
    const bool powerComplete = powerParser_.feed(byte, frame);
    sonar_data_v1::Frame dataFrame{};
    const bool dataWasPending = dataParser_.pending();
    const bool dataComplete = dataParser_.feed(byte, dataFrame);
    if (powerComplete) {
      if (powerPending_ && powerFrameSent_ && frame.type == sonar_power_v1::ACK &&
          frame.commandId == powerCommandId_) {
        powerResultId_ = frame.commandId;
        powerResultSuccess_ = frame.state == (requestedEnabled_ ? sonar_power_v1::ON : sonar_power_v1::OFF);
        powerResultReady_ = true;
        powerPending_ = false;
      }
    }
    if (dataComplete) {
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
    if (!powerComplete && !powerWasPending && !powerParser_.pending() &&
        !dataComplete && !dataWasPending && !dataParser_.pending()) {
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

bool BoatOpenEchoUartPort::requestPower(uint16_t commandId, bool enabled, uint32_t now) {
#if BOAT_OPEN_ECHO_UART_ENABLED
  if (!active_ || !commandId || powerPending_ || powerResultReady_) return false;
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
    Serial0.flush();
    Serial0.end();
    pinMode(BOAT_OPEN_ECHO_UART_TX_PIN, OUTPUT);
    digitalWrite(BOAT_OPEN_ECHO_UART_TX_PIN, LOW);
    wakePulseEndMs_ = now + kSonarWakePulseMs;
    wakePulseActive_ = true;
  } else {
    // Sonar Off is sent directly while the coprocessor is awake; it replies
    // before disabling its AFE gate and entering deep sleep.
    powerSendAtMs_ = now;
  }
  return true;
#else
  (void)commandId; (void)enabled; (void)now;
  return false;
#endif
}

bool BoatOpenEchoUartPort::takePowerResult(uint16_t &commandId, bool &success) {
  if (!powerResultReady_) return false;
  commandId = powerResultId_;
  success = powerResultSuccess_;
  powerResultReady_ = false;
  return true;
}

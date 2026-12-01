#include <Arduino.h>
#include "driver/gpio.h"
#include "esp_sleep.h"
#include "dbt_sentence.h"
#include "sonar_pin_map.h"
#include "sonar_power_protocol.h"
#include "sonar_data_protocol.h"

// This target is intentionally a diagnostic placeholder until the exact shield
// revision, transducer, signal levels, and sampling implementation are reviewed.
#ifndef FLYTEC_SONAR_HARDWARE_ENABLED
#define FLYTEC_SONAR_HARDWARE_ENABLED 0
#endif

static_assert(FLYTEC_SONAR_HARDWARE_ENABLED == 0,
              "Sonar hardware activation requires a separately reviewed change");

#ifndef FLYTEC_SONAR_POWER_UART_COMPILE
#define FLYTEC_SONAR_POWER_UART_COMPILE 0
#endif
#ifndef FLYTEC_SONAR_POWER_UART_ENABLED
#define FLYTEC_SONAR_POWER_UART_ENABLED 0
#endif
static_assert(FLYTEC_SONAR_POWER_UART_ENABLED == 0 ||
              (sonar_pins::BOAT_UART_RX_AUDIT_SIGNED &&
               sonar_pins::BOAT_UART_TX_AUDIT_SIGNED &&
               sonar_pins::AFE_POWER_ENABLE_AUDIT_SIGNED &&
               sonar_pins::DEEP_SLEEP_WAKE_AUDIT_SIGNED),
              "Sonar power control requires signed UART, AFE gate, and RTC wake pin audits");

#if FLYTEC_SONAR_POWER_UART_COMPILE
static sonar_power_v1::Parser powerParser;
static bool sonarEnabled = true;

static void enterSonarDeepSleep() {
  // The acquisition stack is currently compile-time disarmed, so there are no
  // ADC/TUSS tasks to stop. Future drivers must stop capture and quiet TUSS first.
  Serial1.flush();
  delay(5U); // Let the command acknowledgement clear the UART wire before sleep.
  // Disable all TUSS rails first. A board-level pulldown independently holds
  // the high-side switch off if the ESP32 resets or loses GPIO control.
  const gpio_num_t afeEnable =
      static_cast<gpio_num_t>(sonar_pins::AFE_POWER_ENABLE);
  gpio_set_direction(afeEnable, GPIO_MODE_OUTPUT);
  gpio_set_level(afeEnable, 0);

  // Classic ESP32 deep-sleep wake must use an RTC-capable pin. GPIO33 is the
  // active-low wake input; UART RX on GPIO17 carries commands only after boot.
  const gpio_num_t wakePin =
      static_cast<gpio_num_t>(sonar_pins::DEEP_SLEEP_WAKE);
  gpio_set_direction(wakePin, GPIO_MODE_INPUT);
  if (esp_sleep_enable_ext0_wakeup(wakePin, 0) == ESP_OK)
    esp_deep_sleep_start();
}

static void servicePowerControl() {
  if (FLYTEC_SONAR_POWER_UART_ENABLED != 1 ||
      !sonar_pins::BOAT_UART_RX_AUDIT_SIGNED ||
      !sonar_pins::BOAT_UART_TX_AUDIT_SIGNED) return;
  while (Serial1.available() > 0) {
    const int input = Serial1.read();
    if (input < 0) continue;
    sonar_power_v1::Frame request{};
    if (!powerParser.feed(static_cast<uint8_t>(input), request) ||
        request.type != sonar_power_v1::REQUEST) continue;
    sonarEnabled = request.state == sonar_power_v1::ON;
    if (sonarEnabled && FLYTEC_SONAR_HARDWARE_ENABLED == 1) {
      gpio_set_level(static_cast<gpio_num_t>(sonar_pins::AFE_POWER_ENABLE), 1);
      delay(20U); // Allow the gated analog supply to settle before initialization.
    }
    uint8_t ack[sonar_power_v1::FRAME_SIZE]{};
    if (!sonar_power_v1::encode(sonar_power_v1::ACK, request.state,
                                 request.commandId, ack)) continue;
    Serial1.write(ack, sizeof(ack));
    if (!sonarEnabled) enterSonarDeepSleep();
  }
}
#endif

void setup() {
  // USB serial is the default interface. The optional command UART is separate
  // from sensor activation and still requires an explicit, signed pin audit.
  Serial.begin(115200);
  Serial.println("FLYTEC_SONAR_COPROCESSOR,DISARMED,NO_SENSOR_DATA");
#if FLYTEC_SONAR_POWER_UART_COMPILE
  if (FLYTEC_SONAR_POWER_UART_ENABLED == 1 &&
      sonar_pins::BOAT_UART_RX_AUDIT_SIGNED &&
      sonar_pins::BOAT_UART_TX_AUDIT_SIGNED &&
      sonar_pins::AFE_POWER_ENABLE_AUDIT_SIGNED &&
      sonar_pins::DEEP_SLEEP_WAKE_AUDIT_SIGNED) {
    gpio_set_direction(static_cast<gpio_num_t>(sonar_pins::AFE_POWER_ENABLE),
                       GPIO_MODE_OUTPUT);
    gpio_set_level(static_cast<gpio_num_t>(sonar_pins::AFE_POWER_ENABLE), 0);
    Serial1.begin(sonar_data_v1::LINK_BAUD_RATE, SERIAL_8N1, sonar_pins::BOAT_UART_RX,
                  sonar_pins::BOAT_UART_TX);
  }
#endif
}

void loop() {
  // A power request only changes the coprocessor sleep state; sensor acquisition
  // remains inactive until its independent hardware commissioning gate passes.
#if FLYTEC_SONAR_POWER_UART_COMPILE
  servicePowerControl();
  // Keep the optional control UART responsive. Sensor acquisition still
  // remains disarmed in every compile-only profile.
  delay(5U);
#else
  delay(1000U);
#endif
}

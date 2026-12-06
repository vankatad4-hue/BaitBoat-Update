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

#ifndef FLYTEC_SONAR_LIGHT_ENABLED
#define FLYTEC_SONAR_LIGHT_ENABLED 0
#endif
static_assert(FLYTEC_SONAR_LIGHT_ENABLED == 0,
              "GPIO4 lighting activation requires separate signed driver and load review");

#if FLYTEC_SONAR_POWER_UART_COMPILE
static sonar_light_v1::ControlParser controlParser;
static sonar_light_v1::Services services;
static bool afeOff = false;
static bool lightReady = false;

// Apply a gated auxiliary-light request and report only GPIO-command evidence.
// When the signed driver path is absent, GPIO writes fail, or the feature gate
// is off, the response stays rejected/unknown; this function cannot sense a lamp.
static sonar_light_v1::Frame applyLightRequest(const sonar_light_v1::Frame &request) {
  using namespace sonar_light_v1;
  Frame reply{REPLY,request.state,request.commandId,REJECTED};
  if (!lightReady || !sonar_pins::LIGHT_ENABLE_AUDIT_SIGNED ||
      FLYTEC_SONAR_LIGHT_ENABLED != 1) return reply;
  const auto pin=static_cast<gpio_num_t>(sonar_pins::LIGHT_ENABLE);
  if (gpio_set_level(pin,request.state==ON ? 1 : 0)!=ESP_OK) {
    services.setLightEvidence(LightState::UNKNOWN);
    reply.result=UNKNOWN;
  } else {
    // Logical output application only; no lamp-current feedback exists.
    services.setLightEvidence(request.state==ON ? LightState::ON : LightState::OFF);
    reply.result=APPLIED;
  }
  return reply;
}

// Turn off the analog-front-end supply, arm active-low RTC wake, then enter
// deep sleep after the caller has flushed its acknowledgement. If wake setup
// fails, control returns with the AFE held off instead of claiming sleep.
static void enterSonarDeepSleep() {
  // The acquisition stack is currently compile-time disarmed, so there are no
  // ADC/TUSS tasks to stop. Future drivers must stop capture and quiet TUSS first.
  Serial1.flush();
  delay(5U); // Let the command acknowledgement clear the UART wire before sleep.
  // Disable all TUSS rails first. A board-level pulldown independently holds
  // the high-side switch off if the ESP32 resets or loses GPIO control.
  const gpio_num_t afeEnable =
      static_cast<gpio_num_t>(sonar_pins::AFE_POWER_ENABLE);
  const bool afeOutputReady =
      gpio_set_direction(afeEnable, GPIO_MODE_OUTPUT) == ESP_OK;
  const bool afeOffCommanded = gpio_set_level(afeEnable, 0) == ESP_OK;
  if (!afeOutputReady || !afeOffCommanded) {
    afeOff = false;
    return;
  }
  afeOff = true;

  // Classic ESP32 deep-sleep wake must use an RTC-capable pin. GPIO33 is the
  // active-low wake input; UART RX on GPIO17 carries commands only after boot.
  const gpio_num_t wakePin =
      static_cast<gpio_num_t>(sonar_pins::DEEP_SLEEP_WAKE);
  if (gpio_set_direction(wakePin, GPIO_MODE_INPUT) != ESP_OK ||
      esp_sleep_enable_ext0_wakeup(wakePin, 0) != ESP_OK)
    return;
  esp_deep_sleep_start();
}

// Consume a bounded batch of UART control bytes, apply only compiled and
// audited sonar/light services, return matching acknowledgements, and sleep
// only after the shared service policy confirms all shutdown conditions.
static void servicePowerControl() {
  if (FLYTEC_SONAR_POWER_UART_ENABLED != 1 ||
      !sonar_pins::BOAT_UART_RX_AUDIT_SIGNED ||
      !sonar_pins::BOAT_UART_TX_AUDIT_SIGNED) return;
  for (uint8_t budget=0U; budget<32U && Serial1.available()>0; ++budget) {
    const int input=Serial1.read();
    if (input<0) continue;
    sonar_power_v1::Frame request{};
    sonar_light_v1::Frame light{};
    const auto kind=controlParser.feed(static_cast<uint8_t>(input),millis(),request,light);
    bool replyWritten=false;
    if (kind==sonar_light_v1::ControlKind::LIGHT && light.type==sonar_light_v1::REQUEST) {
      const auto reply=applyLightRequest(light);
      uint8_t ack[sonar_light_v1::FRAME_SIZE]{};
      if (sonar_light_v1::encode(reply,ack))
        replyWritten=Serial1.write(ack,sizeof(ack))==sizeof(ack);
    } else if (kind==sonar_light_v1::ControlKind::POWER && request.type==sonar_power_v1::REQUEST) {
      const bool requestedOn=request.state==sonar_power_v1::ON;
      services.setSonarRequested(requestedOn);
      // AFE stays physically disarmed. A light-only wake never enables TUSS.
      if (!requestedOn) {
        afeOff=gpio_set_level(static_cast<gpio_num_t>(sonar_pins::AFE_POWER_ENABLE),0)==ESP_OK;
        if (!afeOff) continue;
      }
      uint8_t ack[sonar_power_v1::FRAME_SIZE]{};
      if (sonar_power_v1::encode(sonar_power_v1::ACK,request.state,request.commandId,ack))
        replyWritten=Serial1.write(ack,sizeof(ack))==sizeof(ack);
    }
    if (replyWritten) {
      Serial1.flush();
      if (services.mayDeepSleep(afeOff,true,Serial1.available()>0))
        enterSonarDeepSleep();
    }
  }
}
#endif

// Initialize USB diagnostics unconditionally; configure the separate control
// UART and default-off GPIOs only when all independent compile/runtime audits pass.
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
    services.reset();
    const auto afe=static_cast<gpio_num_t>(sonar_pins::AFE_POWER_ENABLE);
    afeOff=gpio_set_level(afe,0)==ESP_OK && gpio_set_direction(afe,GPIO_MODE_OUTPUT)==ESP_OK;
    if (FLYTEC_SONAR_LIGHT_ENABLED == 1 && sonar_pins::LIGHT_ENABLE_AUDIT_SIGNED) {
      const auto pin=static_cast<gpio_num_t>(sonar_pins::LIGHT_ENABLE);
      lightReady=gpio_set_level(pin,0)==ESP_OK && gpio_set_direction(pin,GPIO_MODE_OUTPUT)==ESP_OK;
      if (lightReady) services.setLightEvidence(sonar_light_v1::LightState::OFF);
    } else {
      // Unpopulated/disabled lighting service. No GPIO4 access and no claim
      // about an installed lamp; preserve legacy sonar-only sleep behavior.
      services.setLightEvidence(sonar_light_v1::LightState::OFF);
    }
    Serial1.begin(sonar_data_v1::LINK_BAUD_RATE, SERIAL_8N1, sonar_pins::BOAT_UART_RX,
                  sonar_pins::BOAT_UART_TX);
  }
#endif
}

// Service optional power control cooperatively; sensor acquisition stays
// disarmed in this placeholder target regardless of the polling interval.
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

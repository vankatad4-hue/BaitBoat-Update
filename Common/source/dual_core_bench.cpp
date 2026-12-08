// R30H-90: standalone bench image, never part of normal application startup.
#if defined(FLYTEC_DUAL_CORE_BENCH) && FLYTEC_DUAL_CORE_BENCH
#include <Arduino.h>
#include "dual_core_diagnostic.h"
static flytec_rtos::DualCoreDiagnostic diagnostic;
// Initialize serial output and identify this as a non-actuating diagnostic image.
void setup() {
 Serial.begin(115200);
 Serial.println("R30H-90 standalone scheduler bench; no application drivers");
 Serial.println("stack fields are raw uxTaskGetStackHighWaterMark API units");
}
// Repeat a bounded scheduler/stack sample, then request and confirm clean stop.
void loop() {
 static unsigned cycle=0;
 if (!diagnostic.begin()) { Serial.println("FAIL start"); delay(1000); return; }
 delay(1200);
 const auto s=diagnostic.snapshot();
 diagnostic.stop();
 const auto stopped=diagnostic.snapshot();
 const bool pass=s.running && s.core0Ticks>=5 && s.core1Ticks>=5 &&
  s.core0WrongCore==0 && s.core1WrongCore==0 && s.core0StackSampled &&
  s.core1StackSampled && !stopped.running;
 Serial.printf("cycle=%u c0=%lu c1=%lu wrong0=%lu wrong1=%lu stack0_raw=%lu stack1_raw=%lu %s\n",
  ++cycle,(unsigned long)s.core0Ticks,(unsigned long)s.core1Ticks,
  (unsigned long)s.core0WrongCore,(unsigned long)s.core1WrongCore,
  (unsigned long)s.core0StackHighWaterRaw,(unsigned long)s.core1StackHighWaterRaw,
  pass?"PASS":"FAIL");
 delay(1000);
}
#endif

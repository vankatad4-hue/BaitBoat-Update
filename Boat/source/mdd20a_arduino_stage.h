#pragma once
#include <Arduino.h>
#include "mdd20a_direct_safety.h"
// Arduino-ESP32 v3 LEDC implementation. Not attached to BoatApplicationPort
// until physical STOP, rail, watchdog, gate and motor feedback exist.
// No GPIO pins are selected in this repository.
class Mdd20aArduinoStage {
public:
 // Configure only audited outputs and attach separate PWM channels; does not arm a motor rail.
 bool begin(const Mdd20aDirectProfile &profile,uint64_t auditedOutputs,
            bool reversedLeft,bool reversedRight,uint16_t maxDuty,
            uint16_t reverseDeadtimeMs);
 // Apply one request after the independent safety policy validates feedback and timing.
 bool write(const BoatActuatorOutput &request,const Mdd20aDirectFeedback &feedback,uint32_t now);
 // Force configured outputs off and latch the direct safety policy fault.
 void disable();
 // Return whether begin succeeded and the stage remains ready for guarded writes.
 bool initialized() const{return ready_;}
private:
 Mdd20aDirectProfile pins_=mdd20aUnassignedProfile();
 Mdd20aDirectSafety safety_;
 bool ready_=false,pwmLeftAttached_=false,pwmRightAttached_=false;
 // Set all configured actuator lines and PWM duty to inactive/off levels.
 void outputOff();
};

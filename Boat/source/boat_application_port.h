#pragma once
#include "boat_hardware_supervisor.h"
#include "boat_output_off_feedback_guard.h"
#include "boat_dual_radio_port.h"
#include "sonar_power_protocol.h"
// Current modular Boat uses ready-made ESP32-S3-DevKitC-1-N32R16V,
// MDD20A, EKM014 and
// existing ready-made power and actuator modules with removable harnesses.
// No custom carrier PCB or live output pins exist in the default build.
// Driver contract: the installed module-specific port must obtain real local
// samples and enforce the software command lease and output constraints.
// The ESP32 internal watchdog provides software recovery, not an independent
// power disconnect. There is deliberately no default working driver.
struct BoatPhysicalDriver {
 // Read genuine local safety/feedback inputs into a fresh application sample.
 bool (*read)(BoatHardwareSample &);
 // Apply the supervised output for no longer than the requested lease duration.
 bool (*apply)(const BoatActuatorOutput &,uint16_t maxLeaseMs);
 // Drive all locally controlled outputs to the driver's reviewed disabled state.
 void (*disable)();
};
// Request one sonar coprocessor power state; true means locally queued, not applied.
using BoatSonarPowerRequest = bool (*)(uint16_t commandId, bool enabled, uint32_t nowMs);
// Consume one correlated sonar power result; success is command acknowledgement only.
using BoatSonarPowerResult = bool (*)(uint16_t &commandId, bool &success);
class BoatApplicationPort {
public:
 // Bind the application owner to the Boat's authenticated radio endpoint.
 explicit BoatApplicationPort(BoatDualRadioPort &radio):radio_(radio){}
 // Attach a reviewed physical driver and configure the software supervisor;
 // failure leaves the application unattached and actuator outputs disabled.
 bool attach(const BoatPhysicalDriver &driver,const BoatActuatorConfig &config);
 // Copy optional sensor values from the existing application/I2C owner.
 // These telemetry-only fields never enter actuator permission decisions.
 void updateSensorTelemetry(const BoatHardwareSample &sample);
 // Attach the independently gated UART adapter used for acknowledged Sonar
 // power requests. A null callback keeps the radio command fail-closed.
 void setSonarPowerLink(BoatSonarPowerRequest request, BoatSonarPowerResult result) {
  sonarPowerRequest_=request; sonarPowerResult_=result;
 }
 // Attach the separately gated auxiliary-light UART request/result/cancel adapter.
 void setLightLink(BoatSonarPowerRequest request,
                   bool (*result)(uint16_t &,sonar_light_v1::Outcome &),
                   void (*cancel)()) {
  lightRequest_=request; lightResult_=result; lightCancel_=cancel;
 }
 // Run one nonblocking application cycle: sample/guard inputs, process radio
 // commands, update mission/safety state, and refresh outputs/telemetry.
 void tick();
private:
 static BoatApplicationPort *active_;
 // Supply mission execution with a fresh, owner-read physical safety snapshot.
 static bool readMission(ExecInputs &in);
 // Admit mission preparation only while STOP, stationary and release gates are safe.
 static bool prepareGate();
 BoatDualRadioPort &radio_;
 BoatPhysicalDriver driver_{};
 BoatActuatorSupervisor executor_;
 BoatHardwareSample sample_{};
 BoatHardwareSample sensorTelemetry_{};
 BoatBatteryMonitor batteryMonitor_{};
 bool attached_=false,sampleOK_=false;
 // A physical driver apply() failure has uncertain actuator state. Do not
 // permit clearing STOP within this application instance after such a fault.
 // An authorized cold commissioning reset and measured driver recovery are
 // required, never radio-only recovery.
 bool driverFaultLatched_=false;
 boat_r30h26::OutputOffFeedbackGuard outputOffFeedback_{};
 uint16_t releaseTransaction_=0;
 uint32_t lastStatusAt_=0,lastDataAt_=0,generation_=0;
 uint8_t sampleSequence_=0;
 bool sonarSimulationOffered_=false;
 uint8_t lastSonarProfileId_=0;bool sonarProfileIdSeen_=false; // cleared on radio session rollover
 bool manualPending_=false;
 bool sonarPowerPending_=false;
 BoatCommand sonarPowerCommand_{};
 ManagedLink sonarPowerReplyLink_=LINK_NONE;
 uint32_t sonarPowerGeneration_=0U;
 uint32_t sonarPowerStartedAt_=0U;
 BoatSonarPowerRequest sonarPowerRequest_=nullptr;
 BoatSonarPowerResult sonarPowerResult_=nullptr;
 BoatCommand manualRelease_{};
 bool lightPending_=false;
 BoatCommand lightCommand_{};
 uint32_t lightGeneration_=0U,lightStartedAt_=0U;
 BoatSonarPowerRequest lightRequest_=nullptr;
 bool (*lightResult_)(uint16_t &,sonar_light_v1::Outcome &)=nullptr;
 void (*lightCancel_)()=nullptr;
 // Admit one bounded light action only in the authenticated manual/no-fault state.
 bool startLights(const BoatCommand &cmd,ManagedLink link,uint32_t now);
 // Consume the matching light result or cancel it after safety/session changes.
 void serviceLights(uint32_t now);
 // Invalidate pending light confirmation and report an unknown outcome to Remote.
 void cancelLights();
 // Complete or time out the correlated sonar power request.
 void serviceSonarPower(uint32_t now);
 // Start one primary-link sonar power request through the signed UART adapter.
 bool startSonarPower(const BoatCommand &cmd,ManagedLink link);
 // Complete a manual release request with a correlated local application result.
 void finishManual(bool success);
 // Build and offer the latest valid Boat sensor/sonar telemetry snapshot.
 void publishData(uint32_t now);
 // Latch STOP, cancel pending actions and request the physical driver's disable.
 void fault();
};

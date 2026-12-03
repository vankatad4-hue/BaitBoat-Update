#pragma once
#include <Arduino.h>
#include "boat_state.h"
#include "radio_payload_codec.h"
struct BoatTelemetry {
 float batteryVoltage;int batteryPercent;float latitude,longitude,heading,speed;
 bool gpsConnected;uint8_t gpsFixType,gpsSatellites;float gpsAccuracyMeters;
 bool radioConnected,autopilotActive,motorsActive;uint32_t receivedAtMs;
 bool statusValid,statusPrimary;uint8_t reportedMode,stopState,safetyFlags;uint32_t statusReceivedAtMs;
 bool batteryVoltageValid,batteryPercentValid;uint32_t batteryReceivedAtMs,batteryPercentReceivedAtMs;uint16_t batteryMillivolts;
 bool latitudeRecordValid,longitudeRecordValid,coordinatePairValid;uint8_t latitudeSample,longitudeSample;
 uint32_t latitudeReceivedAtMs,longitudeReceivedAtMs,coordinatePairReceivedAtMs;
 bool navigationValid;uint8_t navigationStatus,waypointIndex,navigationSample;uint32_t navigationReceivedAtMs;
 bool weatherValid=false;int16_t temperatureCentiC=0;uint32_t pressurePa=0,weatherReceivedAtMs=0;
 bool waterTemperatureValid=false;int16_t waterTemperatureCentiC=0;uint8_t waterTemperatureSample=0;uint32_t waterTemperatureReceivedAtMs=0;
 // R30F optional authenticated PRIMARY-LINK fault information. This is
 // UNVERIFIED diagnostic data, never a substitute for physical STOP status.
 bool diagnosticValid=false,diagnosticPrimary=false;
 uint8_t diagnosticReason=0,diagnosticSequence=0;
 uint16_t diagnosticFlags=0,diagnosticMillivolts=0xffffU;
 uint32_t diagnosticReceivedAtMs=0;
 bool sonarSummaryValid;uint16_t sonarDepthCm,sonarRangeCm;uint8_t sonarHealth,sonarAlarmFlags,sonarSample;uint32_t sonarReceivedAtMs;
 bool sonarEchoProfileValid=false;uint8_t sonarEchoProfileId=0;uint8_t sonarEchoProfile[128]{};uint32_t sonarEchoProfileReceivedAtMs=0;
 // Separate simulation cache: never merged into measured sonar fields above.
 bool sonarSimulationProfileValid=false;uint8_t sonarSimulationProfileId=0;
 uint8_t sonarSimulationProfile[128]{};uint32_t sonarSimulationProfileReceivedAtMs=0;
};
extern BoatTelemetry telemetry;
void telemetryInit();void telemetryUpdate(const BoatTelemetry &newData);
bool telemetryApplyRadioPayload(const RadioDecodedPayload &payload,bool primaryLink,uint32_t nowMs);
void telemetryApplyToBoatState(BoatState &state,uint32_t nowMs);

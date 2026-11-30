#include "../source/boat_hardware_telemetry.h"
#include "../source/radio_payload_encoder.h"
#include <cassert>
#include <iostream>
int main(){
 BoatHardwareSample s{};
 s.fix={422000000,275000000,1.25,359.999,true,true,true,true};
 s.safetyAt=s.gnssAt=s.headingAt=10;
 s.safetyValid=s.physicalStopReleased=s.batteryHealthy=s.stationary=true;
 s.releaseInterlocks=s.releaseIdle=s.watchdogReady=s.outputFeedbackValid=true;
 s.batteryPercent=70;s.gpsFixType=3;s.satellites=8;s.batteryMillivolts=12000;
 s.speedCmPerSecond=125;s.batteryAt=s.speedAt=10;
 s.voltageValid=s.speedValid=true;s.batteryBand=BOAT_BATTERY_GREEN;
 auto b=boatHardware_telemetry(s,11,255,4,MC_RETURNING);
 assert(b.count==4&&b.payload[0].batteryMillivolts==12000&&b.payload[1].headingCentidegrees==35999);
 assert(b.payload[2].coordinateSample==255&&b.payload[3].coordinateSample==255&&b.payload[2].horizontalAccuracyCm==125);
 uint8_t wire[8];RadioDecodedPayload decoded{};
 for(uint8_t i=0;i<b.count;++i){assert(radio_encodeTelemetryPayload(b.payload[i],wire));assert(radio_decodeTelemetryPayload(wire,decoded)&&decoded.kind==b.payload[i].kind);}
 // Optional sonar, water temperature and BMP280 weather remain compact,
 // bounded telemetry and are round-tripped through the exact radio codec.
 s.sonarValid=true;s.sonarDepthCm=235;s.sonarRangeCm=1500;s.sonarHealth=1;s.sonarAlarmFlags=2;s.sonarSample=9;s.sonarAt=10;
 s.waterTemperatureValid=true;s.waterTemperatureCentiC=1845;s.waterTemperatureSample=7;s.waterTemperatureAt=10;
 s.weatherValid=true;s.weatherTemperatureCentiC=2134;s.pressurePa=100965;s.weatherAt=10;
 b=boatHardware_telemetry(s,11,255,4,MC_RETURNING);
 assert(b.count==7);
 bool sonar=false,water=false,weather=false;
 for(uint8_t i=0;i<b.count;++i){
  assert(radio_encodeTelemetryPayload(b.payload[i],wire));
  assert(radio_decodeTelemetryPayload(wire,decoded)&&decoded.kind==b.payload[i].kind);
  if(decoded.kind==RADIO_PAYLOAD_SONAR_SUMMARY)sonar=decoded.depthCm==235&&decoded.sonarRangeCm==1500&&decoded.sonarSample==9;
  if(decoded.kind==RADIO_PAYLOAD_WATER_TEMPERATURE)water=decoded.temperatureCentiC==1845&&decoded.waterTemperatureSample==7;
  if(decoded.kind==RADIO_PAYLOAD_WEATHER)weather=decoded.temperatureCentiC==2134&&decoded.pressurePa==100965;
 }
 assert(sonar&&water&&weather);
 // Stale optional sensor samples disappear independently; the fixed battery
 // and navigation records remain available with invalid freshness markers.
 b=boatHardware_telemetry(s,6011,0,255,MC_IDLE);assert(b.count==2&&b.payload[0].batteryMillivolts==65535&&b.payload[1].headingCentidegrees==65535);
 // Keep the next coordinate-range case independent from valid sensor samples.
 s.sonarValid=s.waterTemperatureValid=s.weatherValid=false;
 s.fix.latE7=900000001;b=boatHardware_telemetry(s,11,0,255,MC_IDLE);assert(b.count==2);
 std::cout<<"Coherent GNSS, heading and battery telemetry passed\n";
}

#include "boat_application_port.h"
#include <cassert>
#include <iostream>
uint32_t fakeNow=0;
static BoatActuatorOutput output={0,0,-1};
static bool available=true,idle=true,holdStamp=false,physical=true,applyOK=true;
static uint32_t stamp=0;
static unsigned disables=0;
static bool sonarRequestAccepted=true,sonarResultReady=false,sonarResultSuccess=true;
static uint16_t sonarRequestedId=0,sonarResultId=0;
static bool sonarRequestedEnabled=false;
static uint32_t sonarRequestedAt=0;
static unsigned sonarRequestCount=0;
static bool requestSonarPower(uint16_t id,bool enabled,uint32_t now){
 ++sonarRequestCount;sonarRequestedId=id;sonarRequestedEnabled=enabled;sonarRequestedAt=now;
 return sonarRequestAccepted;
}
static bool takeSonarPowerResult(uint16_t &id,bool &success){
 if(!sonarResultReady)return false;
 id=sonarResultId;success=sonarResultSuccess;sonarResultReady=false;return true;
}
static unsigned lightRequests=0,lightCancels=0;
static bool lightReplyReady=false,lightDesired=false;
static uint16_t lightId=0,lightReplyId=0;
static uint32_t lightRequestedAt=0;
static sonar_light_v1::Outcome lightReply=sonar_light_v1::Outcome::APPLIED;
static bool requestLight(uint16_t id,bool enabled,uint32_t now){
 ++lightRequests;lightId=id;lightDesired=enabled;lightRequestedAt=now;return true;
}
static bool takeLight(uint16_t &id,sonar_light_v1::Outcome &result){
 if(!lightReplyReady)return false;
 lightReplyReady=false;id=lightReplyId;result=lightReply;return true;
}
static void cancelLight(){++lightCancels;lightReplyReady=false;}
static void requestLightState(BoatDualRadioPort &r,uint16_t id,bool enabled,
                              ManagedLink link=LINK_NRF_PRIMARY){
 BoatCommand c{};c.type=CMD_LIGHTS_SET;c.mode=MODE_MANUAL;c.commandId=id;
 c.createdAtMs=fakeNow;c.activate=enabled;r.queue.push_back({c,link});
}
static bool readSample(BoatHardwareSample &s){
 if(!available)return false;
 if(!holdStamp)stamp=fakeNow;
 s={};
 s.fix={422000000,275000000,1.25,90,true,true,true,true};
 s.safetyAt=stamp;s.gnssAt=s.headingAt=fakeNow;
 s.safetyValid=true;s.physicalStopReleased=physical;s.batteryHealthy=s.stationary=true;
 s.releaseInterlocks=true;s.releaseIdle=idle;s.watchdogReady=s.outputFeedbackValid=true;
 s.leftMotorActive=output.left!=0;s.rightMotorActive=output.right!=0;
 s.batteryPercent=70;s.gpsFixType=3;s.satellites=8;s.batteryMillivolts=12000;
 s.batteryAt=s.speedAt=fakeNow;s.voltageValid=s.speedValid=true;
 s.batteryBand=BOAT_BATTERY_GREEN;
 return true;
}
static bool apply(const BoatActuatorOutput &o,uint16_t lease){
 assert(lease==100);assert(o.releaseChannel<0||(!o.left&&!o.right));
 if(!applyOK)return false;
 output=o;return true;
}
static void disable(){++disables;output={0,0,-1};}
static void request(BoatDualRadioPort &r,BoatCommandType type,unsigned id,ManagedLink link=LINK_NRF_PRIMARY,int16_t l=0,int16_t rr=0){
 BoatCommand c{};c.type=type;c.mode=type==CMD_SET_MODE?MODE_RETURN_HOME:MODE_MANUAL;c.commandId=id;c.createdAtMs=fakeNow;c.activate=type>=CMD_RELEASE_HOPPER_LEFT;c.leftMotor=l;c.rightMotor=rr;r.queue.push_back({c,link});
}
static void requestSonarPower(BoatDualRadioPort &r,unsigned id,bool enabled,ManagedLink link=LINK_NRF_PRIMARY){
 BoatCommand c{};c.type=CMD_SONAR_POWER;c.mode=MODE_MANUAL;c.commandId=id;c.createdAtMs=fakeNow;c.activate=enabled;r.queue.push_back({c,link});
}
static void at(BoatApplicationPort &a,uint32_t t){fakeNow=t;a.tick();}
int main(){
 BoatDualRadioPort r;BoatApplicationPort a(r);
 a.setSonarPowerLink(requestSonarPower,takeSonarPowerResult);
 request(r,CMD_RELEASE_HOPPER_LEFT,1);at(a,1);assert(output.releaseChannel==-1&&r.acks.empty());
 assert(a.attach({readSample,apply,disable},{{40,45,50,55},400,3}));
 at(a,2);assert(r.input&&r.gate&&r.gate());
 // A backup RTH request has no authority while the local STOP is latched.
 r.phase=MC_OUTBOUND;r.tx=42;r.returnAllowed=true;r.backup=true;
 request(r,CMD_SET_MODE,190,LINK_LORA_BACKUP);at(a,3);
 assert(!r.acks.back().success && r.acks.back().reply==LINK_LORA_BACKUP);
 assert(r.returnRequests==0);
 r.phase=MC_IDLE;r.tx=0;r.returnAllowed=false;r.backup=false;
 request(r,CMD_CLEAR_STOP,2);at(a,4);assert(r.acks.back().success);
 // Missing active/validated mission must be rejected; no optimistic EXECUTED ACK.
 request(r,CMD_SET_MODE,191,LINK_NRF_PRIMARY);at(a,5);
 assert(!r.acks.back().success && r.returnRequests==1);
 r.phase=MC_OUTBOUND;r.tx=42;r.returnAllowed=true;r.backup=true;
 r.primary=false;
 request(r,CMD_SET_MODE,192,LINK_LORA_BACKUP);at(a,6);
 assert(r.acks.back().success && r.acks.back().reply==LINK_LORA_BACKUP);
 assert(r.returnRequests==2 && r.detached);
 r.primary=true;r.backup=false;r.returnAllowed=false;
 r.detached=false;r.phase=MC_IDLE;r.tx=0;
 // R78: the production application bridge passes the local, validated
 // failsafe-Home authorization to the actuator supervisor. With both radios
 // absent, only the Home intent may produce dummy motor output; coils stay OFF.
 r.phase=MC_RETURNING;r.tx=42;r.intent={INTENT_NAV_HOME,-1,0};
 r.nav={true,false,15,90,0};r.primary=false;r.backup=false;r.failsafeRth=true;
 at(a,7);assert(output.left>0&&output.right>0&&output.releaseChannel==-1);
 r.failsafeRth=false;r.primary=true;r.phase=MC_IDLE;r.tx=0;r.intent={INTENT_STOP,-1,0};
 at(a,8);assert(output.left==0&&output.right==0&&output.releaseChannel==-1);
 unsigned id=3;
 for(int c=0;c<4;++c){
  fakeNow+=10;request(r,(BoatCommandType)(CMD_RELEASE_HOPPER_LEFT+c),id++);
  const uint32_t start=fakeNow;at(a,start);assert(output.releaseChannel==c);
  request(r,CMD_RELEASE_HOPPER_LEFT,id++);at(a,start+1);assert(!r.acks.back().success&&output.releaseChannel==c);
  idle=false;at(a,start+60);assert(output.releaseChannel==-1);
  const size_t count=r.acks.size();idle=true;holdStamp=true;at(a,start+61);assert(r.acks.size()==count);
  holdStamp=false;at(a,start+62);assert(r.acks.back().success&&output.releaseChannel==-1);
 }
 request(r,CMD_RELEASE_HOOK_LEFT,id++,LINK_LORA_BACKUP);at(a,fakeNow+1);assert(!r.acks.back().success);
 request(r,CMD_MANUAL_MOTORS,id++,LINK_NRF_PRIMARY,100,100);at(a,fakeNow+1);assert(output.left==0);
 request(r,CMD_MANUAL_MOTORS,id++);at(a,fakeNow+1);
 request(r,CMD_MANUAL_MOTORS,id++,LINK_NRF_PRIMARY,100,100);at(a,fakeNow+1);assert(output.left==100);
 at(a,fakeNow+201);assert(output.left==0);
 at(a,fakeNow+1);request(r,CMD_RELEASE_HOOK_RIGHT,id++);at(a,fakeNow+1);assert(output.releaseChannel==3);
 r.primary=false;at(a,fakeNow+1);assert(output.releaseChannel==-1&&!r.acks.back().success);
 r.primary=true;request(r,CMD_CLEAR_STOP,id++);at(a,fakeNow+1);assert(r.acks.back().success);
 // Sonar power changes are primary-only and stay pending until the matching
 // coprocessor result arrives; a mismatched UART ACK cannot complete them.
 request(r,CMD_LIGHTS_SET,499);at(a,fakeNow+1);
 assert(r.acks.back().id==499&&!r.acks.back().success); // no adapter: reject closed
 // Synthetic UART adapter only; production pin and runtime gates stay false.
 a.setLightLink(requestLight,takeLight,cancelLight);
 requestLightState(r,510,true);at(a,fakeNow+1);
 assert(lightRequests==1 && lightId==510 && lightDesired);
 assert(r.acks.back().id!=510);
 lightReplyReady=true;lightReplyId=511;at(a,fakeNow+1);
 assert(r.acks.back().id!=510);
 lightReplyReady=true;lightReplyId=510;at(a,fakeNow+1);
 assert(r.acks.back().id==510 && r.acks.back().success);
 assert(output.left==0 && output.right==0 && output.releaseChannel==-1);
 requestLightState(r,512,false,LINK_LORA_BACKUP);at(a,fakeNow+1);
 assert(lightRequests==1 && r.acks.back().id==512 && !r.acks.back().success);
 requestLightState(r,513,false);at(a,fakeNow+1);
 assert(lightRequests==2 && !lightDesired);
 lightReplyReady=true;lightReplyId=513;lightReply=sonar_light_v1::Outcome::UNKNOWN;
 at(a,fakeNow+1);assert(r.acks.back().id==513 && !r.acks.back().success);
 requestLightState(r,514,false);at(a,fakeNow+1);
 at(a,lightRequestedAt+2300U);
 assert(lightCancels==1 && r.acks.back().id==514 && !r.acks.back().success);
 const unsigned priorSonarRequests=sonarRequestCount;
 requestSonarPower(r,500,true);at(a,fakeNow+1);
 assert(sonarRequestCount==priorSonarRequests+1&&sonarRequestedId==500&&sonarRequestedEnabled);
 assert(!sonarResultReady&&r.acks.back().id!=500);
 sonarResultReady=true;sonarResultId=501;sonarResultSuccess=true;at(a,fakeNow+1);
 assert(!sonarResultReady&&r.acks.back().id!=500);
 sonarResultReady=true;sonarResultId=500;sonarResultSuccess=true;at(a,fakeNow+1);
 assert(r.acks.back().id==500&&r.acks.back().success);
 // Backup radio cannot initiate either sonar wake or sleep.
 const unsigned afterPrimarySonarRequests=sonarRequestCount;
 requestSonarPower(r,502,false,LINK_LORA_BACKUP);at(a,fakeNow+1);
 assert(sonarRequestCount==afterPrimarySonarRequests&&r.acks.back().id==502&&!r.acks.back().success);
 // Missing coprocessor confirmation times out closed at the application layer.
 requestSonarPower(r,503,true);at(a,fakeNow+1);
 assert(sonarRequestedId==503&&!sonarResultReady);
 at(a,sonarRequestedAt+2001U);
 assert(r.acks.back().id==503&&!r.acks.back().success);
 requestLightState(r,515,true);at(a,fakeNow+1);
 assert(lightId==515);
 request(r,CMD_RELEASE_HOPPER_LEFT,id++);at(a,fakeNow+1);assert(output.releaseChannel==0);
 ++r.gen;at(a,fakeNow+1);assert(output.releaseChannel==-1 && lightCancels==2);
 assert(r.acks.back().id!=515); // old-generation result cannot confirm new session
 request(r,CMD_CLEAR_STOP,id++);at(a,fakeNow+1);
 assert(r.acks.back().success); // rearm only after the new session is validated
 // Candidate light confirmation is also invalidated when an autonomous
 // mission starts; an outstanding UART reply must not become a fresh ACK.
 requestLightState(r,516,true);at(a,fakeNow+1);assert(lightId==516);
 r.phase=MC_OUTBOUND;r.tx=77;at(a,fakeNow+1);
 assert(lightCancels==3);
 bool light516Rejected=false;
 for(const auto &ack:r.acks)if(ack.id==516)light516Rejected=!ack.success;
 assert(light516Rejected);
 r.phase=MC_IDLE;r.tx=0;
 // STOP cancels any in-flight light confirmation without claiming the lamp
 // changed state, and the Boat still disables its actuator outputs.
 requestLightState(r,517,true);at(a,fakeNow+1);assert(lightId==517);
 request(r,CMD_EMERGENCY_STOP,id++);at(a,fakeNow+1);
 assert(lightCancels==4 && output.left==0 && output.right==0 && output.releaseChannel==-1);
 bool light517Rejected=false;
 for(const auto &ack:r.acks)if(ack.id==517)light517Rejected=!ack.success;
 assert(light517Rejected);
 at(a,1000);bool coords=false;for(auto &p:r.telemetry)if(p.kind==RADIO_PAYLOAD_GNSS_LATITUDE)coords=true;assert(coords);
 available=false;at(a,1001);assert(output.left==0&&output.releaseChannel==-1&&disables>0);
 std::cout<<"Production application bridge with simulated drivers passed\n";
}

#include "sonar_power_protocol.h"
#include <cassert>
#include <stdint.h>
using namespace sonar_light_v1;
int main() {
  const Frame on{REQUEST,ON,0x1234U,DESIRED}, off{REQUEST,OFF,0x1235U,DESIRED};
  uint8_t wire[FRAME_SIZE]{};
  assert(encode(on,wire));
  Parser parser;
  Frame received{};
  for (uint8_t i=0;i<FRAME_SIZE-1U;++i) assert(!parser.feed(wire[i],received));
  assert(parser.feed(wire[FRAME_SIZE-1U],received));
  assert(received.type==REQUEST && received.state==ON && received.commandId==0x1234U);
  for (uint8_t i=0;i<FRAME_SIZE;++i) {
    wire[i]^=1U; parser.reset(); bool accepted=false;
    for (uint8_t byte:wire) accepted=parser.feed(byte,received)||accepted;
    assert(!accepted); wire[i]^=1U;
  }
  assert(!encode({REQUEST,ON,0U,DESIRED},wire));
  assert(!encode({REQUEST,2U,1U,DESIRED},wire));
  assert(!encode({REQUEST,ON,1U,APPLIED},wire));
  assert(!encode({REPLY,OFF,1U,DESIRED},wire));
  assert(encode(off,wire));
  ControlParser mux;
  sonar_power_v1::Frame power{};
  uint8_t pw[sonar_power_v1::FRAME_SIZE]{};
  assert(sonar_power_v1::encode(sonar_power_v1::REQUEST,sonar_power_v1::OFF,0x6DD6U,pw));
  unsigned count=0;
  for (uint8_t byte:pw) {
    auto kind=mux.feed(byte,1U,power,received);
    if (kind!=ControlKind::NONE) { assert(kind==ControlKind::POWER); ++count; }
  }
  assert(count==1U && power.commandId==0x6DD6U);
  count=0;
  for (uint8_t byte:wire) {
    auto kind=mux.feed(byte,2U,power,received);
    if (kind!=ControlKind::NONE) { assert(kind==ControlKind::LIGHT); ++count; }
  }
  assert(count==1U && received.state==OFF);
  mux.reset();
  assert(mux.feed(MAGIC0,UINT32_MAX-10U,power,received)==ControlKind::NONE);
  count=0;
  for (uint8_t byte:pw)
    if (mux.feed(byte,50U,power,received)==ControlKind::POWER) ++count;
  assert(count==1U);

  // A complete valid light ACK hidden inside a sonar profile is NOT an ACK.
  ReceiveParser rx;
  sonar_data_v1::Frame data{};
  uint8_t bins[128]{}, dataWire[sonar_data_v1::MAX_FRAME]{}, length=0U;
  assert(encode({REPLY,ON,42U,APPLIED},wire));
  for (uint8_t i=0;i<FRAME_SIZE;++i) bins[10U+i]=wire[i];
  assert(sonar_data_v1::encode(sonar_data_v1::ECHO_PROFILE,1U,bins,128U,
                               dataWire,sizeof(dataWire),length));
  count=0;
  for (uint8_t i=0;i<length;++i) {
    auto kind=rx.feed(dataWire[i],100U,power,received,data);
    if (kind!=ReceiveKind::NONE) { assert(kind==ReceiveKind::DATA); ++count; }
  }
  assert(count==1U && data.payload[10]==MAGIC0);
  count=0;
  for (uint8_t byte:wire)
    if (rx.feed(byte,101U,power,received,data)==ReceiveKind::LIGHT) ++count;
  assert(count==1U && received.commandId==42U);
  assert(rx.feed('
  const uint32_t start=UINT32_MAX-500U;
  assert(tx.begin(42U,true,start));
  assert(!tx.begin(43U,false,start));
  assert(!tx.observe({REPLY,ON,42U,APPLIED},start+1U));
  assert(tx.markSent(start+520U));
  assert(!tx.observe({REPLY,ON,42U,APPLIED},start+510U));
  assert(!tx.observe({REPLY,ON,43U,APPLIED},start+600U));
  assert(!tx.observe({REPLY,OFF,42U,APPLIED},start+601U));
  assert(tx.observe({REPLY,ON,42U,APPLIED},start+602U));
  assert(!tx.observe({REPLY,ON,42U,APPLIED},start+603U));
  uint16_t id=0; Outcome outcome=Outcome::NONE;
  assert(tx.take(id,outcome) && id==42U && outcome==Outcome::APPLIED);
  assert(tx.begin(43U,false,100U));
  assert(tx.markSent(101U));
  assert(tx.observe({REPLY,OFF,43U,REJECTED},102U));
  assert(tx.take(id,outcome) && outcome==Outcome::REJECTED);
  assert(tx.begin(44U,false,200U));
  assert(tx.markSent(201U));
  assert(!tx.observe({REPLY,OFF,44U,APPLIED},2200U));
  assert(tx.take(id,outcome) && outcome==Outcome::UNKNOWN);
  assert(tx.begin(45U,true,300U)); tx.invalidate();
  assert(!tx.markSent(301U));
  assert(tx.take(id,outcome) && outcome==Outcome::UNKNOWN);
  assert(tx.begin(46U,true,400U)); assert(!tx.markSent(2400U));
  assert(tx.take(id,outcome) && outcome==Outcome::UNKNOWN);

  Services services;
  assert(!services.mayDeepSleep(true,true,false));
  services.setLightEvidence(LightState::OFF);
  assert(services.mayDeepSleep(true,true,false));
  services.setSonarRequested(true);
  assert(!services.mayDeepSleep(true,true,false));
  services.setLightEvidence(LightState::ON);
  assert(services.sonarRequested());
  services.setSonarRequested(false);
  assert(!services.sonarRequested() && services.lights()==LightState::ON);
  assert(!services.mayDeepSleep(true,true,false));
  services.setLightEvidence(LightState::OFF);
  assert(!services.mayDeepSleep(false,true,false));
  assert(!services.mayDeepSleep(true,false,false));
  assert(!services.mayDeepSleep(true,true,true));
  assert(services.mayDeepSleep(true,true,false));
  services.setLightEvidence(LightState::UNKNOWN);
  assert(!services.mayDeepSleep(true,true,false));
  services.reset();
  assert(!services.sonarRequested() && services.lights()==LightState::UNKNOWN);
}
,102U,power,received,data)==ReceiveKind::ASCII);

  Transaction tx;
  const uint32_t start=UINT32_MAX-500U;
  assert(tx.begin(42U,true,start));
  assert(!tx.begin(43U,false,start));
  assert(!tx.observe({REPLY,ON,42U,APPLIED},start+1U));
  assert(tx.markSent(start+520U));
  assert(!tx.observe({REPLY,ON,42U,APPLIED},start+510U));
  assert(!tx.observe({REPLY,ON,43U,APPLIED},start+600U));
  assert(!tx.observe({REPLY,OFF,42U,APPLIED},start+601U));
  assert(tx.observe({REPLY,ON,42U,APPLIED},start+602U));
  assert(!tx.observe({REPLY,ON,42U,APPLIED},start+603U));
  uint16_t id=0; Outcome outcome=Outcome::NONE;
  assert(tx.take(id,outcome) && id==42U && outcome==Outcome::APPLIED);
  assert(tx.begin(43U,false,100U));
  assert(tx.markSent(101U));
  assert(tx.observe({REPLY,OFF,43U,REJECTED},102U));
  assert(tx.take(id,outcome) && outcome==Outcome::REJECTED);
  assert(tx.begin(44U,false,200U));
  assert(tx.markSent(201U));
  assert(!tx.observe({REPLY,OFF,44U,APPLIED},2200U));
  assert(tx.take(id,outcome) && outcome==Outcome::UNKNOWN);
  assert(tx.begin(45U,true,300U)); tx.invalidate();
  assert(!tx.markSent(301U));
  assert(tx.take(id,outcome) && outcome==Outcome::UNKNOWN);
  assert(tx.begin(46U,true,400U)); assert(!tx.markSent(2400U));
  assert(tx.take(id,outcome) && outcome==Outcome::UNKNOWN);

  Services services;
  assert(!services.mayDeepSleep(true,true,false));
  services.setLightEvidence(LightState::OFF);
  assert(services.mayDeepSleep(true,true,false));
  services.setSonarRequested(true);
  assert(!services.mayDeepSleep(true,true,false));
  services.setLightEvidence(LightState::ON);
  assert(services.sonarRequested());
  services.setSonarRequested(false);
  assert(!services.sonarRequested() && services.lights()==LightState::ON);
  assert(!services.mayDeepSleep(true,true,false));
  services.setLightEvidence(LightState::OFF);
  assert(!services.mayDeepSleep(false,true,false));
  assert(!services.mayDeepSleep(true,false,false));
  assert(!services.mayDeepSleep(true,true,true));
  assert(services.mayDeepSleep(true,true,false));
  services.setLightEvidence(LightState::UNKNOWN);
  assert(!services.mayDeepSleep(true,true,false));
  services.reset();
  assert(!services.sonarRequested() && services.lights()==LightState::UNKNOWN);
}

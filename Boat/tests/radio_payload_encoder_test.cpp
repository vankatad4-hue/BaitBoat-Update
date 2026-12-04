#include "../source/radio_payload_encoder.h"
#include "../source/sonar_echo_profile_v1.h"
#include <assert.h>

int main() {
    uint8_t p[8]; RadioDecodedPayload d{};
    assert(radio_encodeHeartbeatPayload(0x0F,3,p));
    assert(radio_decodeHeartbeatPayload(p,d) && d.heartbeatFlags==0x0F && d.buildMajor==3);
    assert(!radio_encodeHeartbeatPayload(0x10,3,p));

    // The sonar receipt occupies only the assigned heartbeat bytes and must
    // round-trip the exact profile/chunk acknowledged by the Remote.
    assert(radio_encodeHeartbeatWithSonarAck(0x0F,3,9U,
        sonar_profile_v1::CHUNK_COUNT-1U,p));
    assert(p[2]==9U && p[3]==sonar_profile_v1::CHUNK_COUNT-1U && p[4]==0U);
    assert(radio_decodeHeartbeatPayload(p,d) && d.sonarProfileAckValid &&
        d.sonarProfileAckId==9U &&
        d.sonarProfileAckChunk==sonar_profile_v1::CHUNK_COUNT-1U);
    assert(!radio_encodeHeartbeatWithSonarAck(0x01,3,0U,1U,p));
    assert(!radio_encodeHeartbeatWithSonarAck(0x01,3,9U,
        sonar_profile_v1::CHUNK_COUNT,p));
    assert(radio_encodeHeartbeatPayload(0x01,3,p));
    p[2]=0U;p[3]=1U;
    assert(!radio_decodeHeartbeatPayload(p,d)); // No ID means no chunk.
    assert(radio_encodeHeartbeatPayload(0x01,3,p));
    p[2]=9U;p[3]=sonar_profile_v1::CHUNK_COUNT;
    assert(!radio_decodeHeartbeatPayload(p,d)); // Chunk must be in range.
    assert(radio_encodeHeartbeatPayload(0x01,3,p));
    p[4]=1U;
    assert(!radio_decodeHeartbeatPayload(p,d)); // Remaining reserved byte.

    assert(radio_encodeAckPayload(RADIO_ACK_ACCEPTED,7,0x1234,1,0x05,p));
    assert(radio_decodeAckPayload(p,d) && d.commandId==0x1234 && d.commandType==7 && d.interlockFlags==5);
    assert(!radio_encodeAckPayload(0,7,0,0,0,p));
    assert(radio_encodeAckPayload(0,11,1,0,0,p));
    assert(radio_decodeAckPayload(p,d) && d.commandType==11 && d.commandId==1);
    assert(radio_encodeAckPayload(0,12,1,0,0,p));
    assert(radio_decodeAckPayload(p,d) && d.commandType==12 && d.commandId==1);
    assert(!radio_encodeAckPayload(0,13,1,0,0,p));
    assert(!radio_encodeAckPayload(8,7,1,0,0,p));
    assert(!radio_encodeAckPayload(0,7,1,3,0,p));
    assert(!radio_encodeAckPayload(0,7,1,0,0x80,p));

    d={}; d.kind=RADIO_PAYLOAD_STATUS; d.boatMode=2; d.stopState=1; d.safetyFlags=0x12; d.batteryPercent=80; d.gpsFixType=3; d.satellites=9;
    assert(radio_encodeTelemetryPayload(d,p) && radio_decodeTelemetryPayload(p,d));
    assert(d.boatMode==2 && d.batteryPercent==80 && d.satellites==9);
    d.boatMode=5; assert(!radio_encodeTelemetryPayload(d,p));

    d={}; d.kind=RADIO_PAYLOAD_BATTERY_SPEED; d.batteryMillivolts=12100; d.speedCmPerSecond=250;
    assert(radio_encodeTelemetryPayload(d,p) && radio_decodeTelemetryPayload(p,d));
    assert(d.batteryMillivolts==12100 && d.speedCmPerSecond==250);
    d.speedCmPerSecond=10001; assert(!radio_encodeTelemetryPayload(d,p));

    d={}; d.kind=RADIO_PAYLOAD_GNSS_LATITUDE; d.coordinateSample=44; d.coordinateE7=420000000; d.horizontalAccuracyCm=125;
    assert(radio_encodeTelemetryPayload(d,p) && radio_decodeTelemetryPayload(p,d));
    assert(d.coordinateE7==420000000 && d.horizontalAccuracyCm==125);
    d.coordinateE7=900000001; assert(!radio_encodeTelemetryPayload(d,p));

    d={}; d.kind=RADIO_PAYLOAD_GNSS_LONGITUDE; d.coordinateSample=44; d.coordinateE7=250000000;
    assert(radio_encodeTelemetryPayload(d,p) && radio_decodeTelemetryPayload(p,d));
    assert(d.coordinateE7==250000000 && d.coordinateSample==44);
    d.coordinateE7=1800000001; assert(!radio_encodeTelemetryPayload(d,p));

    d={}; d.kind=RADIO_PAYLOAD_NAVIGATION; d.headingCentidegrees=18000; d.speedCmPerSecond=100; d.navigationStatus=2; d.waypointIndex=3; d.navigationSample=77;
    assert(radio_encodeTelemetryPayload(d,p) && radio_decodeTelemetryPayload(p,d));
    assert(d.headingCentidegrees==18000 && d.waypointIndex==3);
    d.headingCentidegrees=36000; assert(!radio_encodeTelemetryPayload(d,p));

    d={}; d.kind=RADIO_PAYLOAD_SONAR_SUMMARY; d.depthCm=250; d.sonarRangeCm=1200; d.sonarHealth=1; d.sonarAlarmFlags=3; d.sonarSample=5;
    assert(radio_encodeTelemetryPayload(d,p) && radio_decodeTelemetryPayload(p,d));
    assert(d.depthCm==250 && d.sonarAlarmFlags==3);
    d.sonarHealth=4; assert(!radio_encodeTelemetryPayload(d,p));

    uint8_t echo[sonar_profile_v1::BIN_COUNT];
    for (uint16_t i=0;i<sonar_profile_v1::BIN_COUNT;++i) echo[i]=static_cast<uint8_t>(i*2U);
    sonar_profile_v1::Reassembler receiver;
    uint8_t rebuilt[sonar_profile_v1::BIN_COUNT]{};
    uint8_t payload[8]{};
    for (int chunk=sonar_profile_v1::CHUNK_COUNT-1;chunk>=0;--chunk) {
        assert(sonar_profile_v1::encode(9U,static_cast<uint8_t>(chunk),echo,payload));
        RadioDecodedPayload fragment{};
        assert(radio_decodeTelemetryPayload(payload,fragment));
        assert(fragment.kind==RADIO_PAYLOAD_SONAR_PROFILE_FRAGMENT);
        assert(receiver.push(payload,100U+static_cast<uint32_t>(sonar_profile_v1::CHUNK_COUNT-chunk),rebuilt)==(chunk==0));
    }
    for (uint16_t i=0;i<sonar_profile_v1::BIN_COUNT;++i) assert(rebuilt[i]==echo[i]);
    assert(!sonar_profile_v1::encode(0U,0U,echo,payload));
    assert(!sonar_profile_v1::encode(9U,sonar_profile_v1::CHUNK_COUNT,echo,payload));

    d={}; d.kind=RADIO_PAYLOAD_INVALID; assert(!radio_encodeTelemetryPayload(d,p));
    return 0;
}

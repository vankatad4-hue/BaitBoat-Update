#pragma once
#include <stdint.h>
// Pure feedback state machine, never drives motors or actuators.
enum MissionPhase:uint8_t{MISSION_IDLE=0,MISSION_UPLOADING,MISSION_READY,MISSION_OUTBOUND,MISSION_PAUSED,MISSION_RELEASING,MISSION_RETURNING,MISSION_COMPLETE,MISSION_STOP_REQUIRED,MISSION_ABORTED};
class MissionLifecycle{
public:
 // Initialize an inactive feedback tracker with no transaction or prior update time.
 MissionLifecycle():phase_(MISSION_IDLE),id_(0),last_(0){}
 // Begin a new mission upload when the tracker is idle or holds a terminal result.
 bool upload(uint16_t id,uint32_t now);
 // Apply an authenticated phase update for the current transaction if the transition is legal.
 bool observe(uint16_t id,MissionPhase next,uint32_t now,bool authenticated);
 // Move active missions to STOP_REQUIRED when link freshness or navigation validity fails.
 void tick(uint32_t now,bool linkFresh,bool navigationValid);
 // Latch STOP_REQUIRED for any nonterminal transaction without affecting idle/finished states.
 void stop(){if(phase_!=MISSION_IDLE&&phase_!=MISSION_COMPLETE&&phase_!=MISSION_ABORTED)phase_=MISSION_STOP_REQUIRED;}
 // Return the current feedback-only mission phase.
 MissionPhase phase()const{return phase_;}
 // Return the mission transaction identifier currently tracked.
 uint16_t transaction()const{return id_;}
private:MissionPhase phase_;uint16_t id_;uint32_t last_;
};

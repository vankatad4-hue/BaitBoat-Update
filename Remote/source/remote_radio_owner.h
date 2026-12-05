#pragma once
#include "remote_i2c_owner.h"
namespace flytec_rtos {
// Application-owner-only mode selection. A failed initialization consumes
// the claim. Retired hardware is never automatically reassigned.
class RemoteRadioOwner {
public:
 enum class Mode:uint8_t {Unclaimed,Legacy,Worker,Retired};
 // Claim the existing synchronous radio path from the registered application task.
 bool claimLegacy(){return claim(Mode::Legacy);}
 // Claim experimental worker ownership only after the caller's commission gate.
 bool claimWorker(bool commissioned){return commissioned&&claim(Mode::Worker);}
 // Query legacy ownership from the registered owner task only.
 bool legacy()const{return remoteI2cAllowed()&&mode_==Mode::Legacy;}
 // Query worker ownership from the registered owner task only.
 bool worker()const{return remoteI2cAllowed()&&mode_==Mode::Worker;}
 // Query terminal retirement from the registered owner task only.
 bool retired()const{return remoteI2cAllowed()&&mode_==Mode::Retired;}
 // Permanently retire an already claimed owner; no automatic reassignment exists.
 void retire(){if(remoteI2cAllowed()&&mode_!=Mode::Unclaimed)mode_=Mode::Retired;}
private:
 // Permit one owner claim and reject every later attempt to share or replace it.
 bool claim(Mode next){
  if(!remoteI2cAllowed()||mode_!=Mode::Unclaimed)return false;
  mode_=next;return true;
 }
 Mode mode_=Mode::Unclaimed;
};
// Captured at the local PHY boundary, not a synchronized remote clock.
// Limit queue delay before authentication or state/lease updates.
// Compare the local elapsed time with wrap-safe unsigned subtraction.
inline bool remoteRxFresh(uint32_t now,uint32_t capturedAt){
 return uint32_t(now-capturedAt)<100U;
}
}

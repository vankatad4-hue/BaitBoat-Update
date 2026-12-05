#include "release_button_guard.h"
#include "boat_state.h"
#include "boat_commands.h"
static constexpr uint32_t KEY_HOLD=1200,OK_HOLD=800,WINDOW=4000;static ReleaseGuardState st=RELEASE_GUARD_IDLE;static ReleaseChannel ch=RELEASE_HOPPER_LEFT;static uint32_t keyAt=0,okAt=0,deadline=0;
// Recheck the live manual, primary-link, STOP and actuator-readiness gates.
static bool ready(){return boatState.mode==MODE_MANUAL&&!boatState.failsafeActive&&boatState.radioConnected&&boatState.radioActiveLink==RADIO_UI_NRF_PRIMARY&&boatState.emergencyStopConfirmed&&!boatState.emergencyStop&&boatState.actuatorSafetyReady;}
// Send only the selected independent release after the shared safety predicate passes.
static bool send(){if(!ready())return false;switch(ch){case RELEASE_HOPPER_LEFT:return boatCommands_releaseHopperLeft();case RELEASE_HOPPER_RIGHT:return boatCommands_releaseHopperRight();case RELEASE_HOOK_LEFT:return boatCommands_releaseHookLeft();case RELEASE_HOOK_RIGHT:return boatCommands_releaseHookRight();default:return false;}}
// Begin the first physical-key hold; cancel on invalid state/channel or overlap.
void releaseGuard_beginKey(ReleaseChannel c,uint32_t n){if(st!=RELEASE_GUARD_IDLE||!ready()||c>RELEASE_HOOK_RIGHT){releaseGuard_cancel();return;}ch=c;keyAt=n;st=RELEASE_GUARD_HOLDING_KEY;}
// Require the release key's minimum hold and open the bounded OK confirmation window.
void releaseGuard_endKey(uint32_t n){if(st!=RELEASE_GUARD_HOLDING_KEY)return;if(n-keyAt<KEY_HOLD||!ready()){releaseGuard_cancel();return;}deadline=n+WINDOW;st=RELEASE_GUARD_WAIT_CONFIRM;}
// Begin the second-key hold only before expiry and while every safety gate remains ready.
void releaseGuard_beginConfirm(uint32_t n){if(st!=RELEASE_GUARD_WAIT_CONFIRM||(int32_t)(deadline-n)<=0||!ready()){releaseGuard_cancel();return;}okAt=n;st=RELEASE_GUARD_HOLDING_CONFIRM;}
// Submit a release only after the OK hold completes within the original deadline.
void releaseGuard_endConfirm(uint32_t n){if(st!=RELEASE_GUARD_HOLDING_CONFIRM)return;if(n-okAt>=OK_HOLD&&(int32_t)(deadline-n)>0&&ready())(void)send();releaseGuard_cancel();}
// Reset every pending release/confirmation timer and return the guard to idle.
void releaseGuard_cancel(){st=RELEASE_GUARD_IDLE;keyAt=okAt=deadline=0;}
// Expire confirmation or cancel an in-progress hold as soon as safety readiness is lost.
void releaseGuard_tick(uint32_t n){if(st==RELEASE_GUARD_WAIT_CONFIRM&&((int32_t)(deadline-n)<=0||!ready()))releaseGuard_cancel();if((st==RELEASE_GUARD_HOLDING_KEY||st==RELEASE_GUARD_HOLDING_CONFIRM)&&!ready())releaseGuard_cancel();}
// Return the current two-key release workflow state for UI feedback.
ReleaseGuardState releaseGuard_state(){return st;}
// Return the chosen independent hopper/hook channel while a release is pending.
ReleaseChannel releaseGuard_pendingChannel(){return ch;}

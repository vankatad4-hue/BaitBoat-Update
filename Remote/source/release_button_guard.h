#pragma once
#include <stdint.h>
enum ReleaseChannel:uint8_t{RELEASE_HOPPER_LEFT=0,RELEASE_HOPPER_RIGHT=1,RELEASE_HOOK_LEFT=2,RELEASE_HOOK_RIGHT=3};
enum ReleaseGuardState:uint8_t{RELEASE_GUARD_IDLE=0,RELEASE_GUARD_HOLDING_KEY,RELEASE_GUARD_WAIT_CONFIRM,RELEASE_GUARD_HOLDING_CONFIRM};
// Begin the first physical release-key hold using the caller's millis timestamp.
void releaseGuard_beginKey(ReleaseChannel channel,uint32_t nowMs);
// Finish the first hold and open the fixed confirmation window if it was long enough.
void releaseGuard_endKey(uint32_t nowMs);
// Begin the OK-key confirmation hold before the window expires.
void releaseGuard_beginConfirm(uint32_t nowMs);
// Submit one independent release only after the confirmation hold and safety checks pass.
void releaseGuard_endConfirm(uint32_t nowMs);
// Cancel a release workflow and clear its timestamps without sending a command.
void releaseGuard_cancel();
// Expire pending confirmation or cancel a hold when safety readiness is lost.
void releaseGuard_tick(uint32_t nowMs);
// Return the current release workflow phase for Remote UI feedback.
ReleaseGuardState releaseGuard_state();
// Return the selected hopper/hook channel while a release is pending.
ReleaseChannel releaseGuard_pendingChannel();

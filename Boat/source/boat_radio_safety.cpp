#include "boat_radio_safety.h"
#include <string.h>

// Initialize a bounded command deduplication window before receiving radio traffic.
BoatCommandDeduplicator::BoatCommandDeduplicator() : writeIndex_(0) { clear(); }
// Clear all retained sender/epoch/command IDs and restart the ring write position.
void BoatCommandDeduplicator::clear() {
    memset(entries_,0,sizeof(entries_));
    writeIndex_=0;
}
// Check whether a command ID was already executed by the given sender in this session epoch.
bool BoatCommandDeduplicator::hasExecuted(uint8_t sender, uint8_t epoch, uint16_t id) const {
    for (const Entry &e : entries_)
        if (e.used && e.sender==sender && e.epoch==epoch && e.id==id) return true;
    return false;
}
// Add a newly executed command to the bounded deduplication ring, ignoring existing duplicates.
void BoatCommandDeduplicator::markExecuted(uint8_t sender, uint8_t epoch, uint16_t id) {
    if (hasExecuted(sender,epoch,id)) return;
    entries_[writeIndex_]={sender,epoch,id,true};
    writeIndex_=(uint8_t)((writeIndex_+1U)%32U);
}
// Keep control alive if either authenticated path is fresh; otherwise require STOP on all actuators.
BoatFailsafeDecision boatEvaluateLinkFailsafe(const BoatLinkSafetyInputs &in) {
    // Either authenticated, fresh radio path keeps the link watchdog alive.
    // Manual steering and solenoid release authority remain primary-only.
    // If both paths are stale, stop every actuator; never auto-RTH on link loss.
    if (in.nrfValidFresh || in.loraValidFresh) return BOAT_FS_NONE;
    return BOAT_FS_STOP_ALL;
}

// Classify a cross-radio frame as new, already executed, pending, or stale for safe dispatch.
BoatCrossRadioCommandDecision boatClassifyCrossRadioCommand(bool sequenceAccepted,
                                                            bool alreadyExecuted,
                                                            bool pending) {
    if(sequenceAccepted) return BOAT_CROSSRADIO_NEW_COMMAND;
    if(alreadyExecuted) return BOAT_CROSSRADIO_DUPLICATE_EXECUTED;
    if(pending) return BOAT_CROSSRADIO_DUPLICATE_PENDING;
    return BOAT_CROSSRADIO_DROP_STALE;
}

#include "boat_command_queue.h"
#include <string.h>

// Start with an empty FIFO and zeroed storage so no uninitialized command can
// be observed through a later queue operation.
BoatCommandQueue::BoatCommandQueue() : write_(0),read_(0),count_(0) { clear(); }
// Clear stored bytes and reset both cursors and the active entry count.
void BoatCommandQueue::clear() {
    memset(entries_,0,sizeof(entries_));
    write_=read_=count_=0;
}
// Rebuild the FIFO in original order while dropping one link's entries. STOP
// survives only when requested by the caller; retained metadata is copied as-is.
void BoatCommandQueue::discardLink(uint8_t link,bool keepEmergencyStop) {
    Entry kept[CAPACITY]{};
    uint8_t n=0;
    for(uint8_t i=0;i<count_;++i) {
        const Entry &e=entries_[(uint8_t)((read_+i)%CAPACITY)];
        if(e.link==link && !(keepEmergencyStop&&e.command.type==CMD_EMERGENCY_STOP))continue;
        kept[n++]=e;
    }
    memset(entries_,0,sizeof(entries_));
    for(uint8_t i=0;i<n;++i)entries_[i]=kept[i];
    read_=0;count_=n;write_=(uint8_t)(n%CAPACITY);
}
// Retain only emergency STOP entries and compact them from index zero, keeping
// FIFO order and the ring invariant for the next push/pop operation.
void BoatCommandQueue::clearNonEmergency() {
    Entry kept[CAPACITY]{};
    uint8_t n=0;
    for(uint8_t i=0;i<count_;++i) {
        const Entry &e=entries_[(uint8_t)((read_+i)%CAPACITY)];
        if(e.command.type!=CMD_EMERGENCY_STOP)continue;
        kept[n++]=e;
    }
    memset(entries_,0,sizeof(entries_));
    for(uint8_t i=0;i<n;++i)entries_[i]=kept[i];
    read_=0;count_=n;write_=(uint8_t)(n%CAPACITY);
}
// Append one command and its receipt metadata at the write cursor; reject a
// full queue without overwriting an older safety-relevant entry.
bool BoatCommandQueue::push(const BoatCommand &cmd,uint8_t link,bool duplicate,uint8_t epoch) {
    if(full()) return false;
    entries_[write_]={cmd,link,duplicate,epoch};
    write_=(uint8_t)((write_+1U)%CAPACITY);
    ++count_;
    return true;
}
// Remove the oldest FIFO entry and return its associated command metadata.
// Empty queues return false without modifying caller-owned output values.
bool BoatCommandQueue::pop(BoatCommand &cmd,bool &duplicate,uint8_t &link,uint8_t &epoch) {
    if(count_==0) return false;
    const Entry e=entries_[read_];
    read_=(uint8_t)((read_+1U)%CAPACITY);
    --count_;
    cmd=e.command; duplicate=e.duplicate; link=e.link; epoch=e.epoch;
    return true;
}
// Search queued entries only; this does not consult completed-command history
// and is scoped to the supplied session epoch to avoid cross-session matches.
bool BoatCommandQueue::contains(uint8_t epoch,uint16_t commandId) const {
    for(uint8_t i=0;i<count_;++i) {
        const uint8_t index=(uint8_t)((read_+i)%CAPACITY);
        const Entry &e=entries_[index];
        if(e.epoch==epoch && (uint16_t)e.command.commandId==commandId) return true;
    }
    return false;
}

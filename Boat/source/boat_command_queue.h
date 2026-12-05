#pragma once
#include "boat_commands.h"
#include <stdint.h>

// Fixed-capacity FIFO for decoded commands. Link is stored as a small numeric
// identifier to keep this utility independent of radio-driver headers.
class BoatCommandQueue {
public:
    static constexpr uint8_t CAPACITY=4;
    // Initialize ring indices and clear every slot before the queue is used.
    BoatCommandQueue();
    // Remove all queued commands and reset the FIFO to its empty state.
    void clear();
    // Drop queued commands from a lost link, retaining an emergency STOP.
    void discardLink(uint8_t link,bool keepEmergencyStop=true);
    // Drop every queued action except an already received emergency STOP.
    void clearNonEmergency();
    // Append a decoded command and its transport metadata, failing if the
    // fixed four-entry queue is full. It does not interpret or authorize it.
    bool push(const BoatCommand &cmd,uint8_t link,bool duplicate,uint8_t epoch);
    // Remove the oldest command and copy out its duplicate/link/epoch metadata;
    // false leaves all output arguments unchanged when the queue is empty.
    bool pop(BoatCommand &cmd,bool &duplicate,uint8_t &link,uint8_t &epoch);
    // Check whether a command ID is already queued in the given session epoch.
    bool contains(uint8_t epoch,uint16_t commandId) const;
    // Return the number of queued entries; this is a snapshot of local state.
    uint8_t size() const { return count_; }
    // Report whether another entry would exceed the fixed FIFO capacity.
    bool full() const { return count_>=CAPACITY; }
private:
    struct Entry { BoatCommand command; uint8_t link; bool duplicate; uint8_t epoch; };
    Entry entries_[CAPACITY];
    uint8_t write_,read_,count_;
};

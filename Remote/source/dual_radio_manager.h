#pragma once
#include <Arduino.h>
#include "boat_commands.h"

enum ManagedLink : uint8_t { LINK_NONE=0, LINK_NRF_PRIMARY=1, LINK_LORA_BACKUP=2 };
enum ManagedState : uint8_t { LINK_DISCONNECTED=0, LINK_PRIMARY, LINK_DEGRADED, LINK_BACKUP, LINK_NO_LINK, LINK_RECOVERY };

struct LinkHealth {
    bool authenticated;
    bool transportReady;
    uint32_t lastValidMs;
    uint8_t goodStreak;
    uint8_t failureStreak;
};
typedef bool (*RadioSendFn)(ManagedLink link, const BoatCommand &cmd);

class DualRadioManager {
public:
    // Start with no selected link or health data.
    DualRadioManager();
    // Reset both link health records and begin recovery timing at now.
    void begin(uint32_t now);
    // Record a received frame timestamp and whether its authentication succeeded.
    void reportValidRx(ManagedLink link, bool authenticated, uint32_t now);
    // Record an invalid receive/transport failure and reset the healthy streak.
    void reportFailure(ManagedLink link);
    // Publish transport setup/readiness for one physical radio path.
    void setTransportReady(ManagedLink link, bool ready);
    // Advance link selection, failover and primary-link recovery state.
    void tick(uint32_t now);
    // Send through the active fresh link if its state and command policy permit it.
    bool send(const BoatCommand &cmd, RadioSendFn sendFn, uint32_t now);
    // Check whether a command is allowed over the backup link's restricted command set.
    static bool backupCommandAllowed(const BoatCommand &cmd);
    // Return the radio currently selected for normal control traffic.
    ManagedLink active() const { return active_; }
    // Return the current failover/recovery state.
    ManagedState state() const { return state_; }
    // Return whether the primary link is configured, authenticated and fresh at now.
    bool primaryHealthy(uint32_t now) const;
    // Return whether the backup link is configured, authenticated and fresh at now.
    bool backupHealthy(uint32_t now) const;
    // Return whether either managed link is currently healthy and fresh.
    bool connected(uint32_t now) const;
private:
    LinkHealth primary_, backup_;
    ManagedLink active_;
    ManagedState state_;
    uint32_t recoveryStartMs_;
    uint8_t recoveryStreak_;
};

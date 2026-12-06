#pragma once
#include <stdint.h>

namespace remote_manual_speed {
// Full preserves the existing command range. Slow is a provisional 50% limit,
// not a measured motor speed. Both signs and the differential mix are retained.
// Speed changes require a neutral, confirmed primary manual-control state,
// inactive motor reports, and no autonomous temporary override.
inline bool mayToggle(bool neutral, bool primaryConnected, bool activeLinkIsPrimary,
                     bool manualModeConfirmed, bool motorsInactive,
                     bool temporaryOverride) {
    return neutral && primaryConnected && activeLinkIsPrimary &&
           manualModeConfirmed && motorsInactive && !temporaryOverride;
}

class Profile {
public:
    void reset() { slow_ = false; requested_ = false; }
    void requestToggle() { requested_ = true; }
    // Consume on entry to each joystick update, before any early return.
    bool takeRequest() { const bool request = requested_; requested_ = false; return request; }
    bool toggleIfAllowed(bool request, bool allowed) {
        if (!request || !allowed) return false;
        slow_ = !slow_;
        return true;
    }
    bool slow() const { return slow_; }
    int16_t scale(int16_t command) const {
        const int32_t bounded = command < -1000 ? -1000 : (command > 1000 ? 1000 : command);
        return static_cast<int16_t>(slow_ ? bounded / 2 : bounded);
    }
private:
    bool slow_ = false;
    bool requested_ = false;
};
}

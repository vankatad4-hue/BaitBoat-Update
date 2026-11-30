#pragma once

#include <stdint.h>

// Remote-only sonar presentation choices. These values never alter sonar
// hardware settings or Boat control/safety behavior.
struct SonarDisplayPreferences {
    uint8_t scrollSpeed = 1U; // 0 slow, 1 normal, 2 fast.
    uint8_t palette = 0U;     // 0 classic, 1 high contrast, 2 grayscale, 3 night.
    bool echoPings = true;    // Strong peaks are range rings, never bearing estimates.
    bool shallowAlarm = false;
    uint16_t shallowDepthMeters = 1U;
    bool deepAlarm = false;
    uint16_t deepDepthMeters = 20U;
};

// First read loads settings saved by the Settings screen; set() refreshes the
// cache after that screen persists a change.
SonarDisplayPreferences sonarDisplayPreferences_get();
void sonarDisplayPreferences_set(const SonarDisplayPreferences &preferences);

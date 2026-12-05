#include "sonar_display_preferences.h"

#include <Preferences.h>

namespace {
SonarDisplayPreferences currentPreferences{};
bool preferencesLoaded = false;

// Keep a stored scroll/palette index within the supported choice range.
uint8_t boundedIndex(uint8_t value, uint8_t maximum) {
    // Clamp persisted menu indices so corrupted or newer values cannot select
    // a palette or scroll mode outside the UI's supported option range.
    return value <= maximum ? value : maximum;
}

// Clamp stored alarm thresholds to the corresponding Settings slider range.
uint16_t boundedMeters(uint16_t value, uint16_t minimum, uint16_t maximum) {
    // Keep saved sonar alarm thresholds inside the ranges represented by the
    // settings controls before those values reach alarm comparisons.
    return value < minimum ? minimum : value > maximum ? maximum : value;
}

// Load display-only settings once, retaining defaults if NVS is unavailable.
void loadPreferences() {
    // Load the display-only sonar settings once; missing NVS keys retain the
    // struct defaults and unavailable storage leaves those defaults in place.
    if (preferencesLoaded) return;
    Preferences storage;
    if (storage.begin("flytec", true)) {
        currentPreferences.scrollSpeed = boundedIndex(storage.getUChar("snr_scroll", 1U), 2U);
        currentPreferences.palette = boundedIndex(storage.getUChar("snr_palette", 0U), 3U);
        currentPreferences.echoPings = storage.getBool("snr_arches", true);
        currentPreferences.shallowAlarm = storage.getBool("snr_salarm", false);
        currentPreferences.shallowDepthMeters = boundedMeters(storage.getUShort("snr_sdepth", 1U), 1U, 20U);
        currentPreferences.deepAlarm = storage.getBool("snr_dalarm", false);
        currentPreferences.deepDepthMeters = boundedMeters(storage.getUShort("snr_ddepth", 20U), 1U, 100U);
        storage.end();
    }
    preferencesLoaded = true;
}
} // namespace

// Return a copy of the validated local presentation preferences.
SonarDisplayPreferences sonarDisplayPreferences_get() {
    // Return a value snapshot so callers cannot mutate the shared preference
    // cache without going through the range-clamping setter.
    loadPreferences();
    return currentPreferences;
}

// Replace the in-memory preference snapshot after clamping all selectable values.
void sonarDisplayPreferences_set(const SonarDisplayPreferences &preferences) {
    // Update the RAM cache from the Settings screen after its own NVS write,
    // clamping menu indices and alarm depths to supported display ranges.
    loadPreferences();
    currentPreferences = preferences;
    currentPreferences.scrollSpeed = boundedIndex(currentPreferences.scrollSpeed, 2U);
    currentPreferences.palette = boundedIndex(currentPreferences.palette, 3U);
    currentPreferences.shallowDepthMeters = boundedMeters(currentPreferences.shallowDepthMeters, 1U, 20U);
    currentPreferences.deepDepthMeters = boundedMeters(currentPreferences.deepDepthMeters, 1U, 100U);
}

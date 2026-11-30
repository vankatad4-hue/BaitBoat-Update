#include "sonar_display_preferences.h"

#include <Preferences.h>

namespace {
SonarDisplayPreferences currentPreferences{};
bool preferencesLoaded = false;

uint8_t boundedIndex(uint8_t value, uint8_t maximum) {
    return value <= maximum ? value : maximum;
}

uint16_t boundedMeters(uint16_t value, uint16_t minimum, uint16_t maximum) {
    return value < minimum ? minimum : value > maximum ? maximum : value;
}

void loadPreferences() {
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

SonarDisplayPreferences sonarDisplayPreferences_get() {
    loadPreferences();
    return currentPreferences;
}

void sonarDisplayPreferences_set(const SonarDisplayPreferences &preferences) {
    loadPreferences();
    currentPreferences = preferences;
    currentPreferences.scrollSpeed = boundedIndex(currentPreferences.scrollSpeed, 2U);
    currentPreferences.palette = boundedIndex(currentPreferences.palette, 3U);
    currentPreferences.shallowDepthMeters = boundedMeters(currentPreferences.shallowDepthMeters, 1U, 20U);
    currentPreferences.deepDepthMeters = boundedMeters(currentPreferences.deepDepthMeters, 1U, 100U);
}

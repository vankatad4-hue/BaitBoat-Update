#include "settings_ui.h"
#include "sonar_alert_audio.h"
#include "sonar_display_preferences.h"
#include "bulgarian_keyboard.h"
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <cstring>
#include "display_port.h"
#include "joystick.h"
#include "joystick_calibration_ui.h"
#include "map_source.h"
#include "internet_probe.h"
#include "boat_state.h"
#include "boat_radio.h"
#include "boat_ui.h"
#include "lake_storage.h"
#include "radio_key_store.h"

// Persistent remote preferences are stored in the ESP32 NVS partition.
static Preferences settingsPrefs;
static lv_obj_t *settingsScreen = nullptr;
static lv_obj_t *returnToScreen = nullptr;
static lv_obj_t *ssidArea = nullptr;
static lv_obj_t *passwordArea = nullptr;
static lv_obj_t *keyboard = nullptr;
static lv_obj_t *keyboardLanguage = nullptr;
static uint8_t keyboardLayout = 0;
static lv_obj_t *wifiStatus = nullptr;
static lv_obj_t *scanResults = nullptr;
static lv_obj_t *wifiHotspotSwitch = nullptr;
static lv_obj_t *brightnessSwitch = nullptr;
static lv_obj_t *themeSwitch = nullptr;
static lv_obj_t *timeoutLabel = nullptr;
static lv_obj_t *settingsContent = nullptr;
static lv_obj_t *settingsCategoryButtons[6] = {};
static uint8_t settingsCategoryButtonCount = 0;
static lv_timer_t *wifiScanTimer = nullptr;
static lv_timer_t *wifiConnectTimer = nullptr;
static uint32_t wifiConnectStartedAt = 0;
static lv_obj_t *mapSourceLabel = nullptr;
static lv_obj_t *mapWiFiLabel = nullptr;
static lv_timer_t *mapStatusTimer = nullptr;
static bool wifiScanActive = false;
static bool wifiConnectActive = false;
static bool wifiHotspotEnabled = false;
static bool wifiWasConnected = false;
static char wifiHotspotSsid[33] = {};
static char wifiHotspotPassword[65] = {};
static uint32_t wifiNextRetryAt = 0;
// Sonar preference widgets; values are persisted locally until boat-side sync exists.
static lv_obj_t *sonarRange = nullptr;
static lv_obj_t *sonarGain = nullptr;
static lv_obj_t *sonarSensitivity = nullptr;
static lv_obj_t *sonarNoise = nullptr;
static lv_obj_t *sonarPingRate = nullptr;
static lv_obj_t *sonarScrollSpeed = nullptr;
static lv_obj_t *sonarPalette = nullptr;
static lv_obj_t *sonarFishArches = nullptr;
static lv_obj_t *sonarFishAlarm = nullptr;
static lv_obj_t *sonarShallowAlarm = nullptr;
static lv_obj_t *sonarDeepAlarm = nullptr;
static lv_obj_t *sonarShallowDepth = nullptr;
static lv_obj_t *sonarDeepDepth = nullptr;
static lv_obj_t *sonarStatus = nullptr;
static uint16_t screenTimeoutMinutes = 5;

// GitHub-style document hierarchy: quiet graphite surfaces, restrained borders,
// and a clear blue selection make each settings section easy to scan.
static const lv_color_t BG = lv_color_hex(0x0D1117);
static const lv_color_t PANEL = lv_color_hex(0x161B22);
static const lv_color_t TEXT = lv_color_hex(0xE6EDF3);
static const lv_color_t ACCENT = lv_color_hex(0x1F6FEB);
static const lv_color_t BORDER = lv_color_hex(0x30363D);
static const lv_color_t LINK = lv_color_hex(0x58A6FF);

// Create a consistently styled settings label.
static lv_obj_t *makeLabel(lv_obj_t *parent, const char *value, int x, int y)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, value);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_style_text_color(label, TEXT, LV_PART_MAIN);
    return label;
}

// Render settings page titles like document section headings: bright, concise,
// and visually distinct from the supporting labels below them.
static lv_obj_t *makeSectionTitle(lv_obj_t *parent, const char *value, int x, int y)
{
    lv_obj_t *title = makeLabel(parent, value, x, y);
    lv_obj_set_style_text_color(title, LINK, LV_PART_MAIN);
    return title;
}

// Create a button with a text label and a click callback.
static lv_obj_t *makeButton(lv_obj_t *parent, const char *value, int x, int y,
                            int width, lv_event_cb_t callback)
{
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_set_size(button, width, 42);
    lv_obj_set_pos(button, x, y);
    lv_obj_set_style_bg_color(button, ACCENT, LV_PART_MAIN);
    lv_obj_set_style_radius(button, 8, LV_PART_MAIN);
    lv_obj_set_style_border_width(button, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(button, BORDER, LV_PART_MAIN);
    lv_obj_set_style_text_color(button, TEXT, LV_PART_MAIN);
    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label, value);
    lv_obj_center(label);
    if (callback != nullptr)
        lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, nullptr);
    return button;
}

// Stop asynchronous Wi-Fi UI polling before its labels are deleted.
static void stopWiFiUiTimers(bool clearDeletedWidgets)
{
    if (wifiScanTimer != nullptr)
    {
        lv_timer_del(wifiScanTimer);
        wifiScanTimer = nullptr;
    }
    if (wifiConnectTimer != nullptr)
    {
        lv_timer_del(wifiConnectTimer);
        wifiConnectTimer = nullptr;
    }
    if (mapStatusTimer != nullptr)
    {
        lv_timer_del(mapStatusTimer);
        mapStatusTimer = nullptr;
    }
    if (clearDeletedWidgets) mapWiFiLabel = nullptr;
}

// Cycle the Wi-Fi keyboard through its supported Bulgarian/English layouts.
static void keyboardLanguageEvent(lv_event_t *event){
    if(lv_event_get_code(event)!=LV_EVENT_CLICKED||!keyboard)return;
    keyboardLayout=(keyboardLayout+1U)%3U;
    lv_keyboard_set_mode(keyboard,flytecKeyboardMode(keyboardLayout));
    lv_label_set_text(lv_obj_get_child(keyboardLanguage,0),flytecKeyboardNextLabel(keyboardLayout));
}
// Detach and hide the virtual keyboard while preserving the field's entered text.
static void hideKeyboard()
{
    if (keyboard != nullptr) {
        lv_keyboard_set_textarea(keyboard,nullptr);
        lv_obj_set_hidden(keyboard, true);
    }
    if(keyboardLanguage)lv_obj_set_hidden(keyboardLanguage, true);
    boatUI_refreshMenuNavigationGroup();
}

// Show the LVGL virtual keyboard for the focused Wi-Fi text field.
static void textAreaFocusEvent(lv_event_t *event)
{
    if (lv_event_get_code(event) != LV_EVENT_FOCUSED || keyboard == nullptr)
        return;
    lv_keyboard_set_textarea(keyboard, lv_event_get_target_obj(event));
    lv_obj_set_hidden(keyboard, false);
    if(keyboardLanguage){lv_obj_set_hidden(keyboardLanguage, false);lv_obj_move_foreground(keyboardLanguage);}
    boatUI_refreshMenuNavigationGroup();

}

// Hide the keyboard when its built-in Ready key is pressed.
static void keyboardEvent(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_READY ||
        lv_event_get_code(event) == LV_EVENT_CANCEL)
        hideKeyboard();
}

// Close the topmost Settings interaction: hide an open keyboard first, then on
// the next call stop UI polling and return to the caller while retaining this
// screen for reuse. Return false when Settings is not the active screen.
bool settingsUI_close()
{
    if(!settingsScreen||lv_screen_active()!=settingsScreen)return false;
    if(keyboard&&!lv_obj_is_hidden(keyboard)){hideKeyboard();return true;}
    hideKeyboard();
    stopWiFiUiTimers(false);
    if (returnToScreen != nullptr)
        lv_screen_load(returnToScreen);
    return true;
}
// Route the Settings Back button through the shared keyboard/screen close logic.
static void backEvent(lv_event_t *event){(void)event;settingsUI_close();}

// Save non-secret display preferences in NVS.
static void saveDisplayPreferences()
{
    settingsPrefs.begin("flytec", false);
    settingsPrefs.putBool("backlight", lv_obj_has_state(brightnessSwitch, LV_STATE_CHECKED));
    settingsPrefs.putBool("night", lv_obj_has_state(themeSwitch, LV_STATE_CHECKED));
    settingsPrefs.putUShort("timeout", screenTimeoutMinutes);
    settingsPrefs.end();
}

// Persist the backlight switch and apply the board-supported on/off level.
static void brightnessEvent(lv_event_t *event)
{
    (void)event;
    const bool enabled = lv_obj_has_state(brightnessSwitch, LV_STATE_CHECKED);
    displayPort_setBacklight(enabled);
    saveDisplayPreferences();
}

// Save the selected day/night preference. Full palette switching is a later UI pass.
static void themeEvent(lv_event_t *event)
{
    (void)event;
    saveDisplayPreferences();
}

// Cycle the screen timeout through useful values.
static void timeoutEvent(lv_event_t *event)
{
    (void)event;
    if (screenTimeoutMinutes == 1) screenTimeoutMinutes = 3;
    else if (screenTimeoutMinutes == 3) screenTimeoutMinutes = 5;
    else if (screenTimeoutMinutes == 5) screenTimeoutMinutes = 10;
    else screenTimeoutMinutes = 1;
    char value[48];
    snprintf(value, sizeof(value), "ИЗКЛЮЧВАНЕ СЛЕД: %u min", screenTimeoutMinutes);
    lv_label_set_text(timeoutLabel, value);
    saveDisplayPreferences();
}


// Save the selected profile to Remote NVS. Display preferences apply locally;
// hardware tuning remains stored-only until a Boat-to-sonar settings command exists.
static void saveSonarPreferences()
{
    if (sonarRange == nullptr) return;
    settingsPrefs.begin("flytec", false);
    settingsPrefs.putUChar("snr_range", (uint8_t)lv_dropdown_get_selected(sonarRange));
    settingsPrefs.putUChar("snr_gain", (uint8_t)lv_slider_get_value(sonarGain));
    settingsPrefs.putUChar("snr_sens", (uint8_t)lv_slider_get_value(sonarSensitivity));
    settingsPrefs.putUChar("snr_noise", (uint8_t)lv_dropdown_get_selected(sonarNoise));
    settingsPrefs.putUChar("snr_ping", (uint8_t)lv_dropdown_get_selected(sonarPingRate));
    settingsPrefs.putUChar("snr_scroll", (uint8_t)lv_dropdown_get_selected(sonarScrollSpeed));
    settingsPrefs.putUChar("snr_palette", (uint8_t)lv_dropdown_get_selected(sonarPalette));
    settingsPrefs.putBool("snr_arches", lv_obj_has_state(sonarFishArches, LV_STATE_CHECKED));
    settingsPrefs.putBool("snr_falarm", lv_obj_has_state(sonarFishAlarm, LV_STATE_CHECKED));
    sonarAudio_setFishAlarmEnabled(lv_obj_has_state(sonarFishAlarm, LV_STATE_CHECKED));
    settingsPrefs.putBool("snr_salarm", lv_obj_has_state(sonarShallowAlarm, LV_STATE_CHECKED));
    settingsPrefs.putBool("snr_dalarm", lv_obj_has_state(sonarDeepAlarm, LV_STATE_CHECKED));
    settingsPrefs.putUShort("snr_sdepth", (uint16_t)lv_slider_get_value(sonarShallowDepth));
    settingsPrefs.putUShort("snr_ddepth", (uint16_t)lv_slider_get_value(sonarDeepDepth));
    settingsPrefs.end();
    SonarDisplayPreferences display{};
    display.scrollSpeed = (uint8_t)lv_dropdown_get_selected(sonarScrollSpeed);
    display.palette = (uint8_t)lv_dropdown_get_selected(sonarPalette);
    display.echoPings = lv_obj_has_state(sonarFishArches, LV_STATE_CHECKED);
    display.shallowAlarm = lv_obj_has_state(sonarShallowAlarm, LV_STATE_CHECKED);
    display.shallowDepthMeters = (uint16_t)lv_slider_get_value(sonarShallowDepth);
    display.deepAlarm = lv_obj_has_state(sonarDeepAlarm, LV_STATE_CHECKED);
    display.deepDepthMeters = (uint16_t)lv_slider_get_value(sonarDeepDepth);
    sonarDisplayPreferences_set(display);
    if (sonarStatus) lv_label_set_text(sonarStatus, "ЛОКАЛНИЯТ ИЗГЛЕД Е ПРИЛОЖЕН; НАСТРОЙКИТЕ НА ХАРДУЕРА НЕ СЕ ИЗПРАЩАТ.");
}

// Persist/apply a local sonar-display preference after a widget changes.
static void sonarPreferenceChanged(lv_event_t *event)
{
    (void)event;
    saveSonarPreferences();
}

// Create and register a bounded integer slider for local sonar preferences.
static lv_obj_t *makeSonarSlider(lv_obj_t *parent, const char *caption, int y,
                                 int minValue, int maxValue, int initial,
                                 lv_obj_t **store)
{
    makeLabel(parent, caption, 12, y);
    lv_obj_t *slider = lv_slider_create(parent);
    lv_obj_set_pos(slider, 250, y - 2);
    lv_obj_set_size(slider, 230, 18);
    lv_slider_set_range(slider, minValue, maxValue);
    lv_slider_set_value(slider, initial, LV_ANIM_OFF);
    // Persist once when the user releases the slider, not on every drag sample.
    lv_obj_add_event_cb(slider, sonarPreferenceChanged, LV_EVENT_RELEASED, nullptr);
    *store = slider;
    return slider;
}

// Create and register a selectable local sonar preference list.
static lv_obj_t *makeSonarDropdown(lv_obj_t *parent, const char *caption, int y,
                                   const char *options, uint16_t selected,
                                   lv_obj_t **store)
{
    makeLabel(parent, caption, 12, y + 5);
    lv_obj_t *dropdown = lv_dropdown_create(parent);
    lv_obj_set_pos(dropdown, 250, y);
    lv_obj_set_size(dropdown, 230, 34);
    lv_dropdown_set_options(dropdown, options);
    lv_dropdown_set_selected(dropdown, selected);
    lv_obj_add_event_cb(dropdown, sonarPreferenceChanged, LV_EVENT_VALUE_CHANGED, nullptr);
    *store = dropdown;
    return dropdown;
}

// Create and register a local sonar display/alarm preference switch.
static lv_obj_t *makeSonarSwitch(lv_obj_t *parent, const char *caption, int y,
                                 bool enabled, lv_obj_t **store)
{
    makeLabel(parent, caption, 12, y + 3);
    lv_obj_t *sw = lv_switch_create(parent);
    lv_obj_set_pos(sw, 250, y);
    if (enabled) lv_obj_add_state(sw, LV_STATE_CHECKED);
    lv_obj_add_event_cb(sw, sonarPreferenceChanged, LV_EVENT_VALUE_CHANGED, nullptr);
    *store = sw;
    return sw;
}

// Build a broad sonar configuration profile. Exact available controls depend on
// the eventual CHIRP sonar module; these settings are stored but not yet transmitted.
static void buildSonarSection(lv_obj_t *parent)
{
    settingsPrefs.begin("flytec", true);
    const uint8_t range = settingsPrefs.getUChar("snr_range", 2);
    const uint8_t gain = settingsPrefs.getUChar("snr_gain", 55);
    const uint8_t sensitivity = settingsPrefs.getUChar("snr_sens", 60);
    const uint8_t noise = settingsPrefs.getUChar("snr_noise", 1);
    const uint8_t ping = settingsPrefs.getUChar("snr_ping", 1);
    const uint8_t scroll = settingsPrefs.getUChar("snr_scroll", 1);
    const uint8_t palette = settingsPrefs.getUChar("snr_palette", 0);
    const bool arches = settingsPrefs.getBool("snr_arches", true);
    const bool fishAlarm = settingsPrefs.getBool("snr_falarm", false);
    const bool shallowAlarm = settingsPrefs.getBool("snr_salarm", false);
    const bool deepAlarm = settingsPrefs.getBool("snr_dalarm", false);
    const uint16_t shallowDepth = settingsPrefs.getUShort("snr_sdepth", 1);
    const uint16_t deepDepth = settingsPrefs.getUShort("snr_ddepth", 20);
    settingsPrefs.end();
    SonarDisplayPreferences display{};
    display.scrollSpeed = scroll;
    display.palette = palette;
    display.echoPings = arches;
    display.shallowAlarm = shallowAlarm;
    display.shallowDepthMeters = shallowDepth;
    display.deepAlarm = deepAlarm;
    display.deepDepthMeters = deepDepth;
    sonarDisplayPreferences_set(display);
    sonarAudio_setFishAlarmEnabled(fishAlarm);

    makeSectionTitle(parent, "НАСТРОЙКИ НА СОНАРА", 12, 8);
    makeLabel(parent, "ДЪЛБОЧИНА / ОБРАБОТКА", 12, 38);
    makeSonarDropdown(parent, "МАКСИМАЛНА ДЪЛБОЧИНА", 65,
        "Авто\n5 m\n10 m\n20 m\n30 m\n50 m\n100 m", range, &sonarRange);
    makeSonarSlider(parent, "УСИЛВАНЕ", 112, 0, 100, gain, &sonarGain);
    makeSonarSlider(parent, "ЧУВСТВИТЕЛНОСТ ЗА РИБА", 153, 0, 100, sensitivity, &sonarSensitivity);
    makeSonarDropdown(parent, "ПОТИСКАНЕ НА ШУМА", 194,
        "Изкл.\nНиско\nСредно\nВисоко", noise, &sonarNoise);
    makeSonarDropdown(parent, "ЧЕСТОТА НА ИЗПРАЩАНЕ", 235,
        "Ниско\nНормално\nВисоко\nАвто", ping, &sonarPingRate);
    makeSonarDropdown(parent, "СКОРОСТ НА ЕХОГРАМАТА", 276,
        "Бавно\nНормално\nБързо", scroll, &sonarScrollSpeed);
    makeSonarDropdown(parent, "ЦВЕТОВА ПАЛИТРА", 317,
        "Класическа\nВисок контраст\nСива\nНощ", palette, &sonarPalette);

    makeLabel(parent, "ИЗОБРАЖЕНИЕ / АЛАРМИ", 12, 365);
    makeSonarSwitch(parent, "ПОКАЗВАЙ ЕХО-ПИНГОВЕ (БЕЗ АЗИМУТ)", 397, arches, &sonarFishArches);
    makeSonarSwitch(parent, "АЛАРМА ЗА РИБА", 438, fishAlarm, &sonarFishAlarm);
    makeSonarSwitch(parent, "АЛАРМА ЗА ПЛИТКО", 479, shallowAlarm, &sonarShallowAlarm);
    makeSonarSlider(parent, "ПРАГ ЗА ПЛИТКО (m)", 520, 1, 20, shallowDepth, &sonarShallowDepth);
    makeSonarSwitch(parent, "АЛАРМА ЗА ДЪЛБОКО", 561, deepAlarm, &sonarDeepAlarm);
    makeSonarSlider(parent, "ПРАГ ЗА ДЪЛБОКО (m)", 602, 1, 100, deepDepth, &sonarDeepDepth);
    sonarStatus = makeLabel(parent, "ЦВЯТ/СКОРОСТ/ПИНГОВЕ СЕ ПРИЛАГАТ ЛОКАЛНО; ХАРДУЕРНИТЕ НАСТРОЙКИ СА САМО ЗАПИСАНИ.", 12, 650);
}

// Poll an asynchronous Wi-Fi scan without blocking LVGL touch and display updates.
static void wifiScanPoll(lv_timer_t *timer)
{
    const int result = WiFi.scanComplete();
    if (result == WIFI_SCAN_RUNNING) return;
    wifiScanActive = false;
    if (wifiScanTimer != nullptr) { lv_timer_del(wifiScanTimer); wifiScanTimer = nullptr; }
    if (result == WIFI_SCAN_FAILED)
    {
        if (wifiStatus) lv_label_set_text(wifiStatus, "СКАНИРАНЕТО НЕ УСПЯ. ВЪВЕДИ SSID РЪЧНО.");
        WiFi.scanDelete();
        if (!wifiHotspotEnabled) WiFi.mode(WIFI_OFF);
        (void)timer;
        return;
    }
    String output;
    const int shown = result > 8 ? 8 : result;
    for (int i = 0; i < shown; ++i)
        output += String(i + 1) + ". " + WiFi.SSID(i) + " (" + String(WiFi.RSSI(i)) + " dBm)\n";
    if (result == 0) output = "НЕ СА НАМЕРЕНИ МРЕЖИ. ВЪВЕДИ SSID РЪЧНО.";
    else output += "ИЗБЕРИ ИЛИ ВЪВЕДИ ИМЕТО В ПОЛЕТО SSID.";
    if (scanResults) lv_label_set_text(scanResults, output.c_str());
    if (wifiStatus) lv_label_set_text(wifiStatus, "СКАНИРАНЕТО ЗАВЪРШИ.");
    WiFi.scanDelete();
    // Return the radio to low-power OFF when scanning was requested without hotspot use.
    if (!wifiHotspotEnabled) WiFi.mode(WIFI_OFF);
    (void)timer;
}

// Start or resume a nonblocking station scan and schedule result polling.
static void scanWiFiEvent(lv_event_t *event)
{
    (void)event;
    if (wifiScanTimer != nullptr) return;
    if (wifiStatus) lv_label_set_text(wifiStatus, "СКАНИРАНЕ НА WI-FI МРЕЖИ...");
    if (wifiScanActive)
    {
        // Category was hidden while scan continued; resume polling the existing scan.
        wifiScanTimer = lv_timer_create(wifiScanPoll, 250, nullptr);
        return;
    }
    WiFi.scanDelete(); // Clear old scan results before starting a new asynchronous scan.
    WiFi.mode(WIFI_STA);
    const int result = WiFi.scanNetworks(true, true);
    if (result == WIFI_SCAN_FAILED)
    {
        if (wifiStatus) lv_label_set_text(wifiStatus, "СКАНИРАНЕТО НЕ МОЖЕ ДА СТАРТИРА.");
        if (!wifiHotspotEnabled) WiFi.mode(WIFI_OFF);
        return;
    }
    wifiScanActive = (result == WIFI_SCAN_RUNNING);
    wifiScanTimer = lv_timer_create(wifiScanPoll, 250, nullptr);
}

// Update connection feedback and stop polling on success or the 20 s deadline.
static void wifiConnectPoll(lv_timer_t *timer)
{
    if (WiFi.status() == WL_CONNECTED)
    {
        wifiConnectActive = false;
        wifiNextRetryAt = 0;
        if (wifiStatus) lv_label_set_text(wifiStatus, "HOTSPOT Е СВЪРЗАН; ИНТЕРНЕТЪТ ЗАВИСИ ОТ ТЕЛЕФОНА.");
        lv_timer_del(timer);
        wifiConnectTimer = nullptr;
        return;
    }
    if ((uint32_t)(millis() - wifiConnectStartedAt) >= 20000U)
    {
        wifiConnectActive = false;
        if (wifiStatus) lv_label_set_text(wifiStatus, "HOTSPOT НЕ Е НАМЕРЕН. ПРОВЕРИ SSID / ПАРОЛАТА.");
        lv_timer_del(timer);
        wifiConnectTimer = nullptr;
    }
}

// Begin a station connection to the configured phone hotspot without waiting
// for association; an LVGL timer reports the result without blocking touch/UI.
static void beginPhoneHotspot(const char *ssid, const char *password)
{
    (void)internetProbe_begin();
    internetProbe_reset();
    snprintf(wifiHotspotSsid, sizeof(wifiHotspotSsid), "%s", ssid ? ssid : "");
    snprintf(wifiHotspotPassword, sizeof(wifiHotspotPassword), "%s", password ? password : "");
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(wifiHotspotSsid, wifiHotspotPassword);
    wifiConnectStartedAt = millis();
    wifiNextRetryAt = wifiConnectStartedAt + 15000U;
    wifiConnectActive = true;
    if (wifiStatus) lv_label_set_text(wifiStatus, "СВЪРЗВАНЕ КЪМ ТЕЛЕФОННИЯ HOTSPOT...");
    if (wifiStatus && wifiConnectTimer == nullptr)
        wifiConnectTimer = lv_timer_create(wifiConnectPoll, 500, nullptr);
}

// Persist whether this saved network is the phone hotspot used for internet.
// Disabling it powers down station Wi-Fi but keeps credentials for later use.
static void wifiHotspotSwitchEvent(lv_event_t *event)
{
    (void)event;
    const bool enabled = wifiHotspotSwitch &&
        lv_obj_has_state(wifiHotspotSwitch, LV_STATE_CHECKED);
    if (!enabled)
    {
        wifiHotspotEnabled = false;
        settingsPrefs.begin("flytec", false);
        settingsPrefs.putBool("wifi_hotspot", false);
        settingsPrefs.end();
        wifiConnectActive = false;
        wifiNextRetryAt = 0;
        memset(wifiHotspotPassword, 0, sizeof(wifiHotspotPassword));
        internetProbe_reset();
        if (wifiConnectTimer) { lv_timer_del(wifiConnectTimer); wifiConnectTimer = nullptr; }
        WiFi.setAutoReconnect(false);
        WiFi.mode(WIFI_OFF);
        if (wifiStatus) lv_label_set_text(wifiStatus, "ТЕЛЕФОННИЯТ HOTSPOT Е ИЗКЛЮЧЕН.");
        return;
    }

    const char *ssid = ssidArea ? lv_textarea_get_text(ssidArea) : nullptr;
    const char *password = passwordArea ? lv_textarea_get_text(passwordArea) : nullptr;
    if (!ssid || !ssid[0])
    {
        lv_obj_clear_state(wifiHotspotSwitch, LV_STATE_CHECKED);
        if (wifiStatus) lv_label_set_text(wifiStatus, "ВЪВЕДИ SSID НА ТЕЛЕФОННИЯ HOTSPOT ПЪРВО.");
        return;
    }

    settingsPrefs.begin("flytec", false);
    settingsPrefs.putString("wifi_ssid", ssid);
    settingsPrefs.putString("wifi_pass", password ? password : "");
    settingsPrefs.putBool("wifi_hotspot", true);
    settingsPrefs.end();
    wifiHotspotEnabled = true;
    beginPhoneHotspot(ssid, password);
}

// Save the entered hotspot credentials and begin an asynchronous station join.
static void connectWiFiEvent(lv_event_t *event)
{
    (void)event;
    const char *ssid = lv_textarea_get_text(ssidArea);
    const char *password = lv_textarea_get_text(passwordArea);
    if (!ssid || !ssid[0])
    {
        if (wifiStatus) lv_label_set_text(wifiStatus, "ПЪРВО ВЪВЕДИ ИМЕ НА МРЕЖА.");
        return;
    }
    if (wifiConnectTimer) { lv_timer_del(wifiConnectTimer); wifiConnectTimer = nullptr; }
    settingsPrefs.begin("flytec", false);
    settingsPrefs.putString("wifi_ssid", ssid);
    settingsPrefs.putString("wifi_pass", password ? password : "");
    settingsPrefs.putBool("wifi_hotspot", true);
    settingsPrefs.end();
    wifiHotspotEnabled = true;
    if (wifiHotspotSwitch) lv_obj_add_state(wifiHotspotSwitch, LV_STATE_CHECKED);
    beginPhoneHotspot(ssid, password);
}

// Build the hotspot credentials, scan/connect actions, and live status controls.
static void buildWiFiSection(lv_obj_t *parent)
{
    makeSectionTitle(parent, "ИНТЕРНЕТ ПРЕЗ ТЕЛЕФОНЕН HOTSPOT", 18, 12);
    makeLabel(parent, "HOTSPOT ИЛИ ДРУГА WI-FI МРЕЖА", 18, 38);
    makeLabel(parent, "ИМЕ НА МРЕЖАТА (SSID)", 18, 66);
    ssidArea = lv_textarea_create(parent);
    lv_obj_set_pos(ssidArea, 18, 90);
    lv_obj_set_size(ssidArea, 330, 44);
    lv_textarea_set_one_line(ssidArea, true);
    lv_textarea_set_max_length(ssidArea, 32);
    lv_textarea_set_placeholder_text(ssidArea, "ВЪВЕДИ ИМЕ НА WI-FI");
    lv_obj_add_event_cb(ssidArea, textAreaFocusEvent, LV_EVENT_FOCUSED, nullptr);

    makeLabel(parent, "ПАРОЛА", 18, 142);
    passwordArea = lv_textarea_create(parent);
    lv_obj_set_pos(passwordArea, 18, 166);
    lv_obj_set_size(passwordArea, 330, 44);
    lv_textarea_set_one_line(passwordArea, true);
    lv_textarea_set_max_length(passwordArea, 64);
    lv_textarea_set_password_mode(passwordArea, true);
    lv_textarea_set_placeholder_text(passwordArea, "ВЪВЕДИ WI-FI ПАРОЛА");
    lv_obj_add_event_cb(passwordArea, textAreaFocusEvent, LV_EVENT_FOCUSED, nullptr);

    makeButton(parent, "СКАНИРАЙ", 370, 90, 120, scanWiFiEvent);
    makeButton(parent, "СВЪРЖИ", 370, 166, 120, connectWiFiEvent);
    wifiStatus = makeLabel(parent, wifiConnectActive ? "СВЪРЗВАНЕ КЪМ ТЕЛЕФОННИЯ HOTSPOT..." :
                           (WiFi.status() == WL_CONNECTED ? "HOTSPOT Е СВЪРЗАН; ИНТЕРНЕТЪТ ЗАВИСИ ОТ ТЕЛЕФОНА." :
                            (wifiHotspotEnabled ? "HOTSPOT Е ЗАПАЗЕН; ИЗЧАКВА СЕ ВРЪЗКА." : "WI-FI Е ИЗКЛЮЧЕН.")), 18, 220);
    scanResults = makeLabel(parent, "ТУК ЩЕ СЕ ПОЯВЯТ ОТКРИТИТЕ МРЕЖИ.", 18, 250);
    makeLabel(parent, "АВТОСВЪРЗВАНЕ КЪМ ТЕЛЕФОНЕН HOTSPOT", 18, 300);
    wifiHotspotSwitch = lv_switch_create(parent);
    lv_obj_set_pos(wifiHotspotSwitch, 430, 290);
    if (wifiHotspotEnabled) lv_obj_add_state(wifiHotspotSwitch, LV_STATE_CHECKED);
    lv_obj_add_event_cb(wifiHotspotSwitch, wifiHotspotSwitchEvent, LV_EVENT_VALUE_CHANGED, nullptr);
    makeLabel(parent, "WI-FI ВРЪЗКАТА НЕ ГАРАНТИРА МОБИЛНИ ДАННИ.", 18, 335);

    if (keyboard == nullptr)
    {
        keyboard = lv_keyboard_create(settingsScreen);
        lv_obj_set_size(keyboard, 800, 205);
        lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
        flytecInstallBulgarianKeyboard(keyboard);
        lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);
        keyboardLanguage=makeButton(settingsScreen,"EN / БГ",660,230,130,keyboardLanguageEvent);
        lv_obj_set_hidden(keyboardLanguage, true);
        lv_obj_add_event_cb(keyboard, keyboardEvent, LV_EVENT_READY, nullptr);
        lv_obj_add_event_cb(keyboard, keyboardEvent, LV_EVENT_CANCEL, nullptr);
    }
    lv_obj_set_hidden(keyboard, true);
    // Reattach polls when the category is revisited after timers were stopped.
    if (wifiScanActive && wifiScanTimer == nullptr) wifiScanTimer = lv_timer_create(wifiScanPoll, 250, nullptr);
    if (wifiConnectActive && wifiConnectTimer == nullptr) wifiConnectTimer = lv_timer_create(wifiConnectPoll, 500, nullptr);
}

// Build board-supported backlight and stored-only theme/timeout preferences.
static void buildDisplaySection(lv_obj_t *parent)
{
    makeSectionTitle(parent, "ДИСПЛЕЙ", 18, 12);
    makeLabel(parent, "ПОДСВЕТКА", 18, 62);
    brightnessSwitch = lv_switch_create(parent);
    lv_obj_set_pos(brightnessSwitch, 250, 52);
    lv_obj_add_event_cb(brightnessSwitch, brightnessEvent, LV_EVENT_VALUE_CHANGED, nullptr);
    makeLabel(parent, "ТЕКУЕЩАТА CH422G КОНФИГУРАЦИЯ ПОДДЪРЖА САМО ВКЛ./ИЗКЛ.", 18, 105);
    makeLabel(parent, "ПРОМЯНА НА ЯРКОСТТА ИЗИСКВА PWM ПОДСВЕТКА.", 18, 132);

    makeLabel(parent, "НОЩЕН РЕЖИМ (ЗАПАЗВА СЕ; ПРЕВКЛЮЧВАНЕТО ПРЕДСТОИ)", 18, 185);
    themeSwitch = lv_switch_create(parent);
    lv_obj_set_pos(themeSwitch, 250, 175);
    lv_obj_add_event_cb(themeSwitch, themeEvent, LV_EVENT_VALUE_CHANGED, nullptr);
    timeoutLabel = makeLabel(parent, "ИЗКЛЮЧВАНЕ СЛЕД: 5 мин. (ЗАПАЗЕНО; АВТОМАТИЧНОТО ЗАТЪМНЯВАНЕ НЕ Е АКТИВНО)", 18, 245);
    makeButton(parent, "ПРОМЕНИ ВРЕМЕТО", 18, 280, 190, timeoutEvent);
}

// Show current software/resource, SD, radio, key-provisioning and STOP state.
// These diagnostics do not claim physical radio, interlock or actuator acceptance.
static void buildDiagnosticsSection(lv_obj_t *parent){
    makeSectionTitle(parent,"СИСТЕМНА ДИАГНОСТИКА",18,12);
    char text[180];
    snprintf(text,sizeof(text),"RAM: %lu B | PSRAM: %lu B",(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getFreePsram());
    makeLabel(parent,text,18,55);
    snprintf(text,sizeof(text),"SD: %s | ЕЗЕРО: %02u",lakeStorage_ready()?"ГОТОВА":"НЯМА",(unsigned)lakeStorage_active()+1);
    makeLabel(parent,text,18,90);
    snprintf(text,sizeof(text),"nRF: %s | LoRa: %s",boatRadio_primaryConnected()?"OK":"--",boatRadio_backupConnected()?"OK":"--");
    makeLabel(parent,text,18,125);
    uint8_t key[32]={};bool provisioned=radioKey_get(key);volatile uint8_t *wipe=key;for(size_t i=0;i<sizeof(key);++i)wipe[i]=0;
    makeLabel(parent,provisioned?"КЛЮЧ: НАЛИЧЕН":"КЛЮЧ: НЕ Е ПРОВИЗИРАН — TX БЛОКИРАН",18,160);
    snprintf(text,sizeof(text),"ACK: %u | STOP: %s",(unsigned)boatRadio_pendingCommandAcks(),boatState.emergencyStopConfirmed?(boatState.emergencyStop?"АКТИВЕН":"ОСВОБОДЕН"):"НЕПОТВЪРДЕН");
    makeLabel(parent,text,18,195);
    makeLabel(parent,"РАЗРАБОТКА VER029 / НЕ Е ОСВОБОДЕНА",18,230);
    makeLabel(parent,"ДАННИ ПРИ ОТВАРЯНЕ НА ЕКРАНА",18,270);
}

// ------------------ CONTROLS SETTINGS ------------------
static lv_obj_t *controlDeadZoneSlider = nullptr;
static lv_obj_t *controlDeadZoneLabel = nullptr;
static lv_obj_t *controlLayoutLabel = nullptr;
static lv_obj_t *controlOverrideLabel = nullptr;

// Change tank/steering joystick layout only while inputs are valid and neutral.
static void layoutSettingsEvent(lv_event_t *event)
{
    (void)event;
    const JoystickSnapshot snap=joystick_getSnapshot();
    if(!snap.readingsValid || !snap.neutral){
        lv_label_set_text(controlLayoutLabel,"ЦЕНТРИРАЙ СТИКОВЕТЕ. СХЕМАТА НЕ Е ПРОМЕНЕНА.");
        return;
    }
    joystick_setLayout(joystick_getLayout()==CONTROL_TANK?CONTROL_STEERING:CONTROL_TANK);
    lv_label_set_text(controlLayoutLabel,joystick_getLayout()==CONTROL_TANK?"СХЕМА: ТАНК":"СХЕМА: КОРМИЛО");
}
// Toggle the local joystick override policy and refresh its label.
static void overrideSettingsEvent(lv_event_t *event)
{
    (void)event;
    joystick_setAutopilotOverride(joystick_getAutopilotOverride()==OVERRIDE_TEMPORARY?OVERRIDE_TO_MANUAL:OVERRIDE_TEMPORARY);
    lv_label_set_text(controlOverrideLabel,joystick_getAutopilotOverride()==OVERRIDE_TEMPORARY?"ОВЕРРАЙД: ВРЕМЕНЕН":"ОВЕРРАЙД: РЪЧЕН РЕЖИМ");
}
// Apply a released dead-zone slider value through the joystick calibration API.
static void controlDeadZoneEvent(lv_event_t *event)
{
    (void)event;
    const int value=lv_slider_get_value(controlDeadZoneSlider);
    joystick_setDeadZone(value);
    char label[64]; snprintf(label,sizeof(label),"МЪРТВА ЗОНА: %d ADC единици",value);
    lv_label_set_text(controlDeadZoneLabel,label);
}
// Open joystick calibration and return to the screen that launched Settings.
static void openCalibrationEvent(lv_event_t *event)
{
    (void)event;
    joystickCalibrationUI_open(returnToScreen);
}
// Build safe local joystick layout, override, dead-zone and calibration controls.
static void buildControlsSection(lv_obj_t *parent)
{
    makeSectionTitle(parent,"СТИКОВЕ / УПРАВЛЕНИЕ",12,12);
    controlLayoutLabel=makeLabel(parent,joystick_getLayout()==CONTROL_TANK?"СХЕМА: ТАНК":"СХЕМА: КОРМИЛО",12,54);
    makeButton(parent,"СМЕНИ СХЕМА",340,48,180,layoutSettingsEvent);
    controlOverrideLabel=makeLabel(parent,joystick_getAutopilotOverride()==OVERRIDE_TEMPORARY?"ОВЕРРАЙД: ВРЕМЕНЕН":"ОВЕРРАЙД: РЪЧЕН РЕЖИМ",12,105);
    makeButton(parent,"СМЕНИ ОВЕРРАЙД",340,98,180,overrideSettingsEvent);
    JoystickSnapshot snap=joystick_getSnapshot();
    makeLabel(parent,"МЪРТВА ЗОНА",12,158);
    controlDeadZoneSlider=lv_slider_create(parent);
    lv_obj_set_pos(controlDeadZoneSlider,220,156);
    lv_obj_set_size(controlDeadZoneSlider,300,24);
    lv_slider_set_range(controlDeadZoneSlider,10,120);
    lv_slider_set_value(controlDeadZoneSlider,snap.calibration.deadZone,LV_ANIM_OFF);
    lv_obj_add_event_cb(controlDeadZoneSlider,controlDeadZoneEvent,LV_EVENT_RELEASED,nullptr);
    char label[64];snprintf(label,sizeof(label),"МЪРТВА ЗОНА: %d ADC единици",snap.calibration.deadZone);
    controlDeadZoneLabel=makeLabel(parent,label,12,194);
    makeLabel(parent,"КАЛИБРИРАНЕТО ИЗИСКВА ПОТВЪРДЕН STOP. МОТОРИТЕ СА БЛОКИРАНИ.",12,240);
    makeButton(parent,"ОТВОРИ КАЛИБРИРАНЕ",12,282,220,openCalibrationEvent);
}

// Refresh connectivity/probe status while the implemented OSM ONLINE/AUTO/OFFLINE
// selector remains independent from the display-only hotspot diagnostics.
static void refreshMapConnectivityStatus(lv_timer_t *timer)
{
    (void)timer;
    if (!mapWiFiLabel) return;
    if (WiFi.status() != WL_CONNECTED) {
        lv_label_set_text(mapWiFiLabel, "HOTSPOT: НЕ Е СВЪРЗАН | ИНТЕРНЕТ: НЯМА ВРЪЗКА");
        return;
    }
    const InternetProbeState probe = internetProbe_getState();
    const char *status = probe == INTERNET_PROBE_REACHABLE ? "ИНТЕРНЕТ: ДА" :
                         probe == INTERNET_PROBE_UNREACHABLE ? "ИНТЕРНЕТ: НЕ" :
                         "ИНТЕРНЕТ: ПРОВЕРКА";
    char label[80];
    snprintf(label, sizeof(label), "HOTSPOT: СВЪРЗАН | %s", status);
    lv_label_set_text(mapWiFiLabel, label);
}
// Advance and display the persisted AUTO/ONLINE/OFFLINE map-source selection.
static void mapSourceCycleEvent(lv_event_t *event)
{
    (void)event;
    mapSource_nextMode();
    if (mapSourceLabel) {
        const char *mode = mapSource_modeLabel(mapSource_getMode());
        lv_label_set_text(mapSourceLabel, mode);
    }
}
// Build map source controls and periodic hotspot/internet reachability status.
static void buildMapSection(lv_obj_t *parent)
{
    makeSectionTitle(parent, "ИЗТОЧНИК НА КАРТАТА", 18, 12);
    makeLabel(parent, "РЕЖИМ:", 18, 62);
    mapSourceLabel = makeLabel(parent, mapSource_modeLabel(mapSource_getMode()), 250, 62);
    mapWiFiLabel = makeLabel(parent, "HOTSPOT: ПРОВЕРКА | ИНТЕРНЕТ: ПРОВЕРКА", 18, 350);
    refreshMapConnectivityStatus(nullptr);
    if (mapStatusTimer) lv_timer_del(mapStatusTimer);
    mapStatusTimer = lv_timer_create(refreshMapConnectivityStatus, 2000, nullptr);
    makeButton(parent, "AUTO / ONLINE / OFFLINE", 18, 105, 310, mapSourceCycleEvent);
    makeLabel(parent, "AUTO ИЗПОЛЗВА OSM ПРЕЗ ИНТЕРНЕТ; ИНАЧЕ SD.", 18, 165);
    makeLabel(parent, "ONLINE ИЗИСКВА WI-FI, GPS UTC, ИНТЕРНЕТ И TLS.", 18, 198);
    makeLabel(parent, "OFFLINE ИЗПОЛЗВА ПАКЕТ ОТ SD КАРТА.", 18, 231);
    makeLabel(parent, "OSM ПЛОЧКИ: БЕЗ API КЛЮЧ; АТРИБУЦИЯ Е ВЪРХУ КАРТАТА.", 18, 275);
    makeLabel(parent, "ИНТЕРНЕТ ПРЕЗ ТЕЛЕФОННИЯ HOTSPOT ЗАВИСИ ОТ ТЕЛЕФОНА.", 18, 310);
}

// Switch the right-hand settings panel when a category is selected.
static void categoryEvent(lv_event_t *event)
{
    if (lv_event_get_code(event) != LV_EVENT_CLICKED || settingsContent == nullptr)
        return;
    const char *category = static_cast<const char *>(lv_event_get_user_data(event));
    static const char *const categoryKeys[] = {
        "WIFI", "ДИСПЛЕЙ", "CONTROLS", "SONAR", "MAP", "SYSTEM"};
    for (uint8_t i = 0; i < settingsCategoryButtonCount; ++i)
    {
        const bool selected = strcmp(category, categoryKeys[i]) == 0;
        lv_obj_set_style_bg_color(settingsCategoryButtons[i], selected ? ACCENT : BG, LV_PART_MAIN);
        lv_obj_set_style_border_color(settingsCategoryButtons[i], selected ? LINK : BORDER, LV_PART_MAIN);
        lv_obj_set_style_border_width(settingsCategoryButtons[i], selected ? 2 : 1, LV_PART_MAIN);
    }
    hideKeyboard();
    stopWiFiUiTimers(true);
    lv_obj_clean(settingsContent);
    ssidArea = nullptr;
    passwordArea = nullptr;
    wifiStatus = nullptr;
    scanResults = nullptr;
    wifiHotspotSwitch = nullptr;
    sonarRange = sonarGain = sonarSensitivity = sonarNoise = nullptr;
    sonarPingRate = sonarScrollSpeed = sonarPalette = nullptr;
    sonarFishArches = sonarFishAlarm = sonarShallowAlarm = sonarDeepAlarm = nullptr;
    sonarShallowDepth = sonarDeepDepth = sonarStatus = nullptr;
    if (strcmp(category, "WIFI") == 0)
    {
        buildWiFiSection(settingsContent);
        settingsPrefs.begin("flytec", true);
        const String savedSsid = settingsPrefs.getString("wifi_ssid", "");
        const String savedPass = settingsPrefs.getString("wifi_pass", "");
        wifiHotspotEnabled = settingsPrefs.getBool("wifi_hotspot", false);
        settingsPrefs.end();
        lv_textarea_set_text(ssidArea, savedSsid.c_str());
        lv_textarea_set_text(passwordArea, savedPass.c_str());
        if (wifiHotspotEnabled) lv_obj_add_state(wifiHotspotSwitch, LV_STATE_CHECKED);
    }
    else if (strcmp(category, "ДИСПЛЕЙ") == 0)
    {
        buildDisplaySection(settingsContent);
        settingsPrefs.begin("flytec", true);
        const bool backlightOn = settingsPrefs.getBool("backlight", true);
        const bool nightMode = settingsPrefs.getBool("night", false);
        screenTimeoutMinutes = settingsPrefs.getUShort("timeout", 5);
        settingsPrefs.end();
        if (backlightOn) lv_obj_add_state(brightnessSwitch, LV_STATE_CHECKED);
        else lv_obj_clear_state(brightnessSwitch, LV_STATE_CHECKED);
        if (nightMode) lv_obj_add_state(themeSwitch, LV_STATE_CHECKED);
        else lv_obj_clear_state(themeSwitch, LV_STATE_CHECKED);
        // The text is UTF-8 Bulgarian; reserve enough bytes for its full copy.
        char timeoutText[160];
        snprintf(timeoutText, sizeof(timeoutText),
                 "ИЗКЛЮЧВАНЕ СЛЕД: %u min (настройката е запазена; затъмняването не е активно)",
                 static_cast<unsigned>(screenTimeoutMinutes));
        lv_label_set_text(timeoutLabel, timeoutText);
        displayPort_setBacklight(backlightOn);
    }
    else if (strcmp(category, "CONTROLS") == 0)
        buildControlsSection(settingsContent);
    else if (strcmp(category, "SONAR") == 0)
        buildSonarSection(settingsContent);
    else if (strcmp(category, "MAP") == 0)
        buildMapSection(settingsContent);
    else
        buildDiagnosticsSection(settingsContent);
    boatUI_refreshMenuNavigationGroup();
}

// Create a navigation button, style it as the initial Wi-Fi category, retain
// it for selection highlighting, and attach its persistent category key.
static void makeCategoryButton(lv_obj_t *parent, const char *title, const char *category, int y)
{
    lv_obj_t *button = makeButton(parent, title, 8, y, 145, nullptr);
    const bool selected = strcmp(category, "WIFI") == 0;
    lv_obj_set_style_bg_color(button, selected ? ACCENT : BG, LV_PART_MAIN);
    lv_obj_set_style_border_color(button, selected ? LINK : BORDER, LV_PART_MAIN);
    lv_obj_set_style_border_width(button, selected ? 2 : 1, LV_PART_MAIN);
    lv_obj_set_style_radius(button, 6, LV_PART_MAIN);
    if (settingsCategoryButtonCount < 6)
        settingsCategoryButtons[settingsCategoryButtonCount++] = button;
    lv_obj_add_event_cb(button, categoryEvent, LV_EVENT_CLICKED, const_cast<char *>(category));
}

// Open or reuse the Settings screen, load persisted preferences, and attach
// category controls. Reusing the screen preserves its current widgets; any
// paused Wi-Fi/map polling timers are restarted only for still-visible UI.
void settingsUI_open(lv_obj_t *returnScreen)
{
    returnToScreen = returnScreen;
    // Reuse the settings screen: this also keeps the virtual keyboard parent valid
    // and prevents allocating another full screen every time Settings is opened.
    if (settingsScreen != nullptr)
    {
        // Closing Settings pauses widget timers; recreate them only after the
        // retained screen and its current category widgets become visible again.
        if (wifiScanActive && scanResults != nullptr && wifiScanTimer == nullptr)
            wifiScanTimer = lv_timer_create(wifiScanPoll, 250, nullptr);
        if (wifiConnectActive && wifiStatus != nullptr && wifiConnectTimer == nullptr)
            wifiConnectTimer = lv_timer_create(wifiConnectPoll, 500, nullptr);
        if (mapWiFiLabel != nullptr && mapStatusTimer == nullptr)
            mapStatusTimer = lv_timer_create(refreshMapConnectivityStatus, 2000, nullptr);
        refreshMapConnectivityStatus(nullptr);
        lv_screen_load(settingsScreen);
        return;
    }
    settingsScreen = lv_obj_create(nullptr);
    lv_obj_set_size(settingsScreen, 800, 480);
    lv_obj_set_style_bg_color(settingsScreen, BG, LV_PART_MAIN);
    lv_obj_set_style_pad_all(settingsScreen, 0, LV_PART_MAIN);
    lv_obj_set_scrollable(settingsScreen, false);

    lv_obj_t *header = lv_obj_create(settingsScreen);
    lv_obj_set_pos(header, 0, 0);
    lv_obj_set_size(header, 800, 55);
    lv_obj_set_style_bg_color(header, PANEL, LV_PART_MAIN);
    lv_obj_set_style_pad_all(header, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(header, 0, LV_PART_MAIN);
    makeLabel(header, "НАСТРОЙКИ НА ДИСТАНЦИОННОТО", 18, 17);
    makeButton(header, "НАЗАД", 690, 7, 95, backEvent);

    lv_obj_t *nav = lv_obj_create(settingsScreen);
    lv_obj_set_pos(nav, 8, 65);
    lv_obj_set_size(nav, 170, 405);
    lv_obj_set_style_bg_color(nav, PANEL, LV_PART_MAIN);
    lv_obj_set_style_pad_all(nav, 8, LV_PART_MAIN);
    lv_obj_set_style_radius(nav, 8, LV_PART_MAIN);
    lv_obj_set_style_border_width(nav, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(nav, BORDER, LV_PART_MAIN);

    settingsContent = lv_obj_create(settingsScreen);
    lv_obj_set_pos(settingsContent, 188, 65);
    lv_obj_set_size(settingsContent, 604, 405);
    lv_obj_set_style_bg_color(settingsContent, PANEL, LV_PART_MAIN);
    lv_obj_set_style_pad_all(settingsContent, 8, LV_PART_MAIN);
    lv_obj_set_style_radius(settingsContent, 8, LV_PART_MAIN);
    lv_obj_set_style_border_width(settingsContent, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(settingsContent, BORDER, LV_PART_MAIN);
    lv_obj_set_scrollable(settingsContent, true);

    // This first settings release opens the Wi-Fi category by default.
    makeLabel(nav, "РАЗДЕЛИ", 8, 8);
    makeCategoryButton(nav, "WI-FI", "WIFI", 48);
    makeCategoryButton(nav, "ДИСПЛЕЙ", "ДИСПЛЕЙ", 98);
    makeCategoryButton(nav, "УПРАВЛЕНИЕ", "CONTROLS", 148);
    makeCategoryButton(nav, "СОНАР", "SONAR", 198);
    makeCategoryButton(nav, "КАРТА", "MAP", 248);
    makeCategoryButton(nav, "СИСТЕМА", "SYSTEM", 298);

    settingsPrefs.begin("flytec", true);
    const bool backlightOn = settingsPrefs.getBool("backlight", true);
    screenTimeoutMinutes = settingsPrefs.getUShort("timeout", 5);
    const String savedSsid = settingsPrefs.getString("wifi_ssid", "");
    const String savedPass = settingsPrefs.getString("wifi_pass", "");
    wifiHotspotEnabled = settingsPrefs.getBool("wifi_hotspot", false);
    settingsPrefs.end();

    buildWiFiSection(settingsContent);
    lv_textarea_set_text(ssidArea, savedSsid.c_str());
    lv_textarea_set_text(passwordArea, savedPass.c_str());

    // Apply the persisted hardware setting without touching Display widgets
    // that have not been created yet. The Display category restores its own controls.
    displayPort_setBacklight(backlightOn);

    // The Wi-Fi category is the initial view; category buttons switch the content panel.
    lv_screen_load(settingsScreen);
}

// Start only when the user opted into hotspot auto-connect. This keeps Wi-Fi
// off by default and avoids requiring Settings to remain open after boot.
void settingsUI_startWiFi()
{
    settingsPrefs.begin("flytec", true);
    const bool enabled = settingsPrefs.getBool("wifi_hotspot", false);
    const String ssid = settingsPrefs.getString("wifi_ssid", "");
    const String password = settingsPrefs.getString("wifi_pass", "");
    settingsPrefs.end();
    wifiHotspotEnabled = enabled;
    if (!enabled || ssid.length() == 0U)
    {
        WiFi.mode(WIFI_OFF);
        return;
    }
    beginPhoneHotspot(ssid.c_str(), password.c_str());
}

// Retry if the phone was out of range or its hotspot was enabled after Remote
// startup. WiFi.begin() is asynchronous; retries are spaced to avoid churn.
void settingsUI_updateWiFi()
{
    const bool connected = WiFi.status() == WL_CONNECTED;
    if (connected != wifiWasConnected) {
        wifiWasConnected = connected;
        internetProbe_reset();
        wifiConnectActive = !connected && wifiHotspotEnabled;
        wifiConnectStartedAt = millis();
        if (connected) {
            wifiNextRetryAt = 0;
            if (wifiStatus)
                lv_label_set_text(wifiStatus, "HOTSPOT Е СВЪРЗАН; ПРОВЕРЯВАМ ИНТЕРНЕТА.");
        } else if (wifiConnectActive && wifiStatus) {
            lv_label_set_text(wifiStatus, "HOTSPOT ВРЪЗКАТА СЕ ВЪЗСТАНОВЯВА...");
            if (wifiConnectTimer == nullptr)
                wifiConnectTimer = lv_timer_create(wifiConnectPoll, 500, nullptr);
        }
    }
    if (!wifiHotspotEnabled || connected || wifiScanActive ||
        wifiHotspotSsid[0] == '\0')
        return;
    const uint32_t now = millis();
    if (wifiNextRetryAt != 0U && (int32_t)(now - wifiNextRetryAt) < 0)
        return;
    beginPhoneHotspot(wifiHotspotSsid, wifiHotspotPassword);
}

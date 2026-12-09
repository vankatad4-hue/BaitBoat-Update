
#include "boat_ui.h"
#include "sonar_display_model.h"
#include "sonar_alert_audio.h"
#include "sonar_display_preferences.h"
#include <Arduino.h>
#include "boat_state.h"
#include "joystick_calibration_ui.h"
#include "settings_ui.h"
#include "lake_ui.h"
#include "lake_storage.h"
#include "joystick.h"
#include "boat_radio.h"
#include "utc_clock_ui.h"
#include "boat_commands.h"
#include "boat_telemetry.h"
#include "release_button_guard.h"
#include "mission_ui.h"
#include "map_renderer.h"
#include "map_source.h"
#include "ui_sd_status.h"
#include "map_manager_ui.h"
#include "menu_joystick_navigation.h"
#include <math.h>
// --------------------------------------------------
// SCREEN DIMENSIONS
// --------------------------------------------------

static const int SCREEN_WIDTH  = 800;
static const int SCREEN_HEIGHT = 480;

static const int HEADER_HEIGHT = 46;
static const int FOOTER_HEIGHT = 100;

// --------------------------------------------------
// LVGL OBJECTS
// --------------------------------------------------

static lv_obj_t *mainScreen;       // Main screen object.
static lv_obj_t *startupScreen;    // Temporary boot-status screen.
static lv_obj_t *startupRows[8] = {}; // Live readiness rows shown during boot.
static lv_obj_t *startupDots[8] = {}; // Green/amber readiness markers beside each row.
static lv_obj_t *startupSummaryLabel; // Conservative summary of manual-control readiness.
static lv_obj_t *startupContinueButton; // Lets setup continue without weakening safety gates.
static uint32_t startupStartedMs = 0;
static uint32_t startupReadySinceMs = 0;
static bool startupReadyTiming = false;
static bool startupJoystickReady = false;
static bool startupButtonsReady = false;
static lv_obj_t *headerPanel;      // Top status bar.
static lv_obj_t *contentPanel;     // Main display area.
static lv_obj_t *footerPanel;      // Bottom control bar.

static lv_obj_t *mapPanel;         // Map display panel.
static lv_obj_t *sonarPanel;       // Sonar display panel.

static lv_obj_t *connectionLabel;  // Radio status.
static lv_obj_t *utcClockLabel;     // GPS UTC only, estimated; NOT STOP clock.
static lv_obj_t *batteryLabel;     // Battery information.
static lv_obj_t *weatherLabel;
static lv_obj_t *sonarDepthLabel;
static lv_obj_t *waterTemperatureLabel;
static lv_obj_t *modeLabel;        // Operating mode.

static lv_obj_t *mapTitle;         // Map panel title.
static lv_obj_t *gpsMapStatusLabel; // GPS fix / offline-map status.
static lv_obj_t *gpsCoordinatesLabel; // Latest boat latitude and longitude.
static lv_obj_t *gpsDetailsLabel;  // Satellite count, accuracy and heading.
static lv_obj_t *mapViewport;
static lv_obj_t *mapZoomLabel;
static lv_obj_t *mapSourceLabel;
static lv_obj_t *sonarTitle;       // Sonar panel title.

static lv_obj_t *stopButton;       // Emergency stop button.
static lv_obj_t *inputStatusLabel;  // Live joystick read/calibration state in footer.
static lv_obj_t *lightStatusLabel=nullptr;
static uint16_t lightCommandId=0U;
static uint32_t lightCommandAt=0U;
static bool lightPending=false,lightKnown=false,lightRequestedOn=false;
// Allow a light request only when manual control, STOP confirmation, link and
// all Boat-side actuator safety indicators are current.
static bool lightControlReady(){
 return REMOTE_LIGHT_COMMAND_ENABLED && boatRadio_primaryConnected() &&
     boatRadio_manualModeConfirmed() && boatState.radioConnected &&
     boatState.radioActiveLink==RADIO_UI_NRF_PRIMARY && boatState.mode==MODE_MANUAL &&
     boatState.emergencyStopConfirmed && !boatState.emergencyStop &&
     !boatState.failsafeActive && boatState.actuatorSafetyReady;
}
// Submit one light toggle and retain its command identity for correlated status.
static void requestLightAction(){
 if(!lightControlReady()||lightPending)return;
 const bool desired=lightKnown ? !lightRequestedOn : false; // unknown: establish OFF first
 const uint32_t started=millis();
 uint16_t id=0U;
 if(!boatCommands_setLights(desired,&id)){lightKnown=false;return;}
 lightCommandId=id;lightCommandAt=started;lightRequestedOn=desired;
 lightPending=true;lightKnown=false;
}
// Refresh the light button from telemetry and the latest matching command result.
static void refreshLightStatus(){
 if(!lightStatusLabel)return;
 if(!lightControlReady()){lightPending=lightKnown=false;lightCommandId=0U;}
 RadioCommandAckRecord ack{};
 const bool matching=lightCommandId && boatRadio_getCommandAck(lightCommandId,ack) &&
     ack.commandType==CMD_LIGHTS_SET && uint32_t(ack.createdAtMs-lightCommandAt)<=50U;
 if(lightPending){
  if(!matching||uint32_t(millis()-lightCommandAt)>=4000U){lightPending=false;lightKnown=false;}
  else if(ack.state==RADIO_CMD_ACK_EXECUTED){lightPending=false;lightKnown=true;}
  else if(ack.state==RADIO_CMD_ACK_DUPLICATE||ack.state==RADIO_CMD_ACK_REJECTED||
          ack.state==RADIO_CMD_ACK_TIMEOUT){lightPending=false;lightKnown=false;}
 }else if(lightKnown&&(!matching||ack.state!=RADIO_CMD_ACK_EXECUTED))lightKnown=false;
 lv_label_set_text(lightStatusLabel,!REMOTE_LIGHT_COMMAND_ENABLED ? "СВЕТЛИНИ: НЕАКТИВНИ" :
   lightPending ? "СВЕТЛИНИ: ЧАКА ACK" : !lightKnown ? "СВЕТЛИНИ: НЕИЗВЕСТНО" :
   lightRequestedOn ? "СВЕТЛИНИ: ON (ACK)" : "СВЕТЛИНИ: OFF (ACK)");
}
static lv_obj_t *safetyStatusLabel; // Live STOP/interlock state in footer.
static lv_obj_t *diagnosticStatusLabel; // R30F unverified Boat diagnostics; NEVER a safety permission.

// R30F read-only reported fault. None of these reason codes establishes
// independent electrical safety or changes the actual STOP/interlock UI.
static const char *diagnosticReasonBulgarian(uint8_t code){
 switch(code){
  case 1:return "НЯМА ЧЕТЕЦ";
  case 2:return "ГРЕШКА ВХОД";
  case 3:return "ЛИПСВА ИЗТОЧНИК";
  case 4:return "ДУБЛИРАН ИЗТОЧНИК";
  case 5:return "СТАРИ КОНТАКТИ";
  case 6:return "СТАРА БАТЕРИЯ";
  case 7:return "НЕВАЛИДНА БАТ.";
  case 8:return "STOP КОНТАКТ";
  case 9:return "WATCHDOG";
  case 10:return "ОБЩ ПРЕКЪСВАЧ";
  case 11:return "ЛИМИТЕР БОБИНИ";
  case 12:return "ТОК БОБИНИ";
  case 13:return "ТОК ДВИГАТЕЛИ";
  case 14:return "НЕПУСКАНА В УПОТР.";
  default:return "НЕПОЗНАТ КОД";
 }
}
static bool mapExpanded = false;   // Map full-screen state.
static bool sonarExpanded = false; // Sonar full-screen state.
static bool mapManagerActive = false; // Avoid map reads while import replaces SD files.
static lv_group_t *menuNavigationGroup = nullptr;
static lv_indev_t *menuNavigationIndev = nullptr;
static lv_obj_t *menuNavigationRoot = nullptr;
static remote_menu_navigation::Policy menuNavigationPolicy;
static uint32_t menuNavigationQueuedKey = LV_KEY_ENTER;
static uint32_t menuNavigationLastKey = LV_KEY_ENTER;
static bool menuNavigationKeyPending = false;

static StopCallback stopCallback = nullptr;

// Translate queued joystick-menu navigation into LVGL key input without reading
// the hardware joystick from LVGL's callback context.
static void menuNavigationRead(lv_indev_t *, lv_indev_data_t *data)
{
    data->continue_reading = false;
    if (menuNavigationKeyPending) {
        menuNavigationLastKey = menuNavigationQueuedKey;
        data->key = menuNavigationQueuedKey;
        data->state = LV_INDEV_STATE_PRESSED;
        menuNavigationKeyPending = false;
    } else {
        data->key = menuNavigationLastKey;
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

// Add visible, enabled controls in creation order. The individual screens
// create their controls top-to-bottom, so group traversal matches the layout.
static void addMenuFocusableTree(lv_obj_t *object, lv_group_t *group,
                                lv_obj_t *preserve, lv_obj_t *&first,
                                bool &preserveFound)
{
    if (!object || lv_obj_is_hidden(object)) return;
    if (lv_obj_is_clickable(object) && !lv_obj_is_disabled(object)) {
        lv_group_add_obj(group, object);
        if (!first) first = object;
        if (object == preserve) preserveFound = true;
    }
    const uint32_t childCount = lv_obj_get_child_count(object);
    for (uint32_t i = 0U; i < childCount; ++i)
        addMenuFocusableTree(lv_obj_get_child(object, static_cast<int32_t>(i)),
                             group, preserve, first, preserveFound);
}

// Select the secondary screen whose controls should receive joystick focus.
// The main telemetry screen, startup readiness screen, and calibration flow
// keep their own input policy and therefore do not expose this focus root.
static lv_obj_t *currentMenuNavigationRoot()
{
    if (mapManagerActive) return mapManagerUI_root();
    const lv_obj_t *active = lv_screen_active();
    if (!active || active == mainScreen || active == startupScreen ||
        joystickCalibrationUI_isOpen()) return nullptr;
    return const_cast<lv_obj_t *>(active);
}

// Build or refresh the focus group for the active screen and attach the
// application-owned joystick key input device.
static void ensureMenuNavigationGroup(lv_obj_t *root)
{
    if (!root) return;
    if (menuNavigationGroup && menuNavigationRoot == root) return;

    lv_obj_t *preserve = menuNavigationGroup
        ? lv_group_get_focused(menuNavigationGroup) : nullptr;
    lv_group_t *next = lv_group_create();
    if (!next) return;
    lv_group_set_wrap(next, true);
    lv_obj_t *first = nullptr;
    bool preserveFound = false;
    addMenuFocusableTree(root, next, preserve, first, preserveFound);
    if (preserveFound) lv_group_focus_obj(preserve);
    else if (first) lv_group_focus_obj(first);

    if (!menuNavigationIndev) {
        menuNavigationIndev = lv_indev_create();
        if (menuNavigationIndev) {
            lv_indev_set_type(menuNavigationIndev, LV_INDEV_TYPE_KEYPAD);
            lv_indev_set_read_cb(menuNavigationIndev, menuNavigationRead);
        }
    }
    if (menuNavigationIndev) lv_indev_set_group(menuNavigationIndev, next);
    lv_group_t *old = menuNavigationGroup;
    menuNavigationGroup = next;
    menuNavigationRoot = root;
    menuNavigationPolicy.requireNeutral();
    if (old) lv_group_delete(old);
}

// Detach and release the temporary LVGL navigation group when leaving a screen.
static void clearMenuNavigationGroup()
{
    if (menuNavigationIndev) lv_indev_set_group(menuNavigationIndev, nullptr);
    if (menuNavigationGroup) lv_group_delete(menuNavigationGroup);
    menuNavigationGroup = nullptr;
    menuNavigationRoot = nullptr;
    menuNavigationKeyPending = false;
}

// Store one mapped navigation key for the LVGL input callback to consume later.
static void queueMenuNavigationKey(uint32_t key)
{
    lv_obj_t *root = currentMenuNavigationRoot();
    if (!root) return;
    ensureMenuNavigationGroup(root);
    if (!menuNavigationGroup || !lv_group_get_focused(menuNavigationGroup)) return;
    menuNavigationQueuedKey = key;
    menuNavigationKeyPending = true;
}

// --------------------------------------------------
// COLOURS
// --------------------------------------------------

static const lv_color_t COLOR_BACKGROUND =
    lv_color_hex(0x081522);

static const lv_color_t COLOR_PANEL =
    lv_color_hex(0x10243A);

static const lv_color_t COLOR_TEXT =
    lv_color_hex(0xFFFFFF);

static const lv_color_t COLOR_RED =
    lv_color_hex(0xD91E2B);

static const lv_color_t COLOR_GREEN =
    lv_color_hex(0x20C979);
static const lv_color_t COLOR_YELLOW =
    lv_color_hex(0xF2C94C);
static const lv_color_t COLOR_MUTED =
    lv_color_hex(0x94A3B8);

// --------------------------------------------------
// HELPER: CREATE A LABEL
// --------------------------------------------------

static lv_obj_t *createLabel(
    lv_obj_t *parent,
    const char *text,
    int x,
    int y)
{
    // Create a new LVGL label.
    lv_obj_t *label = lv_label_create(parent);

    // Set the displayed text.
    lv_label_set_text(label, text);

    // Set the label position.
    lv_obj_set_pos(label, x, y);

    // Set the text colour.
    lv_obj_set_style_text_color(
        label,
        COLOR_TEXT,
        LV_PART_MAIN
    );

    // Return the created label.
    return label;
}

// --------------------------------------------------
// HELPER: CREATE A PANEL
// --------------------------------------------------

static lv_obj_t *createPanel(
    lv_obj_t *parent,
    int x,
    int y,
    int width,
    int height)
{
    // Create a new panel object.
    lv_obj_t *panel = lv_obj_create(parent);

    // Set the panel position.
    lv_obj_set_pos(panel, x, y);

    // Set the panel dimensions.
    lv_obj_set_size(panel, width, height);

    // Set the background colour.
    lv_obj_set_style_bg_color(
        panel,
        COLOR_PANEL,
        LV_PART_MAIN
    );

    // Remove the border.
    lv_obj_set_style_border_width(
        panel,
        0,
        LV_PART_MAIN
    );

    // Set rounded corners.
    lv_obj_set_style_radius(
        panel,
        8,
        LV_PART_MAIN
    );

    // Remove internal padding.
    lv_obj_set_style_pad_all(
        panel,
        0,
        LV_PART_MAIN
    );

    // Add a restrained blue outline for panel separation.
    lv_obj_set_style_border_width(panel, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(panel, lv_color_hex(0x2366A4), LV_PART_MAIN);

    // Return the panel.
    return panel;
}

// Apply the shared high-contrast touch-button style.
static void styleTouchButton(lv_obj_t *button, lv_color_t fill)
{
    lv_obj_set_style_bg_color(button, fill, LV_PART_MAIN);
    lv_obj_set_style_text_color(button, COLOR_TEXT, LV_PART_MAIN);
    lv_obj_set_style_radius(button, 8, LV_PART_MAIN);
    lv_obj_set_style_border_width(button, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(button, lv_color_hex(0x347FC0), LV_PART_MAIN);
}

// --------------------------------------------------
// MAP PANEL TOUCH EVENT
// --------------------------------------------------

static void mapTouchEvent(lv_event_t *event)
{
    // Only react to a completed touch.
    if (lv_event_get_code(event) == LV_EVENT_CLICKED)
    {
        // Expand or restore the map.
        toggleMapPanel();
    }
}

// --------------------------------------------------
// SONAR PANEL TOUCH EVENT
// --------------------------------------------------

static void sonarTouchEvent(lv_event_t *event)
{
    // Only react to a completed touch.
    if (lv_event_get_code(event) == LV_EVENT_CLICKED)
    {
        // Expand or restore the sonar.
        toggleSonarPanel();
    }
}

// --------------------------------------------------
// EMERGENCY STOP EVENT
// --------------------------------------------------

static void stopTouchEvent(lv_event_t *event)
{
    // Check whether the STOP button was pressed.
    if (lv_event_get_code(event) == LV_EVENT_CLICKED)
    {
        // Stop both motors in the displayed state.
        boatState.motorLeftActive = false;
        boatState.motorRightActive = false;

        // Mark the emergency stop as active.
        boatState.emergencyStop = true;
        boatState.emergencyStopConfirmed = false;

        // Call the registered safety handler.
        if (stopCallback != nullptr)
        {
            stopCallback();
        }

        // Refresh the display.
        updateBoatScreen(boatState);
    }
}

// --------------------------------------------------
// CREATE HEADER
// --------------------------------------------------

static void createHeader()
{
    // Create the top status panel.
    headerPanel = createPanel(
        mainScreen,
        0,
        0,
        SCREEN_WIDTH,
        HEADER_HEIGHT
    );

    // Display radio connection status.
    connectionLabel = createLabel(
        headerPanel,
        "РАДИО: --",
        12,
        25
    );
    utcClockLabel = createLabel(
        headerPanel,
        "GPS UTC: --:--:--",
        12,
        1
    );
    lv_obj_set_style_text_color(utcClockLabel,COLOR_MUTED,LV_PART_MAIN);

    // Display boat battery information.
    batteryLabel = createLabel(
        headerPanel,
        "БАТЕРИЯ: --%",
        280,
        17
    );

    // Display operating mode.
    modeLabel = createLabel(
        headerPanel,
        "РЕЖИМ: РЪЧЕН",
        535,
        17
    );

    // Add a gear button to open remote settings.
    lv_obj_t *settingsButton = lv_button_create(headerPanel);
    styleTouchButton(settingsButton, lv_color_hex(0x174F92));
    lv_obj_set_size(settingsButton, 100, 36);
    lv_obj_align(settingsButton, LV_ALIGN_RIGHT_MID, -8, 0);
    lv_obj_t *settingsText = lv_label_create(settingsButton);
    lv_label_set_text(settingsText, "НАСТРОЙКИ");
    lv_obj_center(settingsText);
    lv_obj_add_event_cb(settingsButton, [](lv_event_t *event) {
        if (lv_event_get_code(event) == LV_EVENT_CLICKED)
            settingsUI_open(mainScreen);
    }, LV_EVENT_CLICKED, nullptr);
}

// --------------------------------------------------
// CREATE MAP PANEL
// --------------------------------------------------

// Increase map zoom only for a click, then refresh the compact zoom label from
// the renderer's bounded, persisted zoom level.
static void mapZoomInEvent(lv_event_t *event){if(lv_event_get_code(event)==LV_EVENT_CLICKED){mapRenderer_zoomIn();if(mapZoomLabel){char z[8];snprintf(z,sizeof(z),"Z%u",(unsigned)mapRenderer_getZoom());lv_label_set_text(mapZoomLabel,z);}}}
// Decrease the map zoom on a click and refresh the compact zoom indicator.
static void mapZoomOutEvent(lv_event_t *event){if(lv_event_get_code(event)==LV_EVENT_CLICKED){mapRenderer_zoomOut();if(mapZoomLabel){char z[8];snprintf(z,sizeof(z),"Z%u",(unsigned)mapRenderer_getZoom());lv_label_set_text(mapZoomLabel,z);}}}
// Show AUTO's current source fallback so the short selector button is actionable.
static const char *mapSourceButtonText(MapSourceMode mode){return mode==MAP_SOURCE_AUTO&&!mapSource_onlineAvailable()?"AUTO/SD":mapSource_modeLabel(mode);}
// Cycle AUTO/ONLINE/OFFLINE map policy and redraw the displayed source state.
static void mapSourceCycleEvent(lv_event_t *event)
{
    if (lv_event_get_code(event) != LV_EVENT_CLICKED) return;
    const MapSourceMode mode = mapSource_nextMode();
    if (mapSourceLabel) lv_label_set_text(mapSourceLabel, mapSourceButtonText(mode));
    updateBoatScreen(boatState);
}
// Open the map manager with a bounded-fresh GPS fix and restore the Boat screen
// when its completion callback returns.
static void mapManagerOpenEvent(lv_event_t *event){if(lv_event_get_code(event)!=LV_EVENT_CLICKED)return;const bool gpsFresh=boatState.gpsValid&&(uint32_t)(millis()-boatState.gpsLastUpdateMs)<=2000U;mapManagerActive=true;lv_obj_set_hidden(headerPanel, true);lv_obj_set_hidden(contentPanel, true);lv_obj_set_hidden(footerPanel, true);mapManagerUI_open(mainScreen,boatState.latitude,boatState.longitude,gpsFresh,[]{mapManagerActive=false;lv_obj_set_hidden(headerPanel, false);lv_obj_set_hidden(contentPanel, false);lv_obj_set_hidden(footerPanel, false);updateBoatScreen(boatState);});}
void boatUI_refreshLakeLabel();
// Create the map viewport, source controls and overlay widgets for the main screen.
static void createMapPanel()
{
    mapPanel=createPanel(contentPanel,5,5,385,315);
    lv_obj_t *lakeButton=lv_button_create(mapPanel);styleTouchButton(lakeButton,lv_color_hex(0x174F92));
    lv_obj_set_size(lakeButton,163,28);lv_obj_set_pos(lakeButton,8,4);
    mapTitle=lv_label_create(lakeButton);lv_obj_set_width(mapTitle,153);lv_label_set_long_mode(mapTitle,LV_LABEL_LONG_DOT);lv_obj_center(mapTitle);
    lv_obj_add_event_cb(lakeButton,[](lv_event_t *){lakeUI_open(mainScreen);},LV_EVENT_CLICKED,nullptr);
    boatUI_refreshLakeLabel();
    lv_obj_t *sourceButton=lv_button_create(mapPanel);styleTouchButton(sourceButton, lv_color_hex(0x174F92));
    lv_obj_set_size(sourceButton,86,28);lv_obj_set_pos(sourceButton,285,4);
    mapSourceLabel=lv_label_create(sourceButton);lv_label_set_text(mapSourceLabel,mapSourceButtonText(mapSource_getMode()));lv_obj_center(mapSourceLabel);
    lv_obj_add_event_cb(sourceButton,mapSourceCycleEvent,LV_EVENT_CLICKED,nullptr);
    lv_obj_t *manager=lv_button_create(mapPanel);styleTouchButton(manager, lv_color_hex(0x174F92));lv_obj_set_size(manager,92,28);lv_obj_set_pos(manager,180,4);lv_label_set_text(lv_label_create(manager),"УПРАВЛЕНИЕ");lv_obj_center(lv_obj_get_child(manager,0));lv_obj_add_event_cb(manager,mapManagerOpenEvent,LV_EVENT_CLICKED,nullptr);
    gpsCoordinatesLabel=createLabel(mapPanel,"ШИР: --.------  ДЪЛ: --.------",10,31);
    gpsMapStatusLabel=createLabel(mapPanel,"GPS: НЯМА FIX | SD: ПРОВЕРКА",10,53);
    lv_obj_set_width(gpsMapStatusLabel,365);lv_label_set_long_mode(gpsMapStatusLabel,LV_LABEL_LONG_DOT);
    mapViewport=lv_obj_create(mapPanel);
    lv_obj_set_pos(mapViewport,8,78);lv_obj_set_size(mapViewport,369,190);
    lv_obj_set_style_border_width(mapViewport,0,LV_PART_MAIN);lv_obj_set_style_pad_all(mapViewport,0,LV_PART_MAIN);
    lv_obj_set_style_bg_color(mapViewport,lv_color_hex(0x263746),LV_PART_MAIN);lv_obj_set_style_clip_corner(mapViewport,true,LV_PART_MAIN);
    lv_obj_set_scrollable(mapViewport, false);mapRenderer_create(mapViewport);
    lv_obj_t *zoomOut=lv_button_create(mapPanel);styleTouchButton(zoomOut, lv_color_hex(0x174F92));lv_obj_set_size(zoomOut,42,32);lv_obj_set_pos(zoomOut,8,270);
    lv_label_set_text(lv_label_create(zoomOut),"-");lv_obj_center(lv_obj_get_child(zoomOut,0));lv_obj_add_event_cb(zoomOut,mapZoomOutEvent,LV_EVENT_CLICKED,nullptr);
    lv_obj_t *zoomIn=lv_button_create(mapPanel);styleTouchButton(zoomIn, lv_color_hex(0x174F92));lv_obj_set_size(zoomIn,42,32);lv_obj_set_pos(zoomIn,54,270);
    lv_label_set_text(lv_label_create(zoomIn),"+");lv_obj_center(lv_obj_get_child(zoomIn,0));lv_obj_add_event_cb(zoomIn,mapZoomInEvent,LV_EVENT_CLICKED,nullptr);
    mapZoomLabel=createLabel(mapPanel,"Z15",104,278);lv_obj_set_clickable(mapZoomLabel, true);lv_obj_add_event_cb(mapZoomLabel,[](lv_event_t*){mapRenderer_recenter();},LV_EVENT_CLICKED,nullptr);gpsDetailsLabel=createLabel(mapPanel,"SAT: --  ACC: --m  КУРС: --",160,278);
    lv_obj_set_clickable(mapPanel, true);lv_obj_add_event_cb(mapPanel,mapTouchEvent,LV_EVENT_CLICKED,nullptr);
}

// --------------------------------------------------
// CREATE SONAR PANEL
// --------------------------------------------------

// The scrolling canvas accepts only complete measured profile envelopes; the
// fallback trace below remains explicitly depth-only telemetry.
static lv_obj_t *sonarPlot = nullptr;
static lv_obj_t *sonarStatus = nullptr;
static lv_obj_t *sonarScaleLabels[4] = {};
static lv_obj_t *sonarEchoCanvas = nullptr;
static lv_obj_t *sonarTopViewCanvas = nullptr;
static lv_obj_t *sonarNorthLabel = nullptr;
static lv_obj_t *sonarPowerButton = nullptr;
static lv_obj_t *sonarPowerButtonLabel = nullptr;
static lv_obj_t *sonarReplayButton = nullptr;
static lv_obj_t *sonarReplayButtonLabel = nullptr;
static lv_obj_t *sonarViewHint = nullptr;
// True after the Remote receives a successful Sonar Off command ACK. The
// current protocol does not confirm actual ESP32 sleep or AFE rail shutdown.
static bool sonarSoftwareStandby = false;
// A Remote restart loses its local copy of Sonar power state; require an
// acknowledged wake command before offering Sonar Off as the next action.
static bool sonarPowerStateKnown = false;
static bool sonarReplayActive = false;
static uint32_t sonarReplayLastTickMs = 0U;
static uint8_t sonarReplayProfileId = 0U;
static bool sonarPowerRequestPending = false;
static bool sonarPowerRequestedEnabled = true;
static uint16_t sonarPowerCommandId = 0U;
static bool sonarBoatHeadingValid = false;
static float sonarBoatHeadingDeg = 0.0f;
static bool sonarTopViewDepthValid = false;
static uint16_t sonarTopViewDepthCm = 0U;
static uint16_t sonarTopViewRangeCm = 0U;
static float sonarTopViewFootprintDiameterCm = 0.0f;

// Keep only received depth measurements. This history is not an echogram and
// cannot show fish, echo strength, or a bottom profile from summary telemetry.
static constexpr uint8_t SONAR_HISTORY_CAPACITY = 64;
static uint16_t sonarDepthHistory[SONAR_HISTORY_CAPACITY] = {};
static lv_point_precise_t sonarDepthPoints[SONAR_HISTORY_CAPACITY] = {};
static uint8_t sonarDepthCount = 0;
static uint8_t sonarDepthNext = 0;
static uint8_t sonarLastSample = 0;
static bool sonarHistoryHasSample = false;
static uint16_t sonarPlotScaleCm = 1500;
static constexpr uint8_t SONAR_ECHO_COLUMNS = 64;
static constexpr uint8_t SONAR_ECHO_BINS = 128;
static constexpr uint8_t SONAR_TOP_VIEW_SIZE = 64;
// Lucky D+T candidate specification is 45 degrees; exact purchased transducer
// and cone angle remain unverified, so every footprint shown is an estimate.
static constexpr float SONAR_BEAM_ANGLE_DEG = 45.0f;
static uint8_t sonarEchoHistory[SONAR_ECHO_COLUMNS][SONAR_ECHO_BINS] = {};
static uint16_t sonarEchoPixels[SONAR_ECHO_COLUMNS * SONAR_ECHO_BINS] = {};
static uint16_t sonarTopViewPixels[SONAR_TOP_VIEW_SIZE * SONAR_TOP_VIEW_SIZE] = {};
static uint8_t sonarEchoCount = 0, sonarEchoNext = 0, sonarLastEchoProfileId = 0;
static bool sonarEchoHasProfile = false;
static bool sonarLastEchoProfileWasSimulation = false;
static uint8_t sonarScrollCounter = 0U;

// Convert one normalized echo amplitude to the selected display palette color.
static uint16_t sonarIntensityColor(uint8_t amplitude, uint8_t palette)
{
    if (palette == 1U) { // High contrast: black, cyan, yellow, then white.
        if (amplitude < 40U) return 0x0000U;
        if (amplitude < 120U) return 0x07FFU;
        if (amplitude < 200U) return 0xFFE0U;
        return 0xFFFFU;
    }
    if (palette == 2U) { // Grayscale maps the measured return amplitude directly.
        return static_cast<uint16_t>(((amplitude >> 3U) << 11U) |
                                     ((amplitude >> 2U) << 5U) | (amplitude >> 3U));
    }
    if (palette == 3U) { // Night palette uses subdued red/orange levels.
        const uint8_t red = static_cast<uint8_t>((static_cast<uint16_t>(amplitude) * 20U) / 255U);
        const uint8_t green = amplitude > 96U ? static_cast<uint8_t>((amplitude - 96U) / 16U) : 0U;
        return static_cast<uint16_t>((red << 11U) | (green << 5U));
    }
    // Classic blue/cyan/yellow palette emphasizes measured return energy.
    if (amplitude < 8U) return 0x0842U;
    if (amplitude < 96U) {
        const uint8_t g = static_cast<uint8_t>((amplitude - 8U) * 2U);
        return static_cast<uint16_t>((g >> 2U) << 5U | (amplitude >> 3U));
    }
    if (amplitude < 176U) {
        const uint8_t r = static_cast<uint8_t>((amplitude - 96U) * 3U);
        return static_cast<uint16_t>((r >> 3U) << 11U | (31U << 5U) | 12U);
    }
    const uint8_t g = static_cast<uint8_t>(255U - amplitude);
    return static_cast<uint16_t>((31U << 11U) | ((g >> 2U) << 5U));
}

// Paint the rolling echo history into the display image using depth and age as axes.
static void renderSonarEchoImage(uint16_t width, uint16_t height)
{
    if (!sonarEchoCanvas) return;
    const SonarDisplayPreferences preferences = sonarDisplayPreferences_get();
    const uint16_t scaleX = static_cast<uint16_t>((static_cast<uint32_t>(width) * 256U) / SONAR_ECHO_COLUMNS);
    const uint16_t scaleY = static_cast<uint16_t>((static_cast<uint32_t>(height) * 256U) / SONAR_ECHO_BINS);
    lv_image_set_scale_x(sonarEchoCanvas, scaleX);
    lv_image_set_scale_y(sonarEchoCanvas, scaleY);
    lv_image_set_pivot(sonarEchoCanvas, 0, 0);
    lv_obj_set_pos(sonarEchoCanvas, 0, 0);
    for (uint16_t pixel = 0; pixel < SONAR_ECHO_COLUMNS * SONAR_ECHO_BINS; ++pixel)
        sonarEchoPixels[pixel] = 0x0842U;
    for (uint8_t column = 0; column < sonarEchoCount; ++column) {
        const uint8_t historyIndex = static_cast<uint8_t>(
            (sonarEchoNext + SONAR_ECHO_COLUMNS - sonarEchoCount + column) % SONAR_ECHO_COLUMNS);
        const uint8_t x = static_cast<uint8_t>(SONAR_ECHO_COLUMNS - sonarEchoCount + column);
        for (uint8_t depthBin = 0; depthBin < SONAR_ECHO_BINS; ++depthBin) {
            sonarEchoPixels[static_cast<uint16_t>(depthBin) * SONAR_ECHO_COLUMNS + x] =
                sonarIntensityColor(sonarEchoHistory[historyIndex][depthBin], preferences.palette);
        }
    }
    lv_obj_invalidate(sonarEchoCanvas);
}

// The current transducer gives range/depth and amplitude but no echo bearing.
// Show the measured bins as concentric range rings, not as invented targets.
static void renderSonarTopViewImage()
{
    if (!sonarTopViewCanvas) return;
    const uint8_t center = SONAR_TOP_VIEW_SIZE / 2U;
    const uint8_t maxRadius = center - 1U;
    const uint16_t rangeCm = sonarTopViewRangeCm ? sonarTopViewRangeCm : sonarPlotScaleCm;
    const uint16_t depthCm = sonarTopViewDepthValid ? sonarTopViewDepthCm : 0U;
    constexpr float DEGREES_TO_RADIANS = 0.017453292519943295f;
    const float halfBeamRadians = SONAR_BEAM_ANGLE_DEG * DEGREES_TO_RADIANS * 0.5f;
    sonarTopViewFootprintDiameterCm = depthCm ?
        2.0f * depthCm * tanf(halfBeamRadians) : 0.0f;
    const float maximumDiameterCm = rangeCm ?
        2.0f * rangeCm * tanf(halfBeamRadians) : 0.0f;
    uint32_t visibleBins = (rangeCm && depthCm) ?
        (static_cast<uint32_t>(depthCm) * SONAR_ECHO_BINS + rangeCm - 1U) / rangeCm : 0U;
    if (visibleBins > SONAR_ECHO_BINS) visibleBins = SONAR_ECHO_BINS;
    uint8_t footprintRadius = maximumDiameterCm > 0.0f ?
        static_cast<uint8_t>(lroundf(maxRadius * sonarTopViewFootprintDiameterCm / maximumDiameterCm)) : 0U;
    if (depthCm && rangeCm && depthCm > rangeCm) footprintRadius = maxRadius;
    else if (footprintRadius > maxRadius) footprintRadius = maxRadius;
    const uint8_t *profile = sonarEchoCount ?
        sonarEchoHistory[(sonarEchoNext + SONAR_ECHO_COLUMNS - 1U) % SONAR_ECHO_COLUMNS] : nullptr;
    uint8_t pingRadii[4] = {};
    uint8_t pingCount = 0U;
    const SonarDisplayPreferences preferences = sonarDisplayPreferences_get();
    if (preferences.echoPings && profile && visibleBins && footprintRadius) {
        for (uint8_t bin = 2U; bin + 2U < visibleBins && pingCount < 4U; ++bin) {
            const uint8_t amplitude = profile[bin];
            if (amplitude < 190U || amplitude < profile[bin - 1U] ||
                amplitude < profile[bin + 1U]) continue;
            const uint8_t pingRadius = static_cast<uint8_t>(
                (static_cast<uint16_t>(bin) * footprintRadius) / visibleBins);
            if (pingRadius > 2U) pingRadii[pingCount++] = pingRadius;
        }
    }
    for (uint8_t y = 0; y < SONAR_TOP_VIEW_SIZE; ++y) {
        for (uint8_t x = 0; x < SONAR_TOP_VIEW_SIZE; ++x) {
            const int16_t dx = static_cast<int16_t>(x) - center;
            const int16_t dy = static_cast<int16_t>(y) - center;
            const uint16_t radiusSquared = static_cast<uint16_t>(dx * dx + dy * dy);
            const uint8_t radius = static_cast<uint8_t>(sqrtf(static_cast<float>(radiusSquared)));
            // Dark green radar field with a circular boundary and range rings.
            uint16_t color = 0x0000U;
            if (radiusSquared <= static_cast<uint16_t>(maxRadius * maxRadius)) {
                color = 0x0100U;
                if ((radius % 8U) == 0U) color = 0x0320U;
                if (dx == 0 || dy == 0) color = 0x03A0U;
                if (radius == maxRadius) color = 0x07E0U;
                if (footprintRadius && radius == footprintRadius) color = 0x07E0U;

                // A profile has range and strength, but no bearing. Mark each
                // strong local peak as a complete dashed range ring so the UI
                // never invents a target direction or fish position.
                for (uint8_t ping = 0U; ping < pingCount; ++ping) {
                    if (radius == pingRadii[ping] && ((x + y + ping) % 5U) < 2U)
                        color = 0xFFE0U;
                }
                if (radiusSquared < 5U) color = 0xFFFFU;
            } else if (radius <= center && ((x + y) % 2U) == 0U) {
                // Short degree-scale ticks around the radar perimeter.
                color = 0x07E0U;
            }
            sonarTopViewPixels[static_cast<uint16_t>(y) * SONAR_TOP_VIEW_SIZE + x] = color;
        }
    }
    // This line is boat orientation from the valid GY-91 compass heading; it is
    // not an azimuth estimate for any individual sonar echo.
    if (sonarBoatHeadingValid && footprintRadius) {
        const float headingRadians = sonarBoatHeadingDeg * DEGREES_TO_RADIANS;
        for (uint8_t step = 0; step < footprintRadius; ++step) {
            const int16_t x = static_cast<int16_t>(center) +
                static_cast<int16_t>(lroundf(sinf(headingRadians) * step));
            const int16_t y = static_cast<int16_t>(center) -
                static_cast<int16_t>(lroundf(cosf(headingRadians) * step));
            if (x >= 0 && x < SONAR_TOP_VIEW_SIZE && y >= 0 && y < SONAR_TOP_VIEW_SIZE)
                sonarTopViewPixels[static_cast<uint16_t>(y) * SONAR_TOP_VIEW_SIZE +
                                   static_cast<uint16_t>(x)] = 0x07E0U;
        }
    }
    lv_obj_invalidate(sonarTopViewCanvas);
}

// Create a clipped LVGL line object for one sonar grid or echo-arch segment.
static void sonarLine(lv_obj_t *parent, const lv_point_precise_t *pts, uint16_t n,
                      lv_color_t color, uint8_t width)
{
    lv_obj_t *line = lv_line_create(parent);
    lv_line_set_points(line, pts, n);
    lv_obj_set_style_line_color(line, color, LV_PART_MAIN);
    lv_obj_set_style_line_width(line, width, LV_PART_MAIN);
    lv_obj_set_style_line_rounded(line, true, LV_PART_MAIN);
}

// Draw the sonar range grid and render the current profile/history overlay.
static void drawSonarPlot(uint16_t width, uint16_t height)
{
    if (!sonarPlot) return;
    for (uint32_t child = lv_obj_get_child_count(sonarPlot); child > 0; --child) {
        lv_obj_t *object = lv_obj_get_child(sonarPlot, child - 1U);
        if (object != sonarEchoCanvas && object != sonarTopViewCanvas && object != sonarNorthLabel)
            lv_obj_delete(object);
    }
    // LVGL 9.6 lv_point_precise_t stores integer pixel coordinates in this
    // configuration. Never use floating-point list initialization here:
    // Arduino and PlatformIO must compile the very same drawing code.
    if (width < 2 || height < 2) return;
    const int32_t w = static_cast<int32_t>(width) - 1;
    const int32_t h = static_cast<int32_t>(height) - 1;
    const lv_color_t grid=lv_color_hex(0x244258);
    lv_obj_set_hidden(sonarEchoCanvas, false);
    lv_obj_set_hidden(sonarTopViewCanvas, false);
    if (sonarNorthLabel) {
        lv_obj_set_hidden(sonarNorthLabel, false);
        lv_obj_set_pos(sonarNorthLabel, 54, 3);
    }
    for (lv_obj_t *label : sonarScaleLabels)
        if (label) lv_obj_set_hidden(label, false);
    if (sonarViewHint) {
        // Bulgarian status strings are UTF-8, so size for bytes, not glyphs.
        char coverage[128];
        if (sonarReplayActive)
            snprintf(coverage, sizeof(coverage), "СИМУЛАЦИЯ • ПИНГОВЕ БЕЗ АЗИМУТ • ЗВУК ИЗКЛ.");
        else if (sonarTopViewDepthValid)
            snprintf(coverage, sizeof(coverage), "КРЪГ: D≈%.1fm • ПИНГОВЕТЕ СА БЕЗ АЗИМУТ",
                     sonarTopViewFootprintDiameterCm / 100.0f);
        else
            snprintf(coverage, sizeof(coverage), "КРЪГ: ЧАКА СВЕЖА ДЪЛБОЧИНА • ПИНГОВЕТЕ СА БЕЗ АЗИМУТ");
        lv_label_set_text(sonarViewHint, coverage);
    }
    const uint16_t diameter = static_cast<uint16_t>(height < 112U ? height : 112U);
    const uint16_t scale = static_cast<uint16_t>((static_cast<uint32_t>(diameter) * 256U) / SONAR_TOP_VIEW_SIZE);
    lv_image_set_scale_x(sonarTopViewCanvas, scale);
    lv_image_set_scale_y(sonarTopViewCanvas, scale);
    lv_image_set_pivot(sonarTopViewCanvas, 0, 0);
    lv_obj_set_pos(sonarTopViewCanvas, 4, 4);
    renderSonarTopViewImage();
    if (sonarScaleLabels[0])
    {
        char scaleText[8];
        for (uint8_t i = 0; i < 4; ++i)
        {
            const uint16_t depthMeters = static_cast<uint16_t>(
                (static_cast<uint32_t>(sonarPlotScaleCm) * (3U - i)) / 300U);
            snprintf(scaleText, sizeof(scaleText), "%u", static_cast<unsigned>(depthMeters));
            lv_label_set_text(sonarScaleLabels[i], scaleText);
        }
    }
    static lv_point_precise_t hp[5][2],vp[5][2];
    for(int i=0;i<=4;i++){
        int y=(h*i)/4, x=(w*i)/4;
        hp[i][0]={0,y};hp[i][1]={w,y};
        vp[i][0]={x,0};vp[i][1]={x,h};
        sonarLine(sonarPlot,hp[i],2,grid,1);sonarLine(sonarPlot,vp[i],2,grid,1);
    }
    // Keep the radar overlay legible above the echogram grid and return data.
    lv_obj_move_foreground(sonarTopViewCanvas);
    if (sonarNorthLabel) lv_obj_move_foreground(sonarNorthLabel);
    if (sonarSoftwareStandby) {
        renderSonarEchoImage(width, height);
        return;
    }
    if (sonarEchoCount > 0U) {
        renderSonarEchoImage(width, height);
        return;
    }
    // Scale depth from the surface at the top to the selected range at bottom.
    // The trace connects real summary measurements only; it is not echo data.
    for (uint8_t i = 0; i < sonarDepthCount; ++i)
    {
        const uint8_t historyIndex = static_cast<uint8_t>(
            (sonarDepthNext + SONAR_HISTORY_CAPACITY - sonarDepthCount + i) % SONAR_HISTORY_CAPACITY);
        const uint16_t depthCm = sonarDepthHistory[historyIndex];
        const uint16_t boundedDepth = depthCm > sonarPlotScaleCm ? sonarPlotScaleCm : depthCm;
        const int32_t x = sonarDepthCount < 2 ? w / 2 :
            static_cast<int32_t>(i) * w / (sonarDepthCount - 1);
        const int32_t y = h - static_cast<int32_t>(boundedDepth) * h / sonarPlotScaleCm;
        sonarDepthPoints[i] = {x, y};
    }
    if (sonarDepthCount > 1)
        sonarLine(sonarPlot, sonarDepthPoints, sonarDepthCount, lv_color_hex(0x20C979), 3);
    else if (sonarDepthCount == 1)
    {
        // A short segment makes a single actual reading visible at this scale.
        sonarDepthPoints[1] = {sonarDepthPoints[0].x + 1, sonarDepthPoints[0].y};
        sonarLine(sonarPlot, sonarDepthPoints, 2, lv_color_hex(0x20C979), 3);
    }
}

// Add a newly sequenced sonar profile to the bounded rolling history and reject
// duplicate or invalid samples before they can appear as live echoes.
static void updateSonarHistory(const BoatState &state)
{
    const SonarDisplayPreferences preferences = sonarDisplayPreferences_get();
    bool profileAdded = false;
    bool profileCleared = false;
    const sonar_display_model::ProfileView profileView = sonar_display_model::select(
        state.sonarEchoProfileValid, state.sonarEchoProfile, state.sonarEchoProfileId,
        state.sonarSimulationProfileValid, state.sonarSimulationProfile,
        state.sonarSimulationProfileId);
    const bool displayProfileValid = profileView.source != sonar_display_model::Source::None;
    const bool displayProfileIsSimulation = profileView.source == sonar_display_model::Source::Simulation;
    const uint8_t displayProfileId = profileView.profileId;
    const uint8_t *displayProfile = profileView.bins;
    if (!displayProfileValid && sonarEchoHasProfile) {
        sonarEchoHasProfile = false;
        sonarEchoCount = sonarEchoNext = 0U;
        sonarLastEchoProfileId = 0U;
        sonarLastEchoProfileWasSimulation = false;
        sonarScrollCounter = 0U;
        profileCleared = true;
    }
    if (displayProfileValid &&
        (!sonarEchoHasProfile || displayProfileId != sonarLastEchoProfileId ||
         displayProfileIsSimulation != sonarLastEchoProfileWasSimulation)) {
        const uint8_t interval = preferences.scrollSpeed == 0U ? 4U :
                                 preferences.scrollSpeed == 1U ? 2U : 1U;
        const bool retainColumn = (sonarScrollCounter++ % interval) == 0U;
        sonarLastEchoProfileId = displayProfileId;
        sonarLastEchoProfileWasSimulation = displayProfileIsSimulation;
        if (retainColumn) {
            memcpy(sonarEchoHistory[sonarEchoNext], displayProfile, SONAR_ECHO_BINS);
            sonarEchoNext = static_cast<uint8_t>((sonarEchoNext + 1U) % SONAR_ECHO_COLUMNS);
            if (sonarEchoCount < SONAR_ECHO_COLUMNS) ++sonarEchoCount;
            sonarEchoHasProfile = true;
            profileAdded = true;
            // The sound is an echo-candidate alert, not a fish species classifier.
            // With the current unsigned piezo pin, this remains a safe no-op.
            if (preferences.echoPings && state.sonarReadingValid && state.sonarRangeCm > 0U) {
                uint32_t visibleBins =
                    (static_cast<uint32_t>(state.sonarDepthCm) * SONAR_ECHO_BINS +
                     state.sonarRangeCm - 1U) / state.sonarRangeCm;
                if (visibleBins > SONAR_ECHO_BINS) visibleBins = SONAR_ECHO_BINS;
                for (uint8_t bin = 2U; bin + 2U < visibleBins; ++bin) {
                    const uint8_t amplitude = displayProfile[bin];
                    if (!displayProfileIsSimulation && amplitude >= 190U &&
                        amplitude >= displayProfile[bin - 1U] &&
                        amplitude >= displayProfile[bin + 1U]) {
                        sonarAudio_notifyEchoCandidate();
                        break;
                    }
                }
            }
        }
    }
    if (!state.sonarReadingValid)
    {
        if (sonarHistoryHasSample || sonarDepthCount != 0)
        {
            sonarHistoryHasSample = false;
            sonarDepthCount = sonarDepthNext = 0;
            sonarPlotScaleCm = 1500;
            if (sonarPlot)
                drawSonarPlot(sonarExpanded ? 720 : 330, sonarExpanded ? 220 : 210);
        }
        else if ((profileAdded || profileCleared) && sonarPlot)
            drawSonarPlot(sonarExpanded ? 720 : 330, sonarExpanded ? 220 : 210);
        return;
    }

    // The summary's measured sonar range defines the envelope's vertical axis.
    // Fall back to a depth-history scale only when the source reports no range.
    if (state.sonarEchoProfileValid && state.sonarRangeCm > 0U)
        sonarPlotScaleCm = state.sonarRangeCm;

    // The radio sample counter changes once per new Boat measurement. Ignore
    // repeated UI refreshes so the same observation is not plotted repeatedly.
    if (sonarHistoryHasSample && sonarLastSample == state.sonarSample) {
        if ((profileAdded || profileCleared) && sonarPlot)
            drawSonarPlot(sonarExpanded ? 720 : 330, sonarExpanded ? 220 : 210);
        return;
    }
    sonarHistoryHasSample = true;
    sonarLastSample = state.sonarSample;
    sonarDepthHistory[sonarDepthNext] = state.sonarDepthCm;
    sonarDepthNext = static_cast<uint8_t>((sonarDepthNext + 1) % SONAR_HISTORY_CAPACITY);
    if (sonarDepthCount < SONAR_HISTORY_CAPACITY) ++sonarDepthCount;

    // Expand the displayed range in 15 m increments, but never shrink it while
    // the current fresh history is visible.
    if (state.sonarDepthCm > sonarPlotScaleCm)
        sonarPlotScaleCm = static_cast<uint16_t>(((state.sonarDepthCm + 1499U) / 1500U) * 1500U);

    if (sonarPlot)
        drawSonarPlot(sonarExpanded ? 720 : 330, sonarExpanded ? 220 : 210);
}

// Build a deterministic, display-only profile so the echogram and radar overlay
// can be reviewed before the physical sonar acquisition path is commissioned.
// Synthetic data never enters BoatState, telemetry, alarms, or the audio driver.
static void updateSonarReplay(uint32_t nowMs)
{
    if (!sonarReplayActive || static_cast<uint32_t>(nowMs - sonarReplayLastTickMs) < 220U)
        return;
    sonarReplayLastTickMs = nowMs;

    uint8_t *profile = sonarEchoHistory[sonarEchoNext];
    memset(profile, 0, SONAR_ECHO_BINS);

    // A dim textured water column and a soft bottom return make the scrolling
    // profile readable while the two stronger peaks exercise range pings.
    const uint8_t phase = static_cast<uint8_t>(sonarReplayProfileId % 7U);
    for (uint8_t bin = 0U; bin < SONAR_ECHO_BINS; ++bin) {
        const uint8_t ripple = static_cast<uint8_t>((bin * 13U + phase * 17U) % 11U);
        profile[bin] = bin >= 59U && bin <= 88U
            ? static_cast<uint8_t>(38U + (bin - 59U) * 2U + ripple)
            : static_cast<uint8_t>(3U + ripple);
    }

    const int16_t drift = static_cast<int16_t>(phase % 5U) - 2;
    const int16_t peakCenters[2] = {
        static_cast<int16_t>(18 + drift),
        static_cast<int16_t>(37 - drift)
    };
    const uint8_t peakShape[5] = {202U, 226U, 244U, 224U, 200U};
    for (uint8_t peak = 0U; peak < 2U; ++peak) {
        for (int8_t offset = -2; offset <= 2; ++offset) {
            const int16_t bin = peakCenters[peak] + offset;
            if (bin >= 0 && bin < static_cast<int16_t>(SONAR_ECHO_BINS))
                profile[bin] = peakShape[offset + 2];
        }
    }

    sonarEchoNext = static_cast<uint8_t>((sonarEchoNext + 1U) % SONAR_ECHO_COLUMNS);
    if (sonarEchoCount < SONAR_ECHO_COLUMNS) ++sonarEchoCount;
    sonarEchoHasProfile = true;
    sonarLastEchoProfileId = ++sonarReplayProfileId;
    sonarTopViewDepthValid = true;
    sonarTopViewDepthCm = 750U;
    sonarTopViewRangeCm = 1500U;
    sonarPlotScaleCm = sonarTopViewRangeCm;

    // Reuse the production renderer. Its ring markers intentionally carry no
    // bearing; the simulator never sounds the real piezo alert output.
    if (sonarPlot)
        drawSonarPlot(sonarExpanded ? 720U : 330U, sonarExpanded ? 220U : 210U);
}

// Enable or stop the explicitly simulated replay without changing measured data.
static void setSonarReplayEnabled(bool enabled)
{
    sonarReplayActive = enabled;
    sonarReplayLastTickMs = 0U;
    sonarReplayProfileId = 0U;
    sonarEchoCount = sonarEchoNext = sonarDepthCount = sonarDepthNext = 0U;
    sonarScrollCounter = 0U;
    sonarLastEchoProfileId = sonarLastSample = 0U;
    sonarEchoHasProfile = sonarHistoryHasSample = false;
    sonarTopViewDepthValid = false;
    sonarTopViewDepthCm = sonarTopViewRangeCm = 0U;
    sonarPlotScaleCm = 1500U;
    memset(sonarEchoHistory, 0, sizeof(sonarEchoHistory));

    if (sonarReplayButtonLabel)
        lv_label_set_text(sonarReplayButtonLabel, enabled ? "DEMO ON" : "DEMO");
    if (sonarReplayButton)
        lv_obj_set_style_bg_color(sonarReplayButton,
            lv_color_hex(enabled ? 0x246B38 : 0x174F92), LV_PART_MAIN);

    if (enabled) updateSonarReplay(millis());
    if (sonarPlot)
        drawSonarPlot(sonarExpanded ? 720U : 330U, sonarExpanded ? 220U : 210U);
}

// Build the sonar display, top-view echo circle, range controls and simulation label.
static void createSonarPanel()
{
    sonarPanel = createPanel(contentPanel, 400, 5, 385, 315);
    sonarTitle = createLabel(sonarPanel, "СОНАР • ДЪЛБОЧИНА", 12, 8);
    weatherLabel=createLabel(sonarPanel,"BMP: --.-°C  ---- hPa",150,8);
    sonarDepthLabel=createLabel(sonarPanel,"ДЪЛБОЧИНА  --.- m",12,30);
    waterTemperatureLabel=createLabel(sonarPanel,"ВОДА  --.-°C",220,30);
    sonarPlot = lv_obj_create(sonarPanel);
    lv_obj_set_pos(sonarPlot, 42, 52); lv_obj_set_size(sonarPlot, 330, 210);
    lv_obj_set_style_bg_color(sonarPlot, lv_color_hex(0x06101B), LV_PART_MAIN);
    lv_obj_set_style_border_width(sonarPlot, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(sonarPlot, lv_color_hex(0x28618A), LV_PART_MAIN);
    lv_obj_set_style_pad_all(sonarPlot, 0, LV_PART_MAIN);
    lv_obj_set_scrollable(sonarPlot, false);
    sonarEchoCanvas = lv_canvas_create(sonarPlot);
    lv_canvas_set_buffer(sonarEchoCanvas, sonarEchoPixels, SONAR_ECHO_COLUMNS,
                         SONAR_ECHO_BINS, LV_COLOR_FORMAT_RGB565);
    lv_obj_set_pos(sonarEchoCanvas, 0, 0);
    lv_image_set_antialias(sonarEchoCanvas, false);
    sonarTopViewCanvas = lv_canvas_create(sonarPlot);
    lv_canvas_set_buffer(sonarTopViewCanvas, sonarTopViewPixels, SONAR_TOP_VIEW_SIZE,
                         SONAR_TOP_VIEW_SIZE, LV_COLOR_FORMAT_RGB565);
    lv_obj_set_hidden(sonarTopViewCanvas, true);
    lv_image_set_antialias(sonarTopViewCanvas, false);
    sonarNorthLabel=lv_label_create(sonarPlot);
    lv_label_set_text(sonarNorthLabel,"N");
    lv_obj_set_style_text_color(sonarNorthLabel,lv_color_hex(0xD9EDF9),LV_PART_MAIN);
    lv_obj_set_hidden(sonarNorthLabel, true);
    drawSonarPlot(330,210);
    sonarScaleLabels[0]=createLabel(sonarPanel,"15",8,52);
    sonarScaleLabels[1]=createLabel(sonarPanel,"10",4,103);
    sonarScaleLabels[2]=createLabel(sonarPanel,"5",8,155);
    sonarScaleLabels[3]=createLabel(sonarPanel,"0",8,207);
    sonarViewHint=createLabel(sonarPanel,"ЕХОГРАМА: САМО ОТ ПОЛУЧЕНА ИЗМЕРЕНА АМПЛИТУДА",12,270);
    sonarStatus=createLabel(sonarPanel,"СОНАР: НЯМА СВЕЖИ ДАННИ",12,289);
    sonarReplayButton=lv_button_create(sonarPanel);
    lv_obj_set_size(sonarReplayButton,96,26);lv_obj_set_pos(sonarReplayButton,160,5);
    lv_obj_set_style_bg_color(sonarReplayButton,lv_color_hex(0x174F92),LV_PART_MAIN);
    lv_obj_set_style_radius(sonarReplayButton,6,LV_PART_MAIN);
    sonarReplayButtonLabel=lv_label_create(sonarReplayButton);
    lv_label_set_text(sonarReplayButtonLabel,"DEMO");lv_obj_center(sonarReplayButtonLabel);
    lv_obj_add_event_cb(sonarReplayButton,[](lv_event_t *event){
        if(lv_event_get_code(event)!=LV_EVENT_CLICKED)return;
        lv_event_stop_bubbling(event);
        setSonarReplayEnabled(!sonarReplayActive);
    },LV_EVENT_CLICKED,nullptr);
    sonarPowerButton=lv_button_create(sonarPanel);
    lv_obj_set_size(sonarPowerButton,108,26);lv_obj_set_pos(sonarPowerButton,266,5);
    lv_obj_set_style_bg_color(sonarPowerButton,lv_color_hex(0x246B38),LV_PART_MAIN);
    lv_obj_set_style_radius(sonarPowerButton,6,LV_PART_MAIN);
    sonarPowerButtonLabel=lv_label_create(sonarPowerButton);
    lv_label_set_text(sonarPowerButtonLabel,"Sonar On");lv_obj_center(sonarPowerButtonLabel);
    lv_obj_add_event_cb(sonarPowerButton,[](lv_event_t *event){
        if(lv_event_get_code(event)!=LV_EVENT_CLICKED)return;
        lv_event_stop_bubbling(event);
        if (sonarPowerRequestPending) return;
        uint16_t commandId = 0U;
        const bool requestedEnabled = !sonarPowerStateKnown || sonarSoftwareStandby;
        if (!boatCommands_setSonarEnabled(requestedEnabled, &commandId)) {
            if (sonarStatus) lv_label_set_text(sonarStatus, "СОНАР: ЗАЯВКАТА НЕ Е ИЗПРАТЕНА");
            return;
        }
        sonarPowerRequestedEnabled = requestedEnabled;
        sonarPowerCommandId = commandId;
        sonarPowerRequestPending = true;
        lv_obj_add_state(sonarPowerButton, LV_STATE_DISABLED);
        if (sonarStatus) lv_label_set_text(sonarStatus, "СОНАР: ЧАКА ПОТВЪРЖДЕНИЕ ОТ КОПРОЦЕСОРА");
    },LV_EVENT_CLICKED,nullptr);
    lv_obj_set_clickable(sonarPanel, true);
    lv_obj_add_event_cb(sonarPanel, sonarTouchEvent, LV_EVENT_CLICKED, nullptr);
}

// Touchscreen mode controls share the same command path as physical keys.
static void touchManualEvent(lv_event_t *event)
{
    if (lv_event_get_code(event)==LV_EVENT_CLICKED) boatCommands_setMode(MODE_MANUAL);
}
// Request the mission-start transition only from the current safe UI state.
static void touchAutopilotEvent(lv_event_t *event)
{
    if (lv_event_get_code(event)==LV_EVENT_CLICKED) boatCommands_setMode(MODE_AUTOPILOT);
}
// Request Home for an already active mission through the validated command API.
static void touchReturnEvent(lv_event_t *event)
{
    if (lv_event_get_code(event)==LV_EVENT_CLICKED) boatCommands_setMode(MODE_RETURN_HOME);
}
// Open mission planning and return to the main display when planning closes.
static void openMissionEvent(lv_event_t *event)
{
    if (lv_event_get_code(event)==LV_EVENT_CLICKED) missionUI_open(mainScreen);
}

// Open the joystick calibration screen.
static void openJoystickCalibrationEvent(lv_event_t *event)
{
    // Respond only to a completed button click.
    if (lv_event_get_code(event) != LV_EVENT_CLICKED)
    {
        return;
    }

    // Open calibration and remember the main screen.
    joystickCalibrationUI_open(mainScreen);
}


// --------------------------------------------------
// CREATE FOOTER
// --------------------------------------------------

static void createFooter()
{
    // Create the bottom control panel.
    footerPanel = createPanel(
        mainScreen,
        0,
        SCREEN_HEIGHT - FOOTER_HEIGHT,
        SCREEN_WIDTH,
        FOOTER_HEIGHT
    );

    // Create the emergency STOP button.
    stopButton = lv_button_create(footerPanel);
    styleTouchButton(stopButton, COLOR_RED);

    // Set the STOP button size.
    lv_obj_set_size(stopButton, 210, 46);

    // Position the STOP button on the right.
    lv_obj_set_pos(stopButton, 570, 47);

    // Set the STOP button background colour.
    lv_obj_set_style_bg_color(
        stopButton,
        COLOR_RED,
        LV_PART_MAIN
    );

    // Create the STOP button text.
    lv_obj_t *stopLabel = lv_label_create(stopButton);

    // Set the button text.
    lv_label_set_text(stopLabel, "СТОП");

    // Centre the text.
    lv_obj_center(stopLabel);

    // Register the emergency stop event.
    lv_obj_add_event_cb(
        stopButton,
        stopTouchEvent,
        LV_EVENT_CLICKED,
        nullptr
    );

    // Compact touchscreen mode controls. Boat-side command policy remains authoritative.
    lv_obj_t *manualButton = lv_button_create(footerPanel);
    styleTouchButton(manualButton, lv_color_hex(0x174F92));
    lv_obj_set_size(manualButton, 105, 44); lv_obj_set_pos(manualButton, 10, 47);
    lv_label_set_text(lv_label_create(manualButton), "РЪЧНО"); lv_obj_center(lv_obj_get_child(manualButton,0));
    lv_obj_add_event_cb(manualButton,touchManualEvent,LV_EVENT_CLICKED,nullptr);
    lv_obj_t *autoButton = lv_button_create(footerPanel);
    styleTouchButton(autoButton, lv_color_hex(0x174F92));
    lv_obj_set_size(autoButton, 118, 44); lv_obj_set_pos(autoButton, 120, 47);
    lv_label_set_text(lv_label_create(autoButton), "АВТОПИЛОТ"); lv_obj_center(lv_obj_get_child(autoButton,0));
    lv_obj_add_event_cb(autoButton,touchAutopilotEvent,LV_EVENT_CLICKED,nullptr);
    lv_obj_t *returnButton = lv_button_create(footerPanel);
    styleTouchButton(returnButton, lv_color_hex(0x174F92));
    lv_obj_set_size(returnButton, 110, 44); lv_obj_set_pos(returnButton, 248, 47);
    lv_label_set_text(lv_label_create(returnButton), "КЪМ ДОМА"); lv_obj_center(lv_obj_get_child(returnButton,0));
    lv_obj_add_event_cb(returnButton,touchReturnEvent,LV_EVENT_CLICKED,nullptr);
    lv_obj_t *missionButton = lv_button_create(footerPanel);
    styleTouchButton(missionButton, lv_color_hex(0x174F92));
    lv_obj_set_size(missionButton, 100, 44); lv_obj_set_pos(missionButton, 365, 47);
    lv_label_set_text(lv_label_create(missionButton), "МИСИЯ"); lv_obj_center(lv_obj_get_child(missionButton,0));
    lv_obj_add_event_cb(missionButton,openMissionEvent,LV_EVENT_CLICKED,nullptr);

    // Show live input validity and calibration status, not a generic reminder.
    inputStatusLabel = createLabel(footerPanel, "СТИКОВЕ: НЕСЪПРОВЕРЕНИ", 15, 4);
    lv_obj_set_width(inputStatusLabel, 380);
    lv_label_set_long_mode(inputStatusLabel, LV_LABEL_LONG_DOT);
    lightStatusLabel=createLabel(footerPanel,"СВЕТЛИНИ: НЕАКТИВНИ",15,24);
    lv_obj_set_width(lightStatusLabel,380);
    lv_label_set_long_mode(lightStatusLabel,LV_LABEL_LONG_DOT);
    safetyStatusLabel = createLabel(footerPanel, "STOP: НЕИЗВЕСТНО", 410, 4);
    lv_obj_set_width(safetyStatusLabel, 380);
    lv_label_set_long_mode(safetyStatusLabel, LV_LABEL_LONG_DOT);
    // R30F separate line never replaces the STOP/low-battery alert.
    diagnosticStatusLabel = createLabel(footerPanel,
        "ДИАГН.: НЯМА ДАННИ (НЕПОТВ.)", 410, 24);
    lv_obj_set_width(diagnosticStatusLabel, 380);
    lv_label_set_long_mode(diagnosticStatusLabel, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_color(diagnosticStatusLabel,COLOR_MUTED,LV_PART_MAIN);
    // Create a button for joystick calibration.
lv_obj_t *sticksButton = lv_button_create(footerPanel);
styleTouchButton(sticksButton, lv_color_hex(0x174F92));

// Set its size.
lv_obj_set_size(sticksButton, 80, 42);

// Position in the footer row, before STOP.
lv_obj_set_pos(sticksButton, 470, 47);

// Create the button label.
lv_obj_t *sticksLabel = lv_label_create(sticksButton);

// Set its text.
lv_label_set_text(sticksLabel, "КАЛИБР.");

// Centre the text.
lv_obj_center(sticksLabel);

// Register the button event.
lv_obj_add_event_cb(
    sticksButton,
    openJoystickCalibrationEvent,
    LV_EVENT_CLICKED,
    nullptr
);
}

// --------------------------------------------------
// INITIALISE THE COMPLETE SCREEN
// --------------------------------------------------

// Construct the main Remote telemetry screen on the active LVGL screen after
// display initialization, attach its header/map/sonar/footer panels, and paint
// the initial cached Boat state. This is a one-time screen setup operation.
void createBoatScreen()
{
    mapSource_begin();

    // Get the active LVGL screen.
    mainScreen = lv_screen_active();

    // Set the main background colour.
    lv_obj_set_style_bg_color(
        mainScreen,
        COLOR_BACKGROUND,
        LV_PART_MAIN
    );

    // Remove the main screen scrolling behaviour.
    lv_obj_set_scrollable(mainScreen, false);

    // Create the top status bar.
    createHeader();

    // Create the main content container.
    contentPanel = createPanel(
        mainScreen,
        5,
        HEADER_HEIGHT + 3,
        790,
        325
    );

    // Create the map panel.
    createMapPanel();

    // Create the sonar panel.
    createSonarPanel();

    // Create the bottom control bar.
    createFooter();

    // Display initial boat information.
    updateBoatScreen(boatState);
}

// Load the main interface and release startup widgets after readiness or operator input.
static void finishStartupScreen(lv_event_t *event)
{
    if (event && lv_event_get_code(event) != LV_EVENT_CLICKED)
        return;
    if (!startupScreen || !mainScreen)
        return;

    // This only opens the normal interface. Existing command, STOP and actuator
    // readiness checks remain authoritative after the operator continues.
    lv_screen_load(mainScreen);
    lv_obj_delete_async(startupScreen);
    startupScreen = nullptr;
    startupSummaryLabel = nullptr;
    startupContinueButton = nullptr;
    for (auto &row : startupRows)
        row = nullptr;
    for (auto &dot : startupDots)
        dot = nullptr;
}

// Create the hardware-readiness loading view before transitioning to the main UI.
void boatUI_beginStartupScreen(bool joystickReady, bool buttonsReady)
{
    if (!mainScreen || startupScreen)
        return;

    // The main UI is created first so initialization stays unchanged. Load a
    // separate temporary screen to make the already-available checks visible.
    startupJoystickReady = joystickReady;
    startupButtonsReady = buttonsReady;
    startupStartedMs = millis();
    startupScreen = lv_obj_create(nullptr);
    lv_obj_set_size(startupScreen, SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_set_style_bg_color(startupScreen, COLOR_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_border_width(startupScreen, 0, LV_PART_MAIN);
    lv_obj_set_scrollable(startupScreen, false);

    lv_obj_t *title = createLabel(startupScreen, "FLYTEC REMOTE", 36, 28);
    lv_obj_set_style_text_color(title, COLOR_TEXT, LV_PART_MAIN);
    lv_obj_t *subtitle = createLabel(startupScreen, "STARTUP STATUS", 38, 64);
    lv_obj_set_style_text_color(subtitle, COLOR_MUTED, LV_PART_MAIN);

    static const char *initialRows[8] = {
        "REMOTE DISPLAY / TOUCH: READY",
        "JOYSTICK ADC: CHECKING",
        "PHYSICAL CONTROLS: CHECKING",
        "BOAT RADIO: WAITING FOR BOAT",
        "GPS: WAITING FOR FIX",
        "SONAR: WAITING FOR DATA",
        "BMP280 / WATER TEMPERATURE: WAITING FOR DATA",
        "SD MAP STORAGE: CHECKING"
    };
    for (uint8_t i = 0; i < 8; ++i) {
        const int rowY = 108 + i * 36;
        startupDots[i] = lv_obj_create(startupScreen);
        lv_obj_set_size(startupDots[i], 10, 10);
        lv_obj_set_pos(startupDots[i], 20, rowY + 4);
        lv_obj_set_style_bg_color(startupDots[i], COLOR_YELLOW, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(startupDots[i], LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_border_width(startupDots[i], 0, LV_PART_MAIN);
        lv_obj_set_style_radius(startupDots[i], LV_RADIUS_CIRCLE, LV_PART_MAIN);
        startupRows[i] = createLabel(startupScreen, initialRows[i], 42, rowY);
        lv_obj_set_style_text_color(startupRows[i], COLOR_TEXT, LV_PART_MAIN);
        lv_obj_set_width(startupRows[i], 700);
        lv_label_set_long_mode(startupRows[i], LV_LABEL_LONG_DOT);
    }
    startupSummaryLabel = createLabel(startupScreen,
        "CONTROL STATUS: WAITING FOR BOAT SAFETY STATUS", 38, 398);
    lv_obj_set_style_text_color(startupSummaryLabel, COLOR_YELLOW, LV_PART_MAIN);
    lv_obj_t *footer = createLabel(startupScreen,
        "Sensors and maps are optional; manual-control safety gates remain active.",
        38, 438);
    lv_obj_set_style_text_color(footer, COLOR_MUTED, LV_PART_MAIN);
    startupContinueButton = lv_button_create(startupScreen);
    styleTouchButton(startupContinueButton, lv_color_hex(0x174F92));
    lv_obj_set_size(startupContinueButton, 176, 42);
    lv_obj_set_pos(startupContinueButton, 586, 425);
    lv_obj_t *continueLabel = lv_label_create(startupContinueButton);
    lv_label_set_text(continueLabel, "OPEN CONTROLS");
    lv_obj_center(continueLabel);
    lv_obj_add_event_cb(startupContinueButton, finishStartupScreen, LV_EVENT_CLICKED, nullptr);

    lv_screen_load(startupScreen);
    updateBoatScreen(boatState);
}

// Refresh readiness rows and enter the main UI only after safe manual-control
// readiness is stable; the explicit continue button remains available meanwhile.
static void updateStartupScreen(const BoatState &state)
{
    if (!startupScreen)
        return;

    const auto setRow = [](uint8_t index, const char *text, bool ready) {
        lv_label_set_text(startupRows[index], text);
        const lv_color_t statusColor = ready ? COLOR_GREEN : COLOR_YELLOW;
        lv_obj_set_style_text_color(startupRows[index], statusColor, LV_PART_MAIN);
        lv_obj_set_style_bg_color(startupDots[index], statusColor, LV_PART_MAIN);
    };
    setRow(0, "REMOTE DISPLAY / TOUCH: READY", true);
    setRow(1, startupJoystickReady
        ? "JOYSTICK ADC: READY" : "JOYSTICK ADC: UNAVAILABLE - OUTPUT INHIBITED",
        startupJoystickReady);
    setRow(2, startupButtonsReady
        ? "PHYSICAL CONTROLS: READY" : "PHYSICAL CONTROLS: UNAVAILABLE",
        startupButtonsReady);
    setRow(3, state.radioConnected
        ? "BOAT RADIO: CONNECTED" : "BOAT RADIO: WAITING / NOT COMMISSIONED",
        state.radioConnected);
    setRow(4, state.gpsValid ? "GPS: FIX RECEIVED" : "GPS: WAITING FOR FIX",
        state.gpsValid);
    setRow(5, state.sonarReadingValid
        ? "SONAR: READING RECEIVED" : "SONAR: WAITING FOR DATA / STANDBY",
        state.sonarReadingValid);
    const bool environmentalReady = state.weatherValid && state.waterTemperatureValid;
    const char *environmentalText = environmentalReady
        ? "BMP280 / WATER TEMPERATURE: READY"
        : (state.weatherValid ? "BMP280: READY  |  WATER SENSOR: WAITING"
           : (state.waterTemperatureValid ? "BMP280: WAITING  |  WATER SENSOR: READY"
              : "BMP280 / WATER TEMPERATURE: WAITING"));
    setRow(6, environmentalText, environmentalReady);
    setRow(7, state.sdCardReady
        ? (state.offlineMapReady ? "SD / OFFLINE MAP: READY" : "SD: READY  |  OFFLINE MAP: NOT INSTALLED")
        : "SD STORAGE: UNAVAILABLE (OPTIONAL)", state.sdCardReady && state.offlineMapReady);

    // Green means the same primary/manual/STOP/interlock evidence required by
    // ordinary controls is present; sensor rows below do not falsely gate it.
    const bool controlReady = startupJoystickReady && startupButtonsReady &&
        state.radioConnected && state.radioPrimaryConnected &&
        state.radioActiveLink == RADIO_UI_NRF_PRIMARY &&
        state.emergencyStopConfirmed && !state.emergencyStop &&
        state.mode == MODE_MANUAL && !state.failsafeActive &&
        state.actuatorSafetyReady && boatRadio_primaryConnected() &&
        boatRadio_manualModeConfirmed();
    if (controlReady) {
        if (!startupReadyTiming) {
            startupReadySinceMs = millis();
            startupReadyTiming = true;
        }
        lv_label_set_text(startupSummaryLabel, "CONTROL STATUS: READY - OPENING CONTROLS");
        lv_obj_set_style_text_color(startupSummaryLabel, COLOR_GREEN, LV_PART_MAIN);
        const uint32_t now = millis();
        if (static_cast<uint32_t>(now - startupStartedMs) >= 2600U &&
            static_cast<uint32_t>(now - startupReadySinceMs) >= 1000U) {
            finishStartupScreen(nullptr);
        }
    } else {
        startupReadyTiming = false;
        lv_label_set_text(startupSummaryLabel,
            "CONTROL STATUS: WAITING - REVIEW BOAT LINK / STOP / INTERLOCKS");
        lv_obj_set_style_text_color(startupSummaryLabel, COLOR_YELLOW, LV_PART_MAIN);
    }
}

// --------------------------------------------------
// EXPAND OR RESTORE MAP
// --------------------------------------------------

void toggleMapPanel()
{
    // Switch the expanded state.
    mapExpanded = !mapExpanded;

    // Hide sonar while map is expanded.
    if (mapExpanded)
    {
        sonarExpanded = false;

        // Hide the sonar panel.
        lv_obj_set_hidden(sonarPanel, true);

        // Expand map to fill the content area.
        lv_obj_set_pos(mapPanel, 5, 5);

        lv_obj_set_size(mapPanel, 780, 315);
        lv_obj_set_size(mapViewport, 760, 220);
    }
    else
    {
        // Restore the original map dimensions.
        lv_obj_set_pos(mapPanel, 5, 5);

        lv_obj_set_size(mapPanel, 385, 315);
        lv_obj_set_size(mapViewport, 369, 190);

        // Show sonar again.
        lv_obj_set_hidden(sonarPanel, false);
    }
}

// --------------------------------------------------
// EXPAND OR RESTORE SONAR
// --------------------------------------------------

void toggleSonarPanel()
{
    // Switch the expanded state.
    sonarExpanded = !sonarExpanded;

    // Hide map while sonar is expanded.
    if (sonarExpanded)
    {
        mapExpanded = false;

        // Hide the map panel.
        lv_obj_set_hidden(mapPanel, true);

        // Expand sonar to fill the content area.
        lv_obj_set_pos(sonarPanel, 5, 5);

        lv_obj_set_size(sonarPanel, 780, 315);
        lv_obj_set_size(sonarPlot, 720, 220);
        lv_obj_set_pos(sonarPowerButton,658,5);
        lv_obj_set_pos(sonarReplayButton,548,5);
        drawSonarPlot(720,220);
    }
    else
    {
        // Restore the original sonar dimensions.
        lv_obj_set_pos(sonarPanel, 400, 5);

        lv_obj_set_size(sonarPanel, 385, 315);
        lv_obj_set_size(sonarPlot, 330, 210);
        lv_obj_set_pos(sonarPowerButton,266,5);
        lv_obj_set_pos(sonarReplayButton,160,5);
        drawSonarPlot(330,210);

        // Show map again.
        lv_obj_set_hidden(mapPanel, false);
    }
}

// --------------------------------------------------
// UPDATE DISPLAYED BOAT INFORMATION
// --------------------------------------------------

static void updateMapMissionMarkers(const BoatState &state)
{
    MapRendererWaypoint points[16]={};
    for(uint8_t i=0;i<16;i++){float lat=0,lon=0;bool bait=false,hook=false;points[i].valid=missionUI_getWaypoint(i,&lat,&lon,&bait,&hook);points[i].lat=lat;points[i].lon=lon;points[i].bait=bait;points[i].hook=hook;}
    float hlat=0,hlon=0;bool hv=missionUI_getHome(&hlat,&hlon);
    bool fresh=state.gpsValid&&(uint32_t)(millis()-state.gpsLastUpdateMs)<=2000U;
    mapRenderer_update(fresh,state.latitude,state.longitude,state.headingValid,state.heading,hv,hlat,hlon,points,(uint8_t)missionUI_getSelectedIndex(),state.mode==MODE_RETURN_HOME);
    if(mapZoomLabel){char z[8];snprintf(z,sizeof(z),"Z%u",(unsigned)mapRenderer_getZoom());lv_label_set_text(mapZoomLabel,z);}
}

// Apply one consolidated state snapshot to every visible Boat, map, sonar,
// battery and mission widget; this function performs UI updates only.
void updateBoatScreen(const BoatState &state)
{
    updateStartupScreen(state);
    sonarAudio_poll(millis());
    if (sonarPowerRequestPending) {
        RadioCommandAckRecord ack{};
        if (boatRadio_getCommandAck(sonarPowerCommandId, ack)) {
            if (ack.state == RADIO_CMD_ACK_EXECUTED) {
                sonarPowerRequestPending = false;
                sonarPowerStateKnown = true;
                sonarSoftwareStandby = !sonarPowerRequestedEnabled;
                lv_label_set_text(sonarPowerButtonLabel, sonarSoftwareStandby ? "Sonar On" : "Sonar Off");
                lv_obj_set_style_bg_color(sonarPowerButton,
                    lv_color_hex(sonarSoftwareStandby ? 0x246B38 : 0x7A342B), LV_PART_MAIN);
                lv_obj_clear_state(sonarPowerButton, LV_STATE_DISABLED);
                if (sonarSoftwareStandby) {
                    sonarEchoCount = sonarEchoNext = sonarDepthCount = sonarDepthNext = 0U;
                    sonarEchoHasProfile = sonarHistoryHasSample = false;
                }
                drawSonarPlot(sonarExpanded ? 720U : 330U, sonarExpanded ? 220U : 210U);
            // A duplicate ACK ends tracking but does not confirm the peer's current power state.
            } else if (ack.state == RADIO_CMD_ACK_DUPLICATE ||
                       ack.state == RADIO_CMD_ACK_REJECTED ||
                       ack.state == RADIO_CMD_ACK_TIMEOUT) {
                sonarPowerRequestPending = false;
                sonarPowerStateKnown = false;
                sonarSoftwareStandby = false;
                lv_label_set_text(sonarPowerButtonLabel, "Sonar On");
                lv_obj_set_style_bg_color(sonarPowerButton,
                    lv_color_hex(0x246B38), LV_PART_MAIN);
                lv_obj_clear_state(sonarPowerButton, LV_STATE_DISABLED);
                if (sonarStatus) lv_label_set_text(sonarStatus, "СОНАР: НЕПОТВЪРДЕН СТАТУС / ОТКАЗ");
            }
        }
    }
    const bool headingChanged = sonarBoatHeadingValid != state.headingValid ||
        (state.headingValid && fabsf(sonarBoatHeadingDeg - state.heading) >= 0.5f);
    sonarBoatHeadingValid = state.headingValid;
    if (sonarBoatHeadingValid) sonarBoatHeadingDeg = state.heading;
    sonarTopViewDepthValid = sonarReplayActive || state.sonarSimulationProfileValid ||
        (!sonarSoftwareStandby && state.sonarReadingValid && state.sonarDepthCm > 0U);
    sonarTopViewDepthCm = (sonarReplayActive || state.sonarSimulationProfileValid) ? 750U :
        (sonarTopViewDepthValid ? state.sonarDepthCm : 0U);
    sonarTopViewRangeCm = (sonarReplayActive || state.sonarSimulationProfileValid) ? 1500U : state.sonarRangeCm;
    // Append each new depth summary and completed measured echo profile once.
    if (sonarReplayActive) updateSonarReplay(millis());
    else if (!sonarSoftwareStandby) updateSonarHistory(state);
    if (!sonarSoftwareStandby && headingChanged && sonarPlot)
        drawSonarPlot(sonarExpanded ? 720U : 330U, sonarExpanded ? 220U : 210U);
    if (sonarPowerRequestPending) {
        if (sonarStatus) lv_label_set_text(sonarStatus, "СОНАР: ЧАКА ПОТВЪРЖДЕНИЕ ОТ КОПРОЦЕСОРА");
    } else if (sonarReplayActive || state.sonarSimulationProfileValid) {
        if (sonarStatus) lv_label_set_text(sonarStatus, "СИМУЛАЦИЯ • ЕХО-ПИНГОВЕ • ЗВУК ИЗКЛ.");
        if (sonarViewHint) lv_label_set_text(sonarViewHint, "DEMO: СИНТЕТИЧНИ ДАННИ • ХАРДУЕРЪТ НЕ СЕ ЧЕТЕ");
    } else if (sonarSoftwareStandby) {
        if (sonarStatus) lv_label_set_text(sonarStatus, "SONAR OFF REQUEST ACK • SLEEP/AFE UNVERIFIED");
        if (sonarViewHint) lv_label_set_text(sonarViewHint, "STANDBY: НЯМА ОБРАБОТКА НА ПРОФИЛИ ОТ ДИСТАНЦИОННОТО");
    }
    if(weatherLabel){
      char w[80];
      if(state.weatherValid)snprintf(w,sizeof(w),"BMP: %.1f°C  %.1f hPa",state.temperatureCentiC/100.0f,state.pressurePa/100.0f);
      else snprintf(w,sizeof(w),"BMP: --.-°C  ---- hPa");
      lv_label_set_text(weatherLabel,w);
    }
    if(sonarDepthLabel){char d[48];
      if(sonarReplayActive || state.sonarSimulationProfileValid)snprintf(d,sizeof(d),"ДЪЛБОЧИНА  DEMO %.1f m",sonarTopViewDepthCm/100.0f);
      else if(sonarSoftwareStandby)snprintf(d,sizeof(d),"ДЪЛБОЧИНА  STANDBY");
      else if(state.sonarReadingValid)snprintf(d,sizeof(d),"ДЪЛБОЧИНА  %.2f m",state.sonarDepthCm/100.0f);
      else snprintf(d,sizeof(d),"ДЪЛБОЧИНА  --.- m");
      lv_label_set_text(sonarDepthLabel,d);
    }
    if(waterTemperatureLabel){char t[40];
      if(state.waterTemperatureValid)snprintf(t,sizeof(t),"ВОДА  %.1f°C",state.waterTemperatureCentiC/100.0f);
      else snprintf(t,sizeof(t),"ВОДА  --.-°C");
      lv_label_set_text(waterTemperatureLabel,t);
    }
    if (sonarStatus)
    {
        if (sonarPowerRequestPending) {
            lv_label_set_text(sonarStatus, "СОНАР: ЧАКА ПОТВЪРЖДЕНИЕ ОТ КОПРОЦЕСОРА");
        } else if (sonarReplayActive) {
            lv_label_set_text(sonarStatus, "СИМУЛАЦИЯ • ЕХО-ПИНГОВЕ • ЗВУК ИЗКЛ.");
        } else if (sonarSoftwareStandby && sonarPowerStateKnown) {
            lv_label_set_text(sonarStatus, "SONAR OFF REQUEST ACK • SLEEP/AFE UNVERIFIED");
        } else if (state.sonarSimulationProfileValid) {
            lv_label_set_text(sonarStatus, "СОНАР: СИМУЛАЦИЯ • НЕ Е РЕАЛНО ИЗМЕРВАНЕ");
        } else if (sonarPowerStateKnown && !state.sonarReadingValid &&
                   !state.sonarEchoProfileValid) {
            // An ON acknowledgement confirms command handling only; live data is
            // separate evidence that the acquisition path is producing readings.
            lv_label_set_text(sonarStatus, "SONAR ON REQUEST ACK • LIVE DATA UNVERIFIED");
        } else if (!sonarPowerStateKnown) {
            lv_label_set_text(sonarStatus, "СОНАР: НЕИЗВЕСТНО СЪСТОЯНИЕ • НАТИСНИ ON");
        } else if (sonarTopViewDepthValid) {
            if (!state.sonarEchoProfileValid) {
                lv_label_set_text(sonarStatus, "НЯМА СВЕЖ ЕХО-ПРОФИЛ");
            } else if (sonarBoatHeadingValid) {
                lv_label_set_text(sonarStatus, "ЕХО: OK • ЗЕЛЕНО=КУРС • ПИНГОВЕ БЕЗ АЗИМУТ");
            } else {
                lv_label_set_text(sonarStatus, "ЕХО: OK • КУРС/АЗИМУТ НЕ Е НАЛИЧЕН");
            }
        } else if (state.sonarEchoProfileValid) {
            lv_label_set_text(sonarStatus, "ЕХОГРАМА: ПОЛУЧЕН ИЗМЕРЕН ПРОФИЛ");
        } else {
            const char *statusText = !state.sonarReadingValid ? "СОНАР: НЯМА СВЕЖИ ДАННИ" :
                (state.sonarHealth == 2 ? "DBT: САМО ДЪЛБОЧИНА / ЕХО НЕИЗВЕСТНО" :
                 "СОНАР: СВЕЖО РЕЗЮМЕ; НЯМА ПРОФИЛ");
            lv_label_set_text(sonarStatus, statusText);
        }
        const SonarDisplayPreferences preferences = sonarDisplayPreferences_get();
        if (!sonarSoftwareStandby && !sonarReplayActive && !state.sonarSimulationProfileValid && sonarTopViewDepthValid && preferences.shallowAlarm &&
            sonarTopViewDepthCm <= static_cast<uint32_t>(preferences.shallowDepthMeters) * 100U) {
            lv_label_set_text(sonarStatus, "АЛАРМА: ПЛИТКА ВОДА");
        } else if (!sonarSoftwareStandby && !sonarReplayActive && !state.sonarSimulationProfileValid && sonarTopViewDepthValid && preferences.deepAlarm &&
                   sonarTopViewDepthCm >= static_cast<uint32_t>(preferences.deepDepthMeters) * 100U) {
            lv_label_set_text(sonarStatus, "АЛАРМА: ГОЛЯМА ДЪЛБОЧИНА");
        }
    }
    // Update the GPS coordinate display only when telemetry reports a valid fix.
    if (state.gpsValid)
    {
        char coordinateText[80];
        snprintf(
            coordinateText,
            sizeof(coordinateText),
            "ШИР: %.6f   ДЪЛ: %.6f",
            state.latitude,
            state.longitude
        );
        lv_label_set_text(gpsCoordinatesLabel, coordinateText);

        char mapStatusText[96];
        const char *mapStorageText = flytec_ui::sdStorageStatus(state.sdCardReady, state.offlineMapReady);
        const MapSourceMode sourceMode = mapSource_getMode();
        const char *sourceText = (sourceMode == MAP_SOURCE_ONLINE && !mapSource_onlineAvailable()) ? mapSource_onlineUnavailableReason() : (sourceMode == MAP_SOURCE_AUTO ? "AUTO / SD" : "OFFLINE / SD");
        snprintf(mapStatusText, sizeof(mapStatusText), "GPS: ИМА FIX  |  %s  |  %s", mapStorageText, sourceText);
        lv_label_set_text(gpsMapStatusLabel, mapStatusText);

        char gpsDetailsText[80];
        snprintf(
            gpsDetailsText,
            sizeof(gpsDetailsText),
            "SAT: %u   ACC: %.1f m   КУРС: %.0f°",
            static_cast<unsigned>(state.gpsSatellites),
            state.gpsAccuracyMeters,
            state.heading
        );
        lv_label_set_text(gpsDetailsLabel, gpsDetailsText);
    }
    else
    {
        lv_label_set_text(gpsCoordinatesLabel, "ШИР: --.------   ДЪЛ: --.------");
        const char *mapStorageText = flytec_ui::sdStorageStatus(state.sdCardReady, state.offlineMapReady);
        const MapSourceMode sourceMode = mapSource_getMode();
        const char *sourceText = (sourceMode == MAP_SOURCE_ONLINE && !mapSource_onlineAvailable()) ? mapSource_onlineUnavailableReason() : (sourceMode == MAP_SOURCE_AUTO ? "AUTO / SD" : "OFFLINE / SD");
        char mapStatusText[120];
        snprintf(mapStatusText, sizeof(mapStatusText), "GPS: НЯМА FIX  |  %s  |  %s", mapStorageText, sourceText);
        lv_label_set_text(gpsMapStatusLabel, mapStatusText);
        lv_label_set_text(gpsDetailsLabel, "SAT: --   ACC: -- m   КУРС: --°");
    }

    missionUI_initStorage();

    // Map Manager copies into the active SD folder; pause hidden-map reads during import.
    if (!mapManagerActive) updateMapMissionMarkers(state);

    // Show selected link and failover state.
    const char *radioText = "РАДИО: НЯМА";
    switch (state.radioLinkState)
    {
        case RADIO_UI_PRIMARY: radioText = "РАДИО: NRF24"; break;
        case RADIO_UI_DEGRADED: radioText = "РАДИО: СЛАБА ВРЪЗКА"; break;
        case RADIO_UI_BACKUP: radioText = "РАДИО: РЕЗЕРВНО LORA"; break;
        case RADIO_UI_NO_LINK: radioText = "РАДИО: НЯМА ВРЪЗКА"; break;
        case RADIO_UI_RECOVERY: radioText = "РАДИО: ВЪЗСТАНОВЯВА"; break;
        default: radioText = "РАДИО: ИЗКЛЮЧЕНО"; break;
    }
    lv_label_set_text(connectionLabel, radioText);
    // Read-only UTC, even on Backup: never confuse HMAC UTC clock display
    // with PPS / shared analyzer timing or physical STOP acceptance.
    if(utcClockLabel){
        const auto quality=boatRadio_utcQuality();
        char timeText[48]{};
        const bool coarse=flytec_r30h7::formatUtc(quality,timeText,sizeof(timeText));
        lv_label_set_text(utcClockLabel,timeText);
        lv_obj_set_style_text_color(utcClockLabel,
            coarse?COLOR_TEXT:COLOR_MUTED,LV_PART_MAIN);
    }

    // Boat battery is independent of the Remote's own battery. Percentage is
    // voltage-estimated by the Boat; never show stale or invented values.
    const uint32_t batteryNow=millis();
    const bool percentFresh=telemetry.batteryPercentValid&&
        (uint32_t)(batteryNow-telemetry.batteryPercentReceivedAtMs)<=1500U;
    const bool voltageFresh=telemetry.batteryVoltageValid&&
        (uint32_t)(batteryNow-telemetry.batteryReceivedAtMs)<=1500U;
    char batteryText[48];
    lv_color_t batteryColor=COLOR_MUTED;
    if(percentFresh){
        if(voltageFresh)snprintf(batteryText,sizeof(batteryText),"ЛОДКА: %.1fV %d%%",telemetry.batteryVoltage,telemetry.batteryPercent);
        else snprintf(batteryText,sizeof(batteryText),"ЛОДКА: %d%%",telemetry.batteryPercent);
        if(state.criticalBattery||state.lowBattery||telemetry.batteryPercent<=20)batteryColor=COLOR_RED;
        else if(telemetry.batteryPercent<=50)batteryColor=COLOR_YELLOW;
        else batteryColor=COLOR_GREEN;
    }else snprintf(batteryText,sizeof(batteryText),"ЛОДКА: --");
    lv_label_set_text(batteryLabel,batteryText);
    lv_obj_set_style_text_color(batteryLabel,batteryColor,LV_PART_MAIN);

    // Update operating mode.
    switch (state.mode)
    {
        case MODE_MANUAL:
            lv_label_set_text(
                modeLabel,
                joystick_speedSlow() ? "РЪЧЕН / БАВНО" : "РЪЧЕН / БЪРЗО"
            );
            break;

        case MODE_AUTOPILOT:
            lv_label_set_text(
                modeLabel,
                "РЕЖИМ: АВТОПИЛОТ"
            );
            break;

        case MODE_RETURN_HOME:
            lv_label_set_text(
                modeLabel,
                "РЕЖИМ: КЪМ ДОМА"
            );
            break;
    }

    // Refresh the live input and safety status footer.
    const JoystickSnapshot input = joystick_getSnapshot();
    char inputText[112];
    if (!input.readingsValid) snprintf(inputText,sizeof(inputText),"СТИКОВЕ: ADC ГРЕШКА / НЯМА ДАННИ");
    else if (!input.calibrationValid) snprintf(inputText,sizeof(inputText),"СТИКОВЕ: КАЛИБРИРАЙ  RAW %d/%d %d/%d",input.raw.leftX,input.raw.leftY,input.raw.rightX,input.raw.rightY);
    else snprintf(inputText,sizeof(inputText),"СТИКОВЕ L %d,%d  R %d,%d  %s",input.values.leftX,input.values.leftY,input.values.rightX,input.values.rightY,input.neutral?"НЕУТРАЛНИ":"АКТИВНИ");
    if (inputStatusLabel) lv_label_set_text(inputStatusLabel,inputText);
    refreshLightStatus();
    char safetyText[128];
    const char *stopText = boatRadio_backupStopConfirmed() && !state.emergencyStopConfirmed ? "LoRa STOP" : state.emergencyStop ? (state.emergencyStopConfirmed ? "ПОТВЪРДИ" : "ЗАКЛЮЧЕН?") : (state.emergencyStopConfirmed ? "ИЗЧИСТЕН" : "UNKNOWN");
    const bool batteryMid=percentFresh&&telemetry.batteryPercent<=50&&!state.lowBattery;
    const char *healthText = batteryMid ? "СРЕДНА БАТ. — ЗАРЕДИ" :
        (state.failsafeActive ? "АВАР. РЕЖИМ" : (state.actuatorSafetyReady ? "ГОТОВО" : "БЛОКИРАНО"));
    // A red voltage by itself does not prove that RTH has actually started.
    // Keep the operator action visible in every red-battery state.
    if(state.criticalBattery) snprintf(safetyText,sizeof(safetyText),"КРИТИЧНА БАТЕРИЯ — STOP!");
    else if(state.lowBattery&&state.mode==MODE_RETURN_HOME)
        snprintf(safetyText,sizeof(safetyText),"НИСКА БАТ. — RTH; ЗАРЕДИ/СМЕНИ");
    else if(state.lowBattery)
        snprintf(safetyText,sizeof(safetyText),"НИСКА БАТ. — ЗАРЕДИ/СМЕНИ");
    else snprintf(safetyText,sizeof(safetyText),"STOP:%s %s ACK:%u",stopText,healthText,(unsigned)boatRadio_pendingCommandAcks());
    if (safetyStatusLabel) {
        lv_label_set_text(safetyStatusLabel,safetyText);
        lv_obj_set_style_text_color(safetyStatusLabel,
            (state.lowBattery||state.criticalBattery) ? COLOR_RED : (batteryMid ? COLOR_YELLOW : COLOR_MUTED),
            LV_PART_MAIN);
    }

    // Diagnostic messages are authenticated but never a substitute for
    // independently commissioned physical contacts or STOP confirmation.
    if(diagnosticStatusLabel){
        char diagnosticText[96];
        if(state.diagnosticFresh)
            snprintf(diagnosticText,sizeof(diagnosticText),
                "ДИАГН.: НЕПОТВ. / %s",
                diagnosticReasonBulgarian(state.diagnosticReason));
        else snprintf(diagnosticText,sizeof(diagnosticText),
                "ДИАГН.: НЯМА ДАННИ (НЕПОТВ.)");
        lv_label_set_text(diagnosticStatusLabel,diagnosticText);
        lv_obj_set_style_text_color(diagnosticStatusLabel,
             state.diagnosticFresh&&state.diagnosticReason>=8&&
             state.diagnosticReason<=13?COLOR_RED:COLOR_MUTED,LV_PART_MAIN);
    }

    // Change STOP button text when emergency stop is active.
    if (state.emergencyStop)
    {
        lv_label_set_text(
            lv_obj_get_child(stopButton, 0),
            "СТОП АКТИВЕН"
        );
    }
    else
    {
        lv_label_set_text(
            lv_obj_get_child(stopButton, 0),
            "STOP"
        );
    }
}

// --------------------------------------------------
// REGISTER EMERGENCY STOP CALLBACK
// --------------------------------------------------

// Install the application-owned STOP callback used by the main screen's STOP
// control; this only stores the handler and does not issue a command itself.
void boatUI_setStopCallback(StopCallback callback)
{
    // Store the safety callback.
    stopCallback = callback;
}

// Refresh the map header using the active lake's stored name and one-based index.
void boatUI_refreshLakeLabel(){if(mapTitle){char name[LAKE_NAME_BYTES],caption[64];lakeStorage_getName(lakeStorage_active(),name,sizeof(name));snprintf(caption,sizeof(caption),"%02u %s",(unsigned)lakeStorage_active()+1,name);lv_label_set_text(mapTitle,caption);}}

// Report whether the focused menu input group currently owns joystick navigation.
bool boatUI_joystickNavigationActive()
{
    // Keep propulsion disarmed while the startup gate is visible; the operator
    // can still open controls with the startup button or physical OK action.
    return startupScreen != nullptr || currentMenuNavigationRoot() != nullptr;
}

// Reconcile LVGL focus objects with the active screen after its widget tree changes.
void boatUI_refreshMenuNavigationGroup()
{
    // Settings can replace its right-hand category controls without changing
    // the active LVGL screen. Rebuild on the next loop while preserving focus
    // whenever the currently focused object still exists.
    menuNavigationRoot = nullptr;
}

// Convert joystick direction/neutral transitions into focus movement or selection.
void boatUI_updateJoystickNavigation(uint32_t nowMs)
{
    lv_obj_t *root = currentMenuNavigationRoot();
    const bool active = root != nullptr;
    menuNavigationPolicy.setActive(active);
    if (!active) {
        if (menuNavigationGroup || menuNavigationRoot) clearMenuNavigationGroup();
        return;
    }
    ensureMenuNavigationGroup(root);
    if (!menuNavigationGroup) return;

    const JoystickSnapshot input = joystick_getSnapshot();
    const remote_menu_navigation::Direction direction = menuNavigationPolicy.update(
        input.readingsValid, input.neutral, input.values.leftX, input.values.leftY,
        nowMs);
    switch (direction) {
        case remote_menu_navigation::Direction::UP:
            lv_group_focus_prev(menuNavigationGroup);
            break;
        case remote_menu_navigation::Direction::DOWN:
            lv_group_focus_next(menuNavigationGroup);
            break;
        case remote_menu_navigation::Direction::LEFT:
            lv_group_send_data(menuNavigationGroup, LV_KEY_LEFT);
            break;
        case remote_menu_navigation::Direction::RIGHT:
            lv_group_send_data(menuNavigationGroup, LV_KEY_RIGHT);
            break;
        case remote_menu_navigation::Direction::NONE:
        default:
            break;
    }
}

// Route one physical button action to its UI/command operation.
void boatUI_physicalAction(uint8_t id){
 if(!mainScreen)return;
 if(id==14){
  releaseGuard_cancel();
  if(lakeUI_close()||missionUI_close()||settingsUI_close())return;
  if(joystickCalibrationUI_isOpen()){joystickCalibrationUI_close();return;}
  if(mapManagerActive){mapManagerUI_close();return;}
  if(mapExpanded)toggleMapPanel();else if(sonarExpanded)toggleSonarPanel();
  return;
 }
 if(id==15){
  if(startupScreen){finishStartupScreen(nullptr);return;}
  if(boatUI_joystickNavigationActive()){
   queueMenuNavigationKey(LV_KEY_ENTER);
   return;
  }
  if(missionUI_isOpen())missionUI_close();
  return;
 }
 if(id==0){settingsUI_open(mainScreen);return;}
 if(id==1){joystickCalibrationUI_open(mainScreen);return;}
 // Mission planning owns its controls while open; all other physical actions
 // are ignored until the explicit cancel path above closes the page.
 if(missionUI_isOpen())return;
 if(lv_screen_active()!=mainScreen||mapManagerActive)return;
 switch(id){
  case 12:if(!boatUI_joystickNavigationActive())requestLightAction();break;
  case 13:if(!boatUI_joystickNavigationActive())joystick_requestSpeedToggle();break;
  default:break;
 }
}


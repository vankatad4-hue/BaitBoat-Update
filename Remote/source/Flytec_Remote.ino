#include <Arduino.h>
#include "core0_probe.h"
#include "remote_i2c_owner.h"
#include <lvgl.h>

#include "joystick.h"
#include "joystick_adc.h"
#include "boat_state.h"
#include "boat_ui.h"
#include "settings_ui.h"
#include "boat_commands.h"
#include "boat_radio.h"
#include "boat_telemetry.h"
#include "offline_map.h"
#include "online_tile_cache_store.h"
#include "online_tile_client.h"
#include "online_tile_decode.h"
#include "lake_storage.h"
#include "offline_map_coverage.h"
#include "map_manager_ui.h"
#include "display_port.h"
#include "physical_button_scanner.h"
#include "release_button_guard.h"
#include "gpio_test_profile.h" // passive resource-map compile checks

static bool uiReady = false;
// Shared handler for touchscreen, physical and startup safety STOP.
static void emergencyStop();

// Physical button events (0..7 left bank, 8..15 right bank).
static void physicalButtonEvent(uint8_t id, bool pressed)
{
    if (!pressed) return;
    switch (id) {
        case 2: boatCommands_setMode(MODE_RETURN_HOME); break; // Home remains a direct command.
        case 3: emergencyStop(); break; // Dedicated STOP key; never shared with UI cancel.
        case 14: releaseGuard_cancel(); if(uiReady)boatUI_physicalAction(id); break;
        case 0: case 1: case 12: case 13: case 15:
            if(uiReady)boatUI_physicalAction(id);
            break;
        default: break;
    }
}

// --------------------------------------------------
// EMERGENCY STOP HANDLER
// --------------------------------------------------

static void emergencyStop()
{
    // Send STOP. The boat must acknowledge it through valid telemetry.
    const bool sent = boatCommands_sendStop();
    boatState.emergencyStop = true;
    boatState.emergencyStopConfirmed = false;
    releaseGuard_cancel();
    Serial.println(sent ? "STOP command sent." : "STOP command NOT transmitted.");
}

// --------------------------------------------------
// JOYSTICK HARDWARE READER
// --------------------------------------------------

static bool readJoystickHardware(JoystickRaw &raw)
{
    // Read four analog axes through the ADS1115. A failed or stale read
    // returns false so joystick_update() suppresses all motor commands.
    return joystickAdc_read(raw.leftX, raw.leftY, raw.rightX, raw.rightY);
}

// --------------------------------------------------
// ARDUINO SETUP
// --------------------------------------------------

void setup()
{
    // R30H-63: core-affinity observation only; no concurrent application task.
    Serial.begin(115200);
    if(!flytec_rtos::bindRemoteI2cOwner()){Serial.println("I2C owner bind failed");return;}
    Serial.printf("R30H-63 Remote setup core=%d CPUs=%d\\n", xPortGetCoreID(), portNUM_PROCESSORS);
    if (FLYTEC_ENABLE_CORE0_PROBE && !flytec_core_probe::start()) Serial.println("R30H-65 Core0 probe start FAILED");

    Serial.begin(115200);

    // Initialise shared state in a safe, STOP-latched condition.
    initialiseBoatState();
    telemetryInit();

    // Start the saved phone-hotspot connection only if Settings enabled it.
    settingsUI_startWiFi();

    // Initialise the display port before creating any LVGL objects.
    // The adapter initialises the Waveshare board and registers LVGL 9 display/touch.
    const bool displayReady = displayPort_begin();

    // The display adapter mounts the TF card using the board-owned CH422G expander.
    // A missing card does not prevent the remote UI from starting.
    boatState.sdCardReady = displayReady && displayPort_sdReady();
    lakeStorage_begin(boatState.sdCardReady);
    boatState.offlineMapReady = offlineMap_begin(boatState.sdCardReady);
    onlineTileCache_begin(boatState.sdCardReady);
    const bool tileClientReady = onlineTileClient_begin();
    const bool tileDecoderReady = onlineTileDecode_begin();
    Serial.println(tileClientReady ? "ONLINE MAP: HTTPS worker ready" : "ONLINE MAP: HTTPS worker unavailable");
    Serial.println(tileDecoderReady ? "ONLINE MAP: PNG decoder ready" : "ONLINE MAP: PNG decoder unavailable");

    // Dual-radio supervisor is initialised. Hardware transports remain disabled
    // until pin/power design, drivers, and a provisioned authentication key exist.
    boatRadio_begin();

    // Start ADS1115. If missing, the reader fails and joystick output remains inhibited.
    const bool joystickAdcReady = joystickAdc_begin();
    Serial.println(joystickAdcReady ? "JOYSTICK ADC: detected" : "JOYSTICK ADC: unavailable - output inhibited");

    // Initialise joystick processing once and register one reader.
    joystick_begin();
    joystick_setReadCallback(readJoystickHardware);

    // Route application commands through the radio transport.
    boatCommands_setTransport(boatRadio_sendCommand);

    // Connect the main-screen STOP button to the command handler.
    boatUI_setStopCallback(emergencyStop);
    physicalButtons_setCallback(physicalButtonEvent);
    const bool buttonsReady = physicalButtons_begin();
    Serial.println(buttonsReady ? "PHYSICAL BUTTONS: initialized" : "PHYSICAL BUTTONS: unavailable");

    // LVGL objects may only be created after the display runtime is ready.
    if (displayReady)
    {
        createBoatScreen();
        boatUI_beginStartupScreen(joystickAdcReady, buttonsReady);
        uiReady = true;
        Serial.println("DISPLAY: LVGL UI created.");
    }
    else
    {
        Serial.println("DISPLAY: UI creation skipped safely.");
    }

    Serial.println("Flytec Remote started in safe placeholder mode.");
}

// --------------------------------------------------
// ARDUINO MAIN LOOP
// --------------------------------------------------

void loop()
{
    if(!flytec_rtos::remoteI2cAllowed())return;
    settingsUI_updateWiFi();
    static bool r30h63CoreReported = false;
    if (!r30h63CoreReported) {
        r30h63CoreReported = true;
        Serial.printf("R30H-63 Remote loop core=%d\\n", xPortGetCoreID());
    }

    // Process incoming radio packets and boat acknowledgements.
    boatRadio_update();

    // Publish live radio supervisor status before any telemetry-based
    // actuator readiness calculation (never use last loop's link flags).
    boatState.radioConnected = boatRadio_isConnected();
    boatState.radioPrimaryConnected = boatRadio_primaryConnected();
    boatState.radioBackupConnected = boatRadio_backupConnected();
    switch (boatRadio_getActiveLink())
    {
        case RADIO_LINK_NRF24_PRIMARY: boatState.radioActiveLink = RADIO_UI_NRF_PRIMARY; break;
        case RADIO_LINK_LORA_BACKUP: boatState.radioActiveLink = RADIO_UI_LORA_BACKUP; break;
        default: boatState.radioActiveLink = RADIO_UI_NONE; break;
    }
    switch (boatRadio_getState())
    {
        case RADIO_STATE_PRIMARY: boatState.radioLinkState = RADIO_UI_PRIMARY; break;
        case RADIO_STATE_DEGRADED: boatState.radioLinkState = RADIO_UI_DEGRADED; break;
        case RADIO_STATE_BACKUP: boatState.radioLinkState = RADIO_UI_BACKUP; break;
        case RADIO_STATE_NO_LINK: boatState.radioLinkState = RADIO_UI_NO_LINK; break;
        case RADIO_STATE_RECOVERY: boatState.radioLinkState = RADIO_UI_RECOVERY; break;
        default: boatState.radioLinkState = RADIO_UI_DISCONNECTED; break;
    }

    // Fresh RF state must precede telemetry readiness, and a pending STOP
    // overrides even a recently received authenticated status packet.
    const uint32_t nowMs = millis();
    telemetryApplyToBoatState(boatState, nowMs);
    if (boatRadio_stopConfirmationPending()) {
        boatState.emergencyStop = true;
        boatState.emergencyStopConfirmed = false;
        boatState.actuatorSafetyReady = false;
    }

    // Poll physical controls with debounce; actuator release remains fail-closed.
    physicalButtons_update(nowMs);

    // Menus own the sticks while open. Closing a menu requires a fresh neutral
    // all-axis handback before propulsion input can arm again.
    joystick_setUiNavigationActive(boatUI_joystickNavigationActive());

    // Read sticks and process either menu navigation or safety-gated control.
    joystick_update();

    // Service LVGL from one place only: the display adapter uses loop-based scheduling.
    if (displayPort_isReady())
    {
        boatUI_updateJoystickNavigation(millis());
        // Service LVGL from the display adapter.
        displayPort_loop();
        mapManagerUI_tick();
        // Progress at most one small cache I/O chunk per main-loop pass.
        onlineTileCache_service();

        // Refresh GPS coordinates and status at a modest UI update rate.
        static uint32_t lastScreenUpdateMs = 0;
        const uint32_t screenNowMs = millis();
        if (static_cast<uint32_t>(screenNowMs - lastScreenUpdateMs) >= 250U)
        {
            lastScreenUpdateMs = screenNowMs;
            updateBoatScreen(boatState);
        }
    }
}


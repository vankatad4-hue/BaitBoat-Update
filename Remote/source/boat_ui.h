#ifndef BOAT_UI_H
#define BOAT_UI_H

#include <lvgl.h>
#include <stdint.h>
#include "boat_state.h"

// Initialise and create the main remote-control screen.
void createBoatScreen();

// Show startup readiness after the main UI and Remote peripherals initialize.
// Auto-transition requires stable safe manual-control evidence; optional
// sensors do not block use and the operator can always open controls manually.
void boatUI_beginStartupScreen(bool joystickReady, bool buttonsReady);

// Refresh the main screen using the latest shared boat state.
void updateBoatScreen(const BoatState &state);

// Expand or restore the map panel.
void toggleMapPanel();

// Expand or restore the sonar panel.
void toggleSonarPanel();

// Emergency-stop callback registered by the application.
typedef void (*StopCallback)();
void boatUI_setStopCallback(StopCallback callback);

void boatUI_physicalAction(uint8_t id);

// Joystick navigation is active only on menu screens; the main control screen
// keeps its normal propulsion mapping and touchscreen behavior.
bool boatUI_joystickNavigationActive();
void boatUI_updateJoystickNavigation(uint32_t nowMs);
void boatUI_refreshMenuNavigationGroup();
#endif

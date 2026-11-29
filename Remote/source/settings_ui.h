#ifndef SETTINGS_UI_H
#define SETTINGS_UI_H

#include <lvgl.h>

// Open the remote settings screen and remember the screen to return to.
void settingsUI_open(lv_obj_t *returnScreen);

// Start the saved phone-hotspot connection when the user enabled auto-connect.
void settingsUI_startWiFi();
// Retry an enabled hotspot connection from the nonblocking Arduino loop.
void settingsUI_updateWiFi();

bool settingsUI_close();
#endif

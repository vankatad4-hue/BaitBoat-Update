#pragma once
#include <Arduino.h>
#include "remote_pin_assignments.h"

// ADS1115 four-axis joystick reader. Firmware uses the design-fixed 7-bit
// address 0x4A, which requires ADDR tied to SDA; confirm the carrier/module
// strap against the actual board before hardware use.
struct JoystickAdcConfig {
  uint8_t address;
  uint8_t channelLeftX;
  uint8_t channelLeftY;
  uint8_t channelRightX;
  uint8_t channelRightY;
};
// Probe/configure the ADS1115 with a valid address and four distinct channels.
bool joystickAdc_begin(const JoystickAdcConfig &config = {remote_pins::ADS1115_AXES,0,1,2,3});
// Read a complete left/right X/Y sample frame, leaving outputs unchanged on failure.
bool joystickAdc_read(int &leftX, int &leftY, int &rightX, int &rightY);
// Return whether initialization has successfully probed the ADC.
bool joystickAdc_isReady();

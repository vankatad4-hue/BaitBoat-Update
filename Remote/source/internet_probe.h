#ifndef INTERNET_PROBE_H
#define INTERNET_PROBE_H

#include <Arduino.h>

// Result of the last bounded HTTPS reachability check through the phone hotspot.
enum InternetProbeState : uint8_t {
    INTERNET_PROBE_UNKNOWN = 0,
    INTERNET_PROBE_REACHABLE = 1,
    INTERNET_PROBE_UNREACHABLE = 2
};

// Start the low-priority probe worker once. It performs no LVGL, I2C or radio work.
bool internetProbe_begin();

// Read or reset the small shared status snapshot without exposing worker internals.
InternetProbeState internetProbe_getState();
void internetProbe_reset();

#endif

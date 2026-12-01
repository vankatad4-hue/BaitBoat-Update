#ifndef NETWORK_CLOCK_H
#define NETWORK_CLOCK_H

#include <time.h>

namespace network_clock {

// Boat radio sets CLOCK_REALTIME only after two consistent authenticated GPS
// UTC samples. Treat earlier values as unset so HTTPS never validates server
// certificates against the ESP32's power-on default date.
static constexpr time_t MIN_VALID_UNIX_SECONDS = 1704067200; // 2024-01-01 UTC.

inline bool valid()
{
    return time(nullptr) >= MIN_VALID_UNIX_SECONDS;
}

} // namespace network_clock

#endif

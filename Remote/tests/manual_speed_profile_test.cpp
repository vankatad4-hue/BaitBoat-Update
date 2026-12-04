#include "manual_speed_profile.h"
#include <cassert>
#include <stdint.h>

int main() {
    remote_manual_speed::Profile profile;
    assert(!profile.slow() && profile.scale(1000) == 1000);
    assert(profile.scale(INT16_MIN) == -1000 && profile.scale(INT16_MAX) == 1000);
    profile.requestToggle();
    assert(!profile.toggleIfAllowed(profile.takeRequest(), false));
    assert(!profile.takeRequest() && !profile.slow()); // rejected press never defers
    profile.requestToggle();
    profile.requestToggle(); // repeated pending events coalesce
    assert(profile.toggleIfAllowed(profile.takeRequest(), true));
    assert(profile.slow() && !profile.takeRequest());
    for (int16_t i = -1000; i <= 1000; ++i) {
        assert(profile.scale(i) == i / 2);
        assert(profile.scale(-i) == -profile.scale(i));
    }
    assert(profile.scale(INT16_MIN) == -500 && profile.scale(INT16_MAX) == 500);
    assert(!profile.toggleIfAllowed(false, true) && profile.slow());
    profile.requestToggle();
    assert(profile.toggleIfAllowed(profile.takeRequest(), true) && !profile.slow());
    profile.requestToggle();
    profile.reset();
    assert(!profile.slow() && !profile.takeRequest() && profile.scale(-1000) == -1000);
}

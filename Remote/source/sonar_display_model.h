#pragma once

#include <stdint.h>
#include "sonar_simulation_v1.h"

namespace sonar_display_model {
enum class Source : uint8_t { None, Measured, Simulation };
struct ProfileView {
  Source source = Source::None;
  const uint8_t *bins = nullptr;
  uint8_t profileId = 0U;
  uint16_t depthCm = 0U;
  uint16_t rangeCm = 0U;
  bool liveMeasurement = false;
  const char *status = "SONAR: NO PROFILE";
};

// Prefer measured data for the main trace if both caches exist. The simulation
// marker stays explicit and can never be treated as a measurement by consumers.
inline ProfileView select(bool measuredValid, const uint8_t *measured,
                          uint8_t measuredId, bool simulationValid,
                          const uint8_t *simulation, uint8_t simulationId) {
  ProfileView view{};
  if (measuredValid && measured) {
    view.source = Source::Measured;
    view.bins = measured;
    view.profileId = measuredId;
    view.liveMeasurement = true;
    view.status = "SONAR: LIVE PROFILE";
  } else if (simulationValid && simulation) {
    view.source = Source::Simulation;
    view.bins = simulation;
    view.profileId = simulationId;
    view.depthCm = sonar_simulation_v1::DISPLAY_DEPTH_CM;
    view.rangeCm = sonar_simulation_v1::DISPLAY_RANGE_CM;
    view.status = "SIMULATION: NOT A LIVE READING";
  }
  return view;
}
} // namespace sonar_display_model

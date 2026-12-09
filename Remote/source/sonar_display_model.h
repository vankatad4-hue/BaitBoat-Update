#pragma once

#include <stdint.h>
#include "sonar_simulation_v1.h"

namespace sonar_display_model {
enum class Source : uint8_t { None, Measured, Simulation };
// Rendering status chosen from independent command, demo, and measurement evidence.
enum class Status : uint8_t {
  Waiting,
  Replay,
  StandbyAcknowledged,
  Simulation,
  LiveDepthWithoutProfile,
  LiveEchoWithHeading,
  LiveEchoWithoutHeading,
  LiveProfileOnly,
  OnAcknowledgedWithoutData,
  PowerUnknown
};

struct ProfileView {
  Source source = Source::None;
  const uint8_t *bins = nullptr;
  uint8_t profileId = 0U;
  uint16_t depthCm = 0U;
  uint16_t rangeCm = 0U;
  bool liveMeasurement = false;
  const char *status = "SONAR: NO PROFILE";
};

// Select the highest-priority truthful UI state without depending on LVGL.
// Fresh measurements outrank a missing startup ACK; an ACK alone never counts
// as proof of sensor acquisition, and all synthetic modes stay labeled demo.
inline Status selectStatus(bool requestPending, bool replayActive,
                          bool standbyAcknowledged, bool simulationValid,
                          bool depthValid, bool echoProfileValid,
                          bool headingValid, bool powerStateKnown) {
  if (requestPending) return Status::Waiting;
  if (replayActive) return Status::Replay;
  if (standbyAcknowledged) return Status::StandbyAcknowledged;
  if (simulationValid) return Status::Simulation;
  if (depthValid) {
    if (!echoProfileValid) return Status::LiveDepthWithoutProfile;
    return headingValid ? Status::LiveEchoWithHeading
                        : Status::LiveEchoWithoutHeading;
  }
  if (echoProfileValid) return Status::LiveProfileOnly;
  return powerStateKnown ? Status::OnAcknowledgedWithoutData
                         : Status::PowerUnknown;
}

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

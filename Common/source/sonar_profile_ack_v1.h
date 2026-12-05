#pragma once

#include <stdint.h>
#include "sonar_echo_profile_v1.h"

// Small, hardware-independent lease for the latest accepted profile fragment.
// Callers provide their own lock when sharing a Receipt across RTOS tasks.
namespace sonar_profile_ack_v1 {
constexpr uint32_t LIFETIME_MS = 1500U;

class Receipt {
 public:
  // Record only a receipt that can be represented by the heartbeat codec.
  bool record(uint8_t profileId, uint8_t chunk, uint32_t now) {
    if (profileId == 0U || chunk >= sonar_profile_v1::CHUNK_COUNT) return false;
    profileId_ = profileId;
    chunk_ = chunk;
    recordedAtMs_ = now;
    pending_ = true;
    return true;
  }

  // Return the recent receipt; initialize outputs to the protocol's no-ACK
  // value when cleared or expired. Unsigned subtraction tolerates millis wrap.
  bool snapshot(uint32_t now, uint8_t &profileId, uint8_t &chunk) const {
    profileId = 0U;
    chunk = 0U;
    if (!pending_ || uint32_t(now - recordedAtMs_) > LIFETIME_MS) return false;
    profileId = profileId_;
    chunk = chunk_;
    return true;
  }

  // Invalidate a stored receipt so the next heartbeat advertises no sonar ACK.
  void clear() {
    profileId_ = 0U;
    chunk_ = 0U;
    recordedAtMs_ = 0U;
    pending_ = false;
  }

 private:
  uint8_t profileId_ = 0U;
  uint8_t chunk_ = 0U;
  uint32_t recordedAtMs_ = 0U;
  bool pending_ = false;
};
} // namespace sonar_profile_ack_v1

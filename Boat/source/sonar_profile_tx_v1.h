#pragma once

#include <stdint.h>
#include "sonar_echo_profile_v1.h"

// Software-only stop-and-wait policy for sending one sonar display profile.
// This class tracks receipts and retry timing; it never sends radio frames.
namespace sonar_profile_tx_v1 {
constexpr uint32_t TRANSFER_TIMEOUT_MS = 15000U;
constexpr uint32_t ACK_RETRY_MS = 350U;
constexpr uint8_t MAX_TRANSMISSIONS_PER_CHUNK = 4U;

enum class PollResult : uint8_t {
  IDLE,
  READY,
  WAITING_FOR_ACK,
  RETRY_READY,
  TRANSFER_EXPIRED,
  RETRIES_EXHAUSTED,
};

enum class AckResult : uint8_t {
  IGNORED,
  CHUNK_ADVANCED,
  PROFILE_COMPLETE,
};

class Sender {
 public:
  // Start one immutable profile transfer. ID zero is reserved by the wire
  // receipt format; a second profile cannot replace an active transfer.
  bool begin(uint8_t profileId, uint32_t now) {
    if (pending_ || profileId == 0U) return false;
    profileId_ = profileId;
    chunk_ = 0U;
    offeredAtMs_ = now;
    lastTransmissionAtMs_ = 0U;
    transmissions_ = 0U;
    awaitingAck_ = false;
    pending_ = true;
    return true;
  }

  // Report whether a fragment may be queued now. Millisecond subtraction is
  // unsigned so both the retry and transfer limits survive millis() rollover.
  PollResult poll(uint32_t now) {
    if (!pending_) return PollResult::IDLE;
    if (uint32_t(now - offeredAtMs_) > TRANSFER_TIMEOUT_MS) {
      reset();
      return PollResult::TRANSFER_EXPIRED;
    }
    if (!awaitingAck_) return PollResult::READY;
    if (uint32_t(now - lastTransmissionAtMs_) < ACK_RETRY_MS)
      return PollResult::WAITING_FOR_ACK;
    if (transmissions_ >= MAX_TRANSMISSIONS_PER_CHUNK) {
      reset();
      return PollResult::RETRIES_EXHAUSTED;
    }
    awaitingAck_ = false;
    return PollResult::RETRY_READY;
  }

  // Count an attempt only after the radio reports local transmission
  // completion/admission. Failed async transmissions remain immediately ready.
  bool noteTransmission(uint32_t now) {
    if (!pending_ || awaitingAck_ ||
        transmissions_ >= MAX_TRANSMISSIONS_PER_CHUNK) return false;
    ++transmissions_;
    lastTransmissionAtMs_ = now;
    awaitingAck_ = true;
    return true;
  }

  // Only a receipt for the active ID and the currently transmitted chunk may
  // advance the profile. Repeated, stale, and premature receipts are ignored.
  AckResult acknowledge(uint8_t profileId, uint8_t chunkIndex, uint32_t now) {
    if (!pending_) return AckResult::IGNORED;
    if (uint32_t(now - offeredAtMs_) > TRANSFER_TIMEOUT_MS) {
      reset();
      return AckResult::IGNORED;
    }
    if (!awaitingAck_ || profileId != profileId_ ||
        chunkIndex != chunk_) return AckResult::IGNORED;
    ++chunk_;
    if (chunk_ >= sonar_profile_v1::CHUNK_COUNT) {
      reset();
      return AckResult::PROFILE_COMPLETE;
    }
    transmissions_ = 0U;
    lastTransmissionAtMs_ = 0U;
    awaitingAck_ = false;
    return AckResult::CHUNK_ADVANCED;
  }

  // Retire the transfer identity and counters after completion, expiry or caller invalidation.
  void reset() {
    profileId_ = 0U;
    chunk_ = 0U;
    offeredAtMs_ = 0U;
    lastTransmissionAtMs_ = 0U;
    transmissions_ = 0U;
    awaitingAck_ = false;
    pending_ = false;
  }

  // Report whether a profile transfer remains active.
  bool pending() const { return pending_; }
  // Report whether the current transmitted chunk is waiting for its receipt.
  bool awaitingAck() const { return pending_ && awaitingAck_; }
  // Return the active profile ID, or zero when no transfer is active.
  uint8_t profileId() const { return profileId_; }
  // Return the zero-based chunk index currently being offered.
  uint8_t chunkIndex() const { return chunk_; }
  // Return local transmissions counted for the current chunk.
  uint8_t transmissionCount() const { return transmissions_; }
  // Return the local time at which this profile transfer began.
  uint32_t offeredAtMs() const { return offeredAtMs_; }

 private:
  uint8_t profileId_ = 0U;
  uint8_t chunk_ = 0U;
  uint8_t transmissions_ = 0U;
  uint32_t offeredAtMs_ = 0U;
  uint32_t lastTransmissionAtMs_ = 0U;
  bool awaitingAck_ = false;
  bool pending_ = false;
};
} // namespace sonar_profile_tx_v1

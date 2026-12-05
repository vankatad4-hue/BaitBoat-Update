#pragma once

#include <stdint.h>
#include <string.h>

// Test/preview-only sonar profile protocol. Subtype 12 and a separate state
// path keep synthetic bins out of the measured sonar fields and safety logic.
namespace sonar_simulation_v1 {
constexpr uint8_t SUBTYPE = 12U;
constexpr uint8_t BIN_COUNT = 128U;
constexpr uint8_t BINS_PER_CHUNK = 5U;
constexpr uint8_t CHUNK_COUNT = (BIN_COUNT + BINS_PER_CHUNK - 1U) / BINS_PER_CHUNK;
constexpr uint32_t ASSEMBLY_TIMEOUT_MS = 4000U;
constexpr uint16_t DISPLAY_DEPTH_CM = 750U;
constexpr uint16_t DISPLAY_RANGE_CM = 1500U;

// Build a reproducible DEMO-only scene: weak water texture, two fish-like
// peaks, and a bottom return. The values are display fixtures, not sonar
// measurements. A null destination is ignored; otherwise all 128 bins are
// overwritten, so repeated calls produce identical complete profiles.
inline void makeProfile(uint8_t profile[BIN_COUNT]) {
  if (!profile) return;
  for (uint8_t i = 0; i < BIN_COUNT; ++i)
    profile[i] = static_cast<uint8_t>(7U + ((i * 13U + 17U) % 9U));
  for (uint8_t i = 28U; i <= 34U; ++i)
    profile[i] = static_cast<uint8_t>(54U + (6U - (i > 31U ? i - 31U : 31U - i)) * 25U);
  for (uint8_t i = 72U; i <= 78U; ++i)
    profile[i] = static_cast<uint8_t>(52U + (6U - (i > 75U ? i - 75U : 75U - i)) * 24U);
  for (uint8_t i = 110U; i < BIN_COUNT; ++i)
    profile[i] = static_cast<uint8_t>(94U + ((i * 7U) % 18U));
}

struct Fragment { uint8_t profileId; uint8_t chunk; uint8_t bins[BINS_PER_CHUNK]; };
inline bool decode(const uint8_t payload[8], Fragment &fragment);

// Encode one five-bin slice into the eight-byte heartbeat payload. The last
// fragment contains only three profile bins and zero-fills its two padding
// bytes. Invalid pointers, profile ID zero, or an out-of-range chunk fail;
// when a payload buffer exists, it is cleared before validation completes.
inline bool encodeFragment(uint8_t profileId, uint8_t chunk,
                           const uint8_t bins[BINS_PER_CHUNK], uint8_t payload[8]) {
  if (!payload) return false;
  memset(payload, 0, 8U);
  if (!bins || profileId == 0U || chunk >= CHUNK_COUNT) return false;
  payload[0] = SUBTYPE;
  payload[1] = profileId;
  payload[2] = chunk;
  const uint16_t offset = static_cast<uint16_t>(chunk) * BINS_PER_CHUNK;
  const uint8_t count = static_cast<uint8_t>(BIN_COUNT - offset < BINS_PER_CHUNK
      ? BIN_COUNT - offset : BINS_PER_CHUNK);
  for (uint8_t i = 0; i < count; ++i) payload[3U + i] = bins[i];
  Fragment fragment{};
  if (!decode(payload, fragment)) { memset(payload, 0, 8U); return false; }
  return true;
}

// Validate a synthetic fragment before exposing its fields. This rejects the
// reserved subtype/ID, invalid chunk numbers, and nonzero tail padding in the
// final chunk; it does not mark the data as a live measurement.
inline bool decode(const uint8_t payload[8], Fragment &fragment) {
  if (!payload || payload[0] != SUBTYPE || payload[1] == 0U || payload[2] >= CHUNK_COUNT)
    return false;
  const uint16_t offset = static_cast<uint16_t>(payload[2]) * BINS_PER_CHUNK;
  const uint8_t valid = static_cast<uint8_t>(BIN_COUNT - offset < BINS_PER_CHUNK
      ? BIN_COUNT - offset : BINS_PER_CHUNK);
  for (uint8_t i = valid; i < BINS_PER_CHUNK; ++i)
    if (payload[3U + i] != 0U) return false;
  fragment.profileId = payload[1];
  fragment.chunk = payload[2];
  memcpy(fragment.bins, payload + 3U, BINS_PER_CHUNK);
  return true;
}

// Select one five-bin slice from a complete 128-bin synthetic profile and
// encode it for the radio path. The final slice is padded with zeros by
// encodeFragment(); malformed inputs clear the available payload and fail.
inline bool encode(uint8_t profileId, uint8_t chunk,
                   const uint8_t profile[BIN_COUNT], uint8_t payload[8]) {
  if (!profile || chunk >= CHUNK_COUNT) {
    if (payload) memset(payload, 0, 8U);
    return false;
  }
  uint8_t bins[BINS_PER_CHUNK]{};
  const uint16_t offset = static_cast<uint16_t>(chunk) * BINS_PER_CHUNK;
  for (uint8_t i = 0; i < BINS_PER_CHUNK && offset + i < BIN_COUNT; ++i)
    bins[i] = profile[offset + i];
  return encodeFragment(profileId, chunk, bins, payload);
}

// Out-of-order bounded assembly for DEMO profiles. It has no connection to
// measured-profile validity, telemetry freshness, alarms, or actuator state.
class Reassembler {
 public:
  // Accept a valid fragment in any order and copy a complete profile only
  // after every chunk has arrived. A new profile ID or an assembly older than
  // four seconds restarts collection. False means incomplete or rejected;
  // completed remains untouched until a full profile is assembled.
  bool push(const uint8_t payload[8], uint32_t now, uint8_t completed[BIN_COUNT]) {
    Fragment f{};
    if (!completed || !decode(payload, f)) return false;
    if (!active_ || f.profileId != id_ || uint32_t(now - lastAt_) > ASSEMBLY_TIMEOUT_MS) {
      active_ = true; id_ = f.profileId; received_ = 0U; lastAt_ = now;
    }
    lastAt_ = now;
    const uint32_t mask = 1UL << f.chunk;
    const uint16_t offset = static_cast<uint16_t>(f.chunk) * BINS_PER_CHUNK;
    for (uint8_t i = 0; i < BINS_PER_CHUNK && offset + i < BIN_COUNT; ++i)
      bins_[offset + i] = f.bins[i];
    received_ |= mask;
    const uint32_t full = (1UL << CHUNK_COUNT) - 1UL;
    if (received_ != full) return false;
    memcpy(completed, bins_, BIN_COUNT);
    active_ = false; received_ = 0U;
    return true;
  }
  // Discard all partial data and restore the assembler to its initial state.
  void clear() { active_ = false; id_ = 0U; received_ = 0U; lastAt_ = 0U; memset(bins_, 0, sizeof(bins_)); }
 private:
  bool active_ = false;
  uint8_t id_ = 0U;
  uint32_t received_ = 0U;
  uint32_t lastAt_ = 0U;
  uint8_t bins_[BIN_COUNT]{};
};
} // namespace sonar_simulation_v1

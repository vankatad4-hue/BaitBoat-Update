#include "../source/sonar_profile_ack_v1.h"
#include <assert.h>
#include <stdint.h>

using sonar_profile_ack_v1::Receipt;

static void testValidationAndLatestReceipt() {
  Receipt receipt;
  uint8_t profileId = 99U;
  uint8_t chunk = 99U;
  assert(!receipt.snapshot(0U, profileId, chunk));
  assert(profileId == 0U && chunk == 0U);
  assert(!receipt.record(0U, 0U, 10U));
  assert(!receipt.record(4U, sonar_profile_v1::CHUNK_COUNT, 10U));
  assert(receipt.record(4U, 2U, 10U));
  assert(receipt.record(8U, 5U, 20U));
  assert(receipt.snapshot(20U, profileId, chunk));
  assert(profileId == 8U && chunk == 5U);
}

static void testInclusiveExpiryAndClear() {
  Receipt receipt;
  uint8_t profileId = 0U;
  uint8_t chunk = 0U;
  assert(receipt.record(9U, 1U, 100U));
  assert(receipt.snapshot(100U + sonar_profile_ack_v1::LIFETIME_MS,
                          profileId, chunk));
  assert(profileId == 9U && chunk == 1U);
  assert(!receipt.snapshot(101U + sonar_profile_ack_v1::LIFETIME_MS,
                           profileId, chunk));
  assert(profileId == 0U && chunk == 0U);
  receipt.clear();
  assert(!receipt.snapshot(100U, profileId, chunk));
}

static void testMillisRollover() {
  Receipt receipt;
  const uint32_t start = UINT32_MAX - 100U;
  uint8_t profileId = 0U;
  uint8_t chunk = 0U;
  assert(receipt.record(12U, 3U, start));
  assert(receipt.snapshot(start + sonar_profile_ack_v1::LIFETIME_MS,
                          profileId, chunk));
  assert(profileId == 12U && chunk == 3U);
  assert(!receipt.snapshot(start + sonar_profile_ack_v1::LIFETIME_MS + 1U,
                           profileId, chunk));
  assert(profileId == 0U && chunk == 0U);
}

int main() {
  testValidationAndLatestReceipt();
  testInclusiveExpiryAndClear();
  testMillisRollover();
  return 0;
}

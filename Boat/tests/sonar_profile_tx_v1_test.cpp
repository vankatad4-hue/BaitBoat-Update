#include "../source/sonar_profile_tx_v1.h"
#include <assert.h>
#include <stdint.h>

using sonar_profile_tx_v1::AckResult;
using sonar_profile_tx_v1::PollResult;
using sonar_profile_tx_v1::Sender;

static void testMatchingAndStaleAcknowledgements() {
  Sender sender;
  assert(!sender.begin(0U, 100U));
  assert(sender.begin(7U, 100U));
  assert(!sender.begin(8U, 100U)); // Active profiles are immutable.
  assert(sender.poll(100U) == PollResult::READY);
  assert(sender.noteTransmission(100U));
  assert(sender.poll(449U) == PollResult::WAITING_FOR_ACK);
  assert(sender.acknowledge(8U, 0U,449U) == AckResult::IGNORED);
  assert(sender.acknowledge(7U, 1U,449U) == AckResult::IGNORED);
  assert(sender.acknowledge(7U, 0U,449U) == AckResult::CHUNK_ADVANCED);
  assert(sender.chunkIndex() == 1U && sender.transmissionCount() == 0U);
  assert(sender.acknowledge(7U, 0U,449U) == AckResult::IGNORED); // Duplicate receipt.
  assert(sender.acknowledge(7U, 1U,449U) == AckResult::IGNORED); // Not sent yet.
  assert(sender.poll(449U) == PollResult::READY);
}

static void testRetryCadenceAndTransmissionLimit() {
  Sender sender;
  assert(sender.begin(9U, 1000U));
  uint32_t sentAt = 1000U;
  for (uint8_t transmission = 1U;
       transmission <= sonar_profile_tx_v1::MAX_TRANSMISSIONS_PER_CHUNK;
       ++transmission) {
    assert(sender.poll(sentAt) ==
           (transmission == 1U ? PollResult::READY : PollResult::RETRY_READY));
    assert(sender.noteTransmission(sentAt));
    assert(sender.transmissionCount() == transmission);
    assert(sender.poll(sentAt + sonar_profile_tx_v1::ACK_RETRY_MS - 1U) ==
           PollResult::WAITING_FOR_ACK);
    if (transmission < sonar_profile_tx_v1::MAX_TRANSMISSIONS_PER_CHUNK) {
      assert(sender.poll(sentAt + sonar_profile_tx_v1::ACK_RETRY_MS) ==
             PollResult::RETRY_READY);
      sentAt += sonar_profile_tx_v1::ACK_RETRY_MS;
    }
  }
  assert(sender.poll(sentAt + sonar_profile_tx_v1::ACK_RETRY_MS - 1U) ==
         PollResult::WAITING_FOR_ACK);
  assert(sender.poll(sentAt + sonar_profile_tx_v1::ACK_RETRY_MS) ==
         PollResult::RETRIES_EXHAUSTED);
  assert(!sender.pending());
}

static void testTransferExpiryResetAndRollover() {
  Sender sender;
  assert(sender.begin(11U, 500U));
  assert(sender.poll(500U + sonar_profile_tx_v1::TRANSFER_TIMEOUT_MS) ==
         PollResult::READY); // Deadline is inclusive, matching Boat policy.
  assert(sender.poll(501U + sonar_profile_tx_v1::TRANSFER_TIMEOUT_MS) ==
         PollResult::TRANSFER_EXPIRED);
  assert(!sender.pending());

  assert(sender.begin(14U, 600U));
  assert(sender.noteTransmission(600U));
  assert(sender.acknowledge(14U,0U,
      601U+sonar_profile_tx_v1::TRANSFER_TIMEOUT_MS)==AckResult::IGNORED);
  assert(!sender.pending()); // A late receipt cannot revive an expired transfer.

  assert(sender.begin(12U, 800U));
  sender.reset(); // Authenticated session rollover clears all pending state.
  assert(sender.poll(900U) == PollResult::IDLE);
  assert(!sender.awaitingAck());

  const uint32_t start = UINT32_MAX - 100U;
  assert(sender.begin(13U, start));
  assert(sender.noteTransmission(start));
  assert(sender.poll(start + sonar_profile_tx_v1::ACK_RETRY_MS - 1U) ==
         PollResult::WAITING_FOR_ACK);
  assert(sender.poll(start + sonar_profile_tx_v1::ACK_RETRY_MS) ==
         PollResult::RETRY_READY);
  assert(sender.poll(start + sonar_profile_tx_v1::TRANSFER_TIMEOUT_MS) ==
         PollResult::READY);
  assert(sender.poll(start + sonar_profile_tx_v1::TRANSFER_TIMEOUT_MS + 1U) ==
         PollResult::TRANSFER_EXPIRED);
}

static void testCompleteProfileRequiresEveryChunkReceipt() {
  Sender sender;
  assert(sender.begin(15U, 0U));
  uint32_t now = 0U;
  for (uint8_t chunk = 0U; chunk < sonar_profile_v1::CHUNK_COUNT; ++chunk) {
    assert(sender.poll(now) == PollResult::READY);
    assert(sender.chunkIndex() == chunk);
    assert(sender.noteTransmission(now));
    const AckResult ack = sender.acknowledge(15U, chunk,now);
    if (chunk + 1U == sonar_profile_v1::CHUNK_COUNT) {
      assert(ack == AckResult::PROFILE_COMPLETE);
      assert(!sender.pending());
    } else {
      assert(ack == AckResult::CHUNK_ADVANCED);
      now += 1U;
    }
  }
}

int main() {
  testMatchingAndStaleAcknowledgements();
  testRetryCadenceAndTransmissionLimit();
  testTransferExpiryResetAndRollover();
  testCompleteProfileRequiresEveryChunkReceipt();
  return 0;
}

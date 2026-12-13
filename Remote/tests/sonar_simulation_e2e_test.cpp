// Deterministic host-only paths for synthetic and measured profiles: Boat sender
// and payload encoder -> authenticated-transport payload boundary -> Remote
// decode, reassembly and display-model selection. No physical hardware.
#include "radio_payload_codec.h"
#include "radio_payload_encoder.h"
#include "radio_protocol.h"
#include "boat_telemetry.h"
#include "sonar_display_model.h"
#include "sonar_profile_ack_v1.h"
#include "sonar_profile_tx_v1.h"
#include "sonar_simulation_v1.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t fakeNow = 100U;
uint32_t millis() { return fakeNow; }

int main() {
  uint8_t synthetic[sonar_simulation_v1::BIN_COUNT]{};
  uint8_t repeat[sonar_simulation_v1::BIN_COUNT]{};
  sonar_simulation_v1::makeProfile(synthetic);
  sonar_simulation_v1::makeProfile(repeat);
  assert(memcmp(synthetic, repeat, sizeof(synthetic)) == 0);
  assert(synthetic[31] >= 190U && synthetic[75] >= 190U);
  constexpr uint8_t profileId = 0xD1U;

  // The bounded receiver must tolerate delayed/reordered fragments, but it
  // must reject nonzero padding beyond the final profile bin.
  sonar_simulation_v1::Reassembler reorderedReceiver;
  uint8_t reorderedProfile[sonar_simulation_v1::BIN_COUNT]{};
  for (int chunk = sonar_simulation_v1::CHUNK_COUNT - 1; chunk >= 0; --chunk) {
    uint8_t fragment[8]{};
    assert(sonar_simulation_v1::encode(profileId, static_cast<uint8_t>(chunk),
        synthetic, fragment));
    const bool complete = reorderedReceiver.push(fragment, fakeNow++, reorderedProfile);
    assert(complete == (chunk == 0));
  }
  assert(memcmp(reorderedProfile, synthetic, sizeof(synthetic)) == 0);
  uint8_t malformedFinal[8]{};
  sonar_simulation_v1::Fragment decodedFinal{};
  assert(sonar_simulation_v1::encode(profileId,
      static_cast<uint8_t>(sonar_simulation_v1::CHUNK_COUNT - 1U), synthetic,
      malformedFinal));
  malformedFinal[6] = 1U; // final chunk carries only bins 125..127
  assert(!sonar_simulation_v1::decode(malformedFinal, decodedFinal));

  telemetryInit();
  uint8_t testKey[32]{};
  for (uint8_t i = 0; i < sizeof(testKey); ++i) testKey[i] = static_cast<uint8_t>(i + 1U);
  sonar_profile_tx_v1::Sender boatProfileTransfer;
  assert(boatProfileTransfer.begin(profileId, fakeNow));
  for (uint8_t chunk = 0; chunk < sonar_simulation_v1::CHUNK_COUNT; ++chunk) {
    assert(boatProfileTransfer.poll(fakeNow) == sonar_profile_tx_v1::PollResult::READY);
    RadioDecodedPayload outbound{};
    outbound.kind = RADIO_PAYLOAD_SONAR_SIMULATION_FRAGMENT;
    outbound.sonarSimulationProfileId = boatProfileTransfer.profileId();
    outbound.sonarSimulationProfileChunk = boatProfileTransfer.chunkIndex();
    const uint16_t offset = static_cast<uint16_t>(chunk) * sonar_simulation_v1::BINS_PER_CHUNK;
    for (uint8_t i = 0; i < 5U && offset + i < sizeof(synthetic); ++i)
      outbound.sonarSimulationProfileBins[i] = synthetic[offset + i];

    RadioFrame boatFrame{};
    radio_frameInit(boatFrame, RADIO_MSG_TELEMETRY, 2U, 1U,
        static_cast<uint16_t>(chunk + 1U), 0U, fakeNow, 7U);
    uint8_t schedulerPayload[8]{};
    assert(sonar_simulation_v1::encode(profileId, chunk, synthetic, schedulerPayload));
    uint8_t genericPayload[8]{};
    assert(radio_encodeTelemetryPayload(outbound, genericPayload));
    assert(memcmp(schedulerPayload, genericPayload, sizeof(schedulerPayload)) == 0);
    memcpy(boatFrame.payload, schedulerPayload, sizeof(schedulerPayload));
    assert(radio_frameSeal(boatFrame, testKey));
    // The test transport models Remote's authenticated primary receive gate.
    assert(boatFrame.sourceId == 2U && boatFrame.destinationId == 1U);
    assert(boatFrame.type == RADIO_MSG_TELEMETRY && boatFrame.sessionEpoch == 7U);
    assert(radio_frameVerify(boatFrame, testKey));
    RadioFrame tampered = boatFrame;
    tampered.payload[3] ^= 0x01U;
    assert(!radio_frameVerify(tampered, testKey));
    RadioDecodedPayload received{};
    assert(radio_decodeTelemetryPayload(boatFrame.payload, received));
    assert(received.kind == RADIO_PAYLOAD_SONAR_SIMULATION_FRAGMENT);
    assert(received.sonarSimulationProfileChunk == chunk);
    for (uint8_t i = 0; i < 5U && offset + i < sizeof(synthetic); ++i)
      assert(received.sonarSimulationProfileBins[i] == synthetic[offset + i]);
    assert(!telemetryApplyRadioPayload(received, false, fakeNow));
    assert(telemetryApplyRadioPayload(received, true, fakeNow));
    assert(boatProfileTransfer.noteTransmission(fakeNow));
    assert(boatProfileTransfer.acknowledge(profileId, chunk, fakeNow) ==
        (chunk + 1U == sonar_simulation_v1::CHUNK_COUNT ?
            sonar_profile_tx_v1::AckResult::PROFILE_COMPLETE :
            sonar_profile_tx_v1::AckResult::CHUNK_ADVANCED));
    fakeNow += 20U;
  }

  BoatState remote{};
  telemetryApplyToBoatState(remote, fakeNow);
  assert(remote.sonarSimulationProfileValid);
  assert(remote.sonarSimulationProfileId == profileId);
  for (uint8_t i = 0; i < sizeof(synthetic); ++i) {
    if (remote.sonarSimulationProfile[i] != synthetic[i]) {
      fprintf(stderr, "simulation profile mismatch at %u: remote=%u expected=%u\n",
          static_cast<unsigned>(i), static_cast<unsigned>(remote.sonarSimulationProfile[i]),
          static_cast<unsigned>(synthetic[i]));
      break;
    }
  }
  assert(memcmp(remote.sonarSimulationProfile, synthetic, sizeof(synthetic)) == 0);
  assert(!remote.sonarReadingValid && !remote.sonarActive);
  assert(!remote.sonarEchoProfileValid);
  assert(!remote.actuatorSafetyReady && !remote.emergencyStopConfirmed);

  const sonar_display_model::ProfileView preview = sonar_display_model::select(
      remote.sonarEchoProfileValid, remote.sonarEchoProfile, remote.sonarEchoProfileId,
      remote.sonarSimulationProfileValid, remote.sonarSimulationProfile,
      remote.sonarSimulationProfileId);
  assert(preview.source == sonar_display_model::Source::Simulation);
  assert(preview.bins == remote.sonarSimulationProfile && !preview.liveMeasurement);
  assert(preview.depthCm == 750U && preview.rangeCm == 1500U);
  assert(strcmp(preview.status, "SIMULATION: NOT A LIVE READING") == 0);

  // Synthetic telemetry expires independently of measured depth validity.
  const uint32_t receivedAt = telemetry.sonarSimulationProfileReceivedAtMs;
  BoatState boundary{};
  telemetryApplyToBoatState(boundary, receivedAt + 5000U);
  assert(boundary.sonarSimulationProfileValid);
  BoatState expired{};
  telemetryApplyToBoatState(expired, receivedAt + 5001U);
  assert(!expired.sonarSimulationProfileValid);
  assert(!expired.sonarReadingValid && !expired.sonarEchoProfileValid);

  // If real measured bins are available, the preview must never hide them.
  uint8_t measured[sonar_simulation_v1::BIN_COUNT]{};
  measured[10] = 123U;
  const sonar_display_model::ProfileView livePreferred =
      sonar_display_model::select(true, measured, 0x22U, true,
          remote.sonarSimulationProfile, remote.sonarSimulationProfileId);
  assert(livePreferred.source == sonar_display_model::Source::Measured);
  assert(livePreferred.bins == measured && livePreferred.liveMeasurement);
  assert(livePreferred.profileId == 0x22U);

  // Exercise the same priority policy that maps these states to sonar-screen
  // labels, including fresh measurements arriving before a power ACK.
  using sonar_display_model::Status;
  assert(sonar_display_model::selectStatus(
      true,true,true,true,true,true,true,true)==Status::Waiting);
  assert(sonar_display_model::selectStatus(
      false,true,true,true,true,true,true,true)==Status::Replay);
  assert(sonar_display_model::selectStatus(
      false,false,true,true,true,true,true,true)==Status::StandbyAcknowledged);
  assert(sonar_display_model::selectStatus(
      false,false,false,true,true,true,true,false)==Status::Simulation);
  assert(sonar_display_model::selectStatus(
      false,false,false,false,true,true,true,false)==Status::LiveEchoWithHeading);
  assert(sonar_display_model::selectStatus(
      false,false,false,false,true,true,false,false)==Status::LiveEchoWithoutHeading);
  assert(sonar_display_model::selectStatus(
      false,false,false,false,true,false,false,false)==Status::LiveDepthWithoutProfile);
  assert(sonar_display_model::selectStatus(
      false,false,false,false,false,true,false,false)==Status::LiveProfileOnly);
  assert(sonar_display_model::selectStatus(
      false,false,false,false,false,false,false,true)==Status::OnAcknowledgedWithoutData);
  assert(sonar_display_model::selectStatus(
      false,false,false,false,false,false,false,false)==Status::PowerUnknown);

  // Carry one measured echo envelope from Boat's stop-and-wait sender through
  // authenticated telemetry, Remote reassembly, and measured-profile selection.
  telemetryInit();
  uint8_t measuredProfile[sonar_profile_v1::BIN_COUNT]{};
  for (uint8_t i = 0U; i < sonar_profile_v1::BIN_COUNT; ++i)
    measuredProfile[i] = static_cast<uint8_t>(
        (static_cast<uint16_t>(i) * 37U + 11U) & 0xFFU);
  constexpr uint8_t measuredProfileId = 0x3AU;
  sonar_profile_ack_v1::Receipt remoteProfileReceipt;
  sonar_profile_tx_v1::Sender measuredTransfer;
  uint32_t measuredNow = fakeNow + 100U;
  assert(measuredTransfer.begin(measuredProfileId, measuredNow));
  for (uint8_t chunk = 0U; chunk < sonar_profile_v1::CHUNK_COUNT; ++chunk) {
    assert(measuredTransfer.poll(measuredNow) == sonar_profile_tx_v1::PollResult::READY);
    assert(measuredTransfer.chunkIndex() == chunk);

    RadioDecodedPayload outbound{};
    outbound.kind = RADIO_PAYLOAD_SONAR_PROFILE_FRAGMENT;
    outbound.sonarProfileId = measuredProfileId;
    outbound.sonarProfileChunk = chunk;
    const uint16_t offset = static_cast<uint16_t>(chunk) * sonar_profile_v1::BINS_PER_CHUNK;
    for (uint8_t i = 0U; i < sonar_profile_v1::BINS_PER_CHUNK &&
         offset + i < sizeof(measuredProfile); ++i)
      outbound.sonarProfileBins[i] = measuredProfile[offset + i];

    uint8_t expectedPayload[8]{};
    uint8_t encodedPayload[8]{};
    assert(sonar_profile_v1::encode(measuredProfileId, chunk, measuredProfile,
                                    expectedPayload));
    assert(radio_encodeTelemetryPayload(outbound, encodedPayload));
    assert(memcmp(expectedPayload, encodedPayload, sizeof(expectedPayload)) == 0);

    RadioFrame boatFrame{};
    radio_frameInit(boatFrame, RADIO_MSG_TELEMETRY, 2U, 1U,
        static_cast<uint16_t>(chunk + 1U), 0U, measuredNow, 9U);
    memcpy(boatFrame.payload, encodedPayload, sizeof(encodedPayload));
    assert(radio_frameSeal(boatFrame, testKey));
    assert(radio_frameVerify(boatFrame, testKey));
    assert(measuredTransfer.noteTransmission(measuredNow));

    RadioDecodedPayload received{};
    assert(radio_decodeTelemetryPayload(boatFrame.payload, received));
    assert(received.kind == RADIO_PAYLOAD_SONAR_PROFILE_FRAGMENT);
    assert(received.sonarProfileId == measuredProfileId &&
           received.sonarProfileChunk == chunk);
    if (chunk == 0U)
      assert(!telemetryApplyRadioPayload(received, false, measuredNow));
    assert(telemetryApplyRadioPayload(received, true, measuredNow));
    // Mirror Remote's primary-link receipt path, then return the ACK in the
    // authenticated heartbeat format consumed by Boat's production parser.
    assert(remoteProfileReceipt.record(received.sonarProfileId,
                                       received.sonarProfileChunk, measuredNow));
    uint8_t ackProfileId = 0U;
    uint8_t ackChunk = 0U;
    assert(remoteProfileReceipt.snapshot(measuredNow, ackProfileId, ackChunk));
    uint8_t heartbeatPayload[8]{};
    assert(radio_encodeHeartbeatWithSonarAck(
        1U, 1U, ackProfileId, ackChunk, heartbeatPayload));
    RadioFrame remoteHeartbeat{};
    radio_frameInit(remoteHeartbeat, RADIO_MSG_HEARTBEAT, 1U, 2U,
        static_cast<uint16_t>(300U + chunk), 0U, measuredNow, 9U);
    memcpy(remoteHeartbeat.payload, heartbeatPayload, sizeof(heartbeatPayload));
    assert(radio_frameSeal(remoteHeartbeat, testKey));
    assert(remoteHeartbeat.sourceId == 1U && remoteHeartbeat.destinationId == 2U);
    assert(remoteHeartbeat.type == RADIO_MSG_HEARTBEAT &&
           remoteHeartbeat.sessionEpoch == 9U);
    assert(radio_frameVerify(remoteHeartbeat, testKey));
    RadioFrame forgedHeartbeat = remoteHeartbeat;
    forgedHeartbeat.payload[3] ^= 0x01U;
    assert(!radio_frameVerify(forgedHeartbeat, testKey));
    RadioDecodedPayload boatHeartbeat{};
    if (chunk == 0U) {
      // Drop the first ACK in transit. Boat must wait for the configured
      // timeout, retransmit the same fragment, and advance only on the ACK
      // produced after Remote accepts that duplicate fragment.
      assert(measuredTransfer.poll(measuredNow +
          sonar_profile_tx_v1::ACK_RETRY_MS - 1U) ==
          sonar_profile_tx_v1::PollResult::WAITING_FOR_ACK);
      const uint32_t retryAt = measuredNow +
          sonar_profile_tx_v1::ACK_RETRY_MS;
      assert(measuredTransfer.poll(retryAt) ==
          sonar_profile_tx_v1::PollResult::RETRY_READY);
      assert(measuredTransfer.noteTransmission(retryAt));

      RadioFrame retriedBoatFrame{};
      radio_frameInit(retriedBoatFrame, RADIO_MSG_TELEMETRY, 2U, 1U,
          0x100U, 0U, retryAt, 9U);
      memcpy(retriedBoatFrame.payload, encodedPayload, sizeof(encodedPayload));
      assert(radio_frameSeal(retriedBoatFrame, testKey));
      assert(radio_frameVerify(retriedBoatFrame, testKey));
      assert(retriedBoatFrame.sequence == 0x100U &&
             memcmp(retriedBoatFrame.payload, boatFrame.payload,
                    sizeof(boatFrame.payload)) == 0);

      RadioDecodedPayload retriedFragment{};
      assert(radio_decodeTelemetryPayload(retriedBoatFrame.payload,
                                          retriedFragment));
      assert(retriedFragment.kind == RADIO_PAYLOAD_SONAR_PROFILE_FRAGMENT &&
             retriedFragment.sonarProfileId == measuredProfileId &&
             retriedFragment.sonarProfileChunk == chunk);
      assert(telemetryApplyRadioPayload(retriedFragment, true, retryAt));
      assert(remoteProfileReceipt.record(retriedFragment.sonarProfileId,
          retriedFragment.sonarProfileChunk, retryAt));
      assert(remoteProfileReceipt.snapshot(retryAt, ackProfileId, ackChunk));
      assert(ackProfileId == measuredProfileId && ackChunk == chunk);

      uint8_t retryHeartbeatPayload[8]{};
      assert(radio_encodeHeartbeatWithSonarAck(
          1U, 1U, ackProfileId, ackChunk, retryHeartbeatPayload));
      RadioFrame retryHeartbeat{};
      radio_frameInit(retryHeartbeat, RADIO_MSG_HEARTBEAT, 1U, 2U,
          0x200U, 0U, retryAt, 9U);
      memcpy(retryHeartbeat.payload, retryHeartbeatPayload,
             sizeof(retryHeartbeatPayload));
      assert(radio_frameSeal(retryHeartbeat, testKey));
      assert(radio_frameVerify(retryHeartbeat, testKey));
      assert(radio_decodeHeartbeatPayload(retryHeartbeat.payload,
                                          boatHeartbeat));
      assert(boatHeartbeat.sonarProfileAckValid &&
             boatHeartbeat.sonarProfileAckId == measuredProfileId &&
             boatHeartbeat.sonarProfileAckChunk == chunk);
      measuredNow = retryAt;
    } else {
      assert(radio_decodeHeartbeatPayload(remoteHeartbeat.payload,
                                          boatHeartbeat));
    }
    assert(boatHeartbeat.kind == RADIO_PAYLOAD_HEARTBEAT &&
           boatHeartbeat.sonarProfileAckValid &&
           boatHeartbeat.sonarProfileAckId == measuredProfileId &&
           boatHeartbeat.sonarProfileAckChunk == chunk);

    const auto ack = measuredTransfer.acknowledge(
        boatHeartbeat.sonarProfileAckId, boatHeartbeat.sonarProfileAckChunk,
        measuredNow);
    assert(ack == (chunk + 1U == sonar_profile_v1::CHUNK_COUNT
        ? sonar_profile_tx_v1::AckResult::PROFILE_COMPLETE
        : sonar_profile_tx_v1::AckResult::CHUNK_ADVANCED));
    if (chunk + 1U < sonar_profile_v1::CHUNK_COUNT)
      assert(measuredTransfer.acknowledge(boatHeartbeat.sonarProfileAckId,
          boatHeartbeat.sonarProfileAckChunk, measuredNow) ==
          sonar_profile_tx_v1::AckResult::IGNORED);
    measuredNow += 20U;
  }
  assert(!measuredTransfer.pending());

  BoatState measuredRemote{};
  telemetryApplyToBoatState(measuredRemote, measuredNow);
  assert(measuredRemote.sonarEchoProfileValid);
  assert(measuredRemote.sonarEchoProfileId == measuredProfileId);
  assert(memcmp(measuredRemote.sonarEchoProfile, measuredProfile,
                sizeof(measuredProfile)) == 0);
  assert(!measuredRemote.sonarSimulationProfileValid);
  const sonar_display_model::ProfileView measuredView =
      sonar_display_model::select(measuredRemote.sonarEchoProfileValid,
          measuredRemote.sonarEchoProfile, measuredRemote.sonarEchoProfileId,
          measuredRemote.sonarSimulationProfileValid,
          measuredRemote.sonarSimulationProfile,
          measuredRemote.sonarSimulationProfileId);
  assert(measuredView.source == sonar_display_model::Source::Measured);
  assert(measuredView.bins == measuredRemote.sonarEchoProfile &&
         measuredView.liveMeasurement);
  assert(measuredView.profileId == measuredProfileId);
  assert(sonar_display_model::selectStatus(false,false,false,false,false,true,
      false,false) == Status::LiveProfileOnly);
  return 0;
}


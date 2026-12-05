#pragma once
#include <stdint.h>
#include "sonar_data_protocol.h"

// Fixed-size authenticated-link-to-UART envelope. Radio authentication happens
// before Boat forwards this compact command to the Sonar coprocessor.
namespace sonar_power_v1 {
constexpr uint8_t FRAME_SIZE = 8U;
constexpr uint8_t MAGIC0 = 0xA5U;
constexpr uint8_t MAGIC1 = 0x5AU;
constexpr uint8_t VERSION = 1U;
constexpr uint8_t REQUEST = 1U;
constexpr uint8_t ACK = 2U;
constexpr uint8_t OFF = 0U;
constexpr uint8_t ON = 1U;

struct Frame {
  uint8_t type = 0U;
  uint8_t state = 0U;
  uint16_t commandId = 0U;
};

// XOR a bounded byte range for the compact legacy sonar power command envelope.
inline uint8_t checksum(const uint8_t *bytes, uint8_t count) {
  uint8_t value = 0U;
  for (uint8_t i = 0U; i < count; ++i) value ^= bytes[i];
  return value;
}

// Encode one nonzero correlated ON/OFF request or reply into the fixed frame.
inline bool encode(uint8_t type, uint8_t state, uint16_t commandId,
                   uint8_t out[FRAME_SIZE]) {
  if (!out || (type != REQUEST && type != ACK) || state > ON || commandId == 0U)
    return false;
  out[0] = MAGIC0; out[1] = MAGIC1; out[2] = VERSION; out[3] = type;
  out[4] = state; out[5] = static_cast<uint8_t>(commandId);
  out[6] = static_cast<uint8_t>(commandId >> 8U);
  out[7] = checksum(out + 2U, 5U);
  return true;
}

class Parser {
 public:
  // Abandon an incomplete control frame and restart magic-byte search.
  void reset() { used_ = 0U; }
  // Report whether the parser has buffered part of a candidate control frame.
  bool pending() const { return used_ != 0U; }
  // Consume one serial byte and emit only a complete checksum-valid power frame.
  bool feed(uint8_t byte, Frame &out) {
    if (used_ == 0U) {
      if (byte == MAGIC0) bytes_[used_++] = byte;
      return false;
    }
    if (used_ == 1U && byte != MAGIC1) {
      used_ = byte == MAGIC0 ? 1U : 0U;
      if (used_) bytes_[0] = MAGIC0;
      return false;
    }
    bytes_[used_++] = byte;
    if (used_ < FRAME_SIZE) return false;
    used_ = 0U;
    const uint16_t id = static_cast<uint16_t>(bytes_[5]) |
                        (static_cast<uint16_t>(bytes_[6]) << 8U);
    if (bytes_[2] != VERSION || (bytes_[3] != REQUEST && bytes_[3] != ACK) ||
        bytes_[4] > ON || id == 0U || checksum(bytes_ + 2U, 5U) != bytes_[7])
      return false;
    out.type=bytes_[3]; out.state=bytes_[4]; out.commandId=id;
    return true;
  }
 private:
  uint8_t bytes_[FRAME_SIZE]{};
  uint8_t used_ = 0U;
};
} // namespace sonar_power_v1

// Auxiliary lighting candidate: independent of the legacy sonar power command.
// Codec only: no GPIO, radio command ID, or live UART binding authorized.
namespace sonar_light_v1 {
constexpr uint8_t MAGIC0=0xD6U, MAGIC1=0x6DU, VERSION=1U, FRAME_SIZE=10U;
constexpr uint8_t REQUEST=1U, REPLY=2U, OFF=0U, ON=1U;
constexpr uint8_t DESIRED=0U, APPLIED=1U, REJECTED=2U, UNKNOWN=3U;
constexpr uint32_t REQUEST_TIMEOUT_MS=2000U; // provisional, includes wake

struct Frame {
  uint8_t type;
  uint8_t state; // requested state, not measured lamp state
  uint16_t commandId;
  uint8_t result;
};

// Validate the auxiliary-light message kind, command ID, state and request/reply result pairing.
inline bool valid(const Frame &f) {
  return f.commandId != 0U && f.state <= ON &&
      ((f.type == REQUEST && f.result == DESIRED) ||
       (f.type == REPLY && f.result >= APPLIED && f.result <= UNKNOWN));
}
// Compute CRC-16/CCITT-FALSE over the auxiliary-light wire fields.
inline uint16_t crc16(const uint8_t *p, uint8_t n) {
  uint16_t crc=0xFFFFU;
  for (uint8_t i=0U; i<n; ++i) {
    crc ^= static_cast<uint16_t>(p[i]) << 8U;
    for (uint8_t bit=0U; bit<8U; ++bit)
      crc=static_cast<uint16_t>((crc & 0x8000U) ? (crc << 1U)^0x1021U : crc << 1U);
  }
  return crc;
}
// Serialize a validated light request/result with CRC; this codec alone does not enable GPIO.
inline bool encode(const Frame &f, uint8_t out[FRAME_SIZE]) {
  if (!out || !valid(f)) return false;
  out[0]=MAGIC0; out[1]=MAGIC1; out[2]=VERSION; out[3]=f.type;
  out[4]=f.state; out[5]=static_cast<uint8_t>(f.commandId);
  out[6]=static_cast<uint8_t>(f.commandId >> 8U); out[7]=f.result;
  const uint16_t crc=crc16(out+2U,6U);
  out[8]=static_cast<uint8_t>(crc >> 8U); out[9]=static_cast<uint8_t>(crc);
  return true;
}
class Parser {
 public:
  // Drop partial light-frame bytes and return to magic detection.
  void reset() { used_=0U; }
  // Report whether bytes from a light frame are currently buffered.
  bool pending() const { return used_!=0U; }
  // Consume one stream byte and publish only a complete, validated light frame.
  bool feed(uint8_t byte, Frame &out) {
    if (!used_) {
      if (byte==MAGIC0) bytes_[used_++]=byte;
      return false;
    }
    if (used_==1U && byte!=MAGIC1) {
      used_=byte==MAGIC0 ? 1U : 0U;
      if (used_) bytes_[0]=MAGIC0;
      return false;
    }
    bytes_[used_++]=byte;
    if (used_<FRAME_SIZE) return false;
    reset();
    const Frame candidate{bytes_[3],bytes_[4],
        static_cast<uint16_t>(static_cast<uint16_t>(bytes_[5]) |
                              (static_cast<uint16_t>(bytes_[6]) << 8U)),bytes_[7]};
    const uint16_t received=static_cast<uint16_t>(
        (static_cast<uint16_t>(bytes_[8]) << 8U) | bytes_[9]);
    if (bytes_[2]!=VERSION || !valid(candidate) ||
        received!=crc16(bytes_+2U,6U)) return false;
    out=candidate;
    return true;
  }
 private:
  uint8_t bytes_[FRAME_SIZE]{};
  uint8_t used_=0U;
};

// Candidate single-owner demux for Boat-to-Sonar control requests only.
// A selected parser owns its interior bytes. Partial frames expire on a gap.
enum class ControlKind : uint8_t { NONE, POWER, LIGHT };
class ControlParser {
 public:
  // Clear selected parser ownership and both partial request buffers.
  void reset() { owner_=ControlKind::NONE; power_.reset(); light_.reset(); }
  // Select one control protocol at its magic byte and keep ownership until its frame ends or expires.
  ControlKind feed(uint8_t byte, uint32_t now, sonar_power_v1::Frame &power, Frame &light) {
    if (owner_!=ControlKind::NONE && uint32_t(now-lastByte_)>=50U) reset();
    if (owner_==ControlKind::NONE) {
      if (byte==sonar_power_v1::MAGIC0) owner_=ControlKind::POWER;
      else if (byte==MAGIC0) owner_=ControlKind::LIGHT;
      else return ControlKind::NONE;
    }
    lastByte_=now;
    if (owner_==ControlKind::POWER) {
      const bool complete=power_.feed(byte,power);
      if (!power_.pending()) owner_=ControlKind::NONE;
      return complete ? ControlKind::POWER : ControlKind::NONE;
    }
    const bool complete=light_.feed(byte,light);
    if (!light_.pending()) owner_=ControlKind::NONE;
    return complete ? ControlKind::LIGHT : ControlKind::NONE;
  }
 private:
  ControlKind owner_=ControlKind::NONE;
  uint32_t lastByte_=0U;
  sonar_power_v1::Parser power_{};
  Parser light_{};
};

// Sonar-to-Boat mux. Binary frames own all their bytes, including payloads
// containing another protocol's magic. ASCII bytes are returned only when
// outside binary ownership; the existing DBT decoder validates its checksum.
enum class ReceiveKind : uint8_t { NONE, ASCII, POWER, LIGHT, DATA };
class ReceiveParser {
 public:
  // Abandon current ASCII/binary ownership and clear partial binary frames.
  void reset() { owner_=ReceiveKind::NONE; power_.reset(); light_.reset(); data_.reset(); }
  // Route binary frames to their parser while returning ordinary bytes as ASCII only when unowned.
  ReceiveKind feed(uint8_t byte,uint32_t now,sonar_power_v1::Frame &power,
                   Frame &light,sonar_data_v1::Frame &data) {
    if (owner_!=ReceiveKind::NONE && uint32_t(now-lastByte_)>=50U) reset();
    if (owner_==ReceiveKind::NONE) {
      if (byte==sonar_power_v1::MAGIC0) owner_=ReceiveKind::POWER;
      else if (byte==MAGIC0) owner_=ReceiveKind::LIGHT;
      else if (byte==sonar_data_v1::MAGIC0) owner_=ReceiveKind::DATA;
      else return ReceiveKind::ASCII;
    }
    lastByte_=now;
    const auto kind=owner_;
    bool complete=false,pending=false;
    switch (kind) {
      case ReceiveKind::POWER: complete=power_.feed(byte,power); pending=power_.pending(); break;
      case ReceiveKind::LIGHT: complete=light_.feed(byte,light); pending=light_.pending(); break;
      case ReceiveKind::DATA: complete=data_.feed(byte,data); pending=data_.pending(); break;
      default: reset(); return ReceiveKind::NONE;
    }
    if (!pending) owner_=ReceiveKind::NONE;
    return complete ? kind : ReceiveKind::NONE;
  }
 private:
  ReceiveKind owner_=ReceiveKind::NONE;
  uint32_t lastByte_=0U;
  sonar_power_v1::Parser power_{};
  Parser light_{};
  sonar_data_v1::Parser data_{};
};

// One outstanding auxiliary transaction, including wake/settle time. Caller
// must invalidate on radio session change and avoid reusing live request IDs.
enum class Outcome : uint8_t { NONE, WAITING, APPLIED, REJECTED, UNKNOWN };
class Transaction {
 public:
  // Begin one correlated light operation only when no previous result is outstanding.
  bool begin(uint16_t id,bool on,uint32_t now) {
    if (outcome_!=Outcome::NONE || !id) return false;
    request_={REQUEST,on?ON:OFF,id,DESIRED};
    started_=now; sent_=false; outcome_=Outcome::WAITING;
    return true;
  }
  // Return the immutable request associated with the active transaction.
  const Frame &request() const { return request_; }
  // Mark the transport write as admitted once and start the response timing boundary.
  bool markSent(uint32_t now) {
    update(now);
    if (outcome_!=Outcome::WAITING || sent_) return false;
    sent_=true; sentAt_=now;
    return true;
  }
  // Expire a still-waiting operation to UNKNOWN after the bounded wake-inclusive timeout.
  void update(uint32_t now) {
    if (outcome_==Outcome::WAITING && uint32_t(now-started_)>=REQUEST_TIMEOUT_MS)
      outcome_=Outcome::UNKNOWN;
  }
  // Accept only a sent, timely, matching reply and map it to an explicit terminal outcome.
  bool observe(const Frame &reply,uint32_t now) {
    update(now);
    if (outcome_!=Outcome::WAITING || !sent_ ||
        uint32_t(now-sentAt_)>=0x80000000U || !valid(reply) ||
        reply.type!=REPLY || reply.commandId!=request_.commandId ||
        reply.state!=request_.state) return false;
    outcome_=reply.result==APPLIED ? Outcome::APPLIED :
        (reply.result==REJECTED ? Outcome::REJECTED : Outcome::UNKNOWN);
    return true;
  }
  // Report the current transaction state without consuming its terminal result.
  Outcome outcome() const { return outcome_; }
  // Invalidate an outstanding operation when its radio/session ownership changes.
  void invalidate() {
    if (outcome_==Outcome::WAITING) outcome_=Outcome::UNKNOWN;
  }
  // Consume a terminal result once and release the stored request identity.
  bool take(uint16_t &id,Outcome &result) {
    if (outcome_==Outcome::NONE || outcome_==Outcome::WAITING) return false;
    id=request_.commandId; result=outcome_;
    outcome_=Outcome::NONE; request_={}; sent_=false;
    return true;
  }
 private:
  Frame request_{};
  uint32_t started_=0U,sentAt_=0U;
  bool sent_=false;
  Outcome outcome_=Outcome::NONE;
};

// Pure policy. Reset does NOT prove physical OFF. Caller must establish
// output evidence after default-off initialization. Failed write is UNKNOWN.
enum class LightState : uint8_t { UNKNOWN, OFF, ON };
class Services {
 public:
  // Reset software policy to sonar OFF requested and light state UNKNOWN.
  void reset() { sonarRequested_=false; lights_=LightState::UNKNOWN; }
  // Record the requested sonar state; this is intent, not physical proof.
  void setSonarRequested(bool enabled) { sonarRequested_=enabled; }
  // Record externally established light evidence; UNKNOWN cannot authorize sleep.
  void setLightEvidence(LightState state) { lights_=state; }
  // Return the requested sonar state used by standby policy.
  bool sonarRequested() const { return sonarRequested_; }
  // Return the last externally supplied light state evidence.
  LightState lights() const { return lights_; }
  // Permit deep sleep only after requested sonar OFF, confirmed light/AFE OFF,
  // drained reply data and no outstanding transaction.
  bool mayDeepSleep(bool afeConfirmedOff,bool replyDrained,bool transactionPending) const {
    return !sonarRequested_ && lights_==LightState::OFF && afeConfirmedOff &&
        replyDrained && !transactionPending;
  }
 private:
  bool sonarRequested_=false;
  LightState lights_=LightState::UNKNOWN;
};
} // namespace sonar_light_v1

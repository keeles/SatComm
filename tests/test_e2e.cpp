#include "../src/crypto.hpp"
#include "../src/hex.hpp"
#include "../src/payload.hpp"
#include "../src/server.hpp"
#include <cassert>
#include <cstdio>
using namespace sat;

static void same_payload(const Payload &a, const Payload &b) {
  assert(a.seq == b.seq);
  assert(a.contact_id == b.contact_id);
  assert(a.message_id == b.message_id);
  assert(a.flags == b.flags);
  assert(a.lat_e7 == b.lat_e7);
  assert(a.lon_e7 == b.lon_e7);
  assert(a.battery_pct == b.battery_pct);
}

int main() {
  Key key{};
  for (size_t i = 0; i < key.size(); i++)
    key[i] = static_cast<uint8_t>(i);

  const uint8_t device_id = 1;

  Payload p;
  p.seq = 42;
  p.contact_id = 2;
  p.message_id = 7;
  p.flags = FLAG_POS_VALID | FLAG_BATT_VALID;
  p.lat_e7 = 495000000;
  p.lon_e7 = -1232000000;
  p.battery_pct = 87;

  // Device side: encode, seal, and hex-encode.
  auto body = encode(p);
  auto sealed = seal(key, device_id, 1, body);
  auto message = to_hex(sealed.data(), sealed.size());

  // Server side: hex-decode, open, and decode.
  auto raw = from_hex(message);
  assert(raw && raw->size() == SEALED_SIZE);
  auto opened = open(key, device_id, raw->data(), raw->size());
  assert(opened && opened->counter == 1);
  assert(opened->body == body);

  auto decoded = decode(opened->body.data(), opened->body.size());
  assert(decoded);
  same_payload(*decoded, p);

  // Full server pipeline accepts the first message.
  ServerState state;
  auto result = handle_message(message, key, device_id, state);
  assert(result.reject == Reject::None);
  assert(result.counter == 1);
  assert(state.last_counter == 1);
  assert(state.contacts[2].last == 42);
  same_payload(result.payload, p);

  // Replaying the same message is rejected.
  auto replay = handle_message(message, key, device_id, state);
  assert(replay.reject == Reject::Replay);
  assert(replay.counter == 1);
  assert(state.last_counter == 1);

  // A newer message is accepted.
  Payload q = p;
  q.seq = 43;
  q.message_id = 8;
  q.battery_pct = 62;

  auto q_body = encode(q);
  auto q_sealed = seal(key, device_id, 2, q_body);
  auto q_message = to_hex(q_sealed.data(), q_sealed.size());

  auto q_result = handle_message(q_message, key, device_id, state);
  assert(q_result.reject == Reject::None);
  assert(q_result.counter == 2);
  assert(state.last_counter == 2);
  assert(state.contacts[2].last == 43);
  same_payload(q_result.payload, q);

  // An out-of-order message is rejected and does not consume its counter.
  Payload stale = p;
  stale.seq = 42;
  stale.message_id = 9;

  auto stale_sealed = seal(key, device_id, 3, encode(stale));
  auto stale_message = to_hex(stale_sealed.data(), stale_sealed.size());

  auto stale_result = handle_message(stale_message, key, device_id, state);
  assert(stale_result.reject == Reject::OutOfOrder);
  assert(stale_result.counter == 3);
  assert(state.last_counter == 2);
  assert(state.contacts[2].last == 43);

  // The same counter can still be used by a valid message.
  Payload r = q;
  r.seq = 44;
  r.message_id = 10;
  r.battery_pct = 50;

  auto r_body = encode(r);
  auto r_sealed = seal(key, device_id, 3, r_body);
  auto r_message = to_hex(r_sealed.data(), r_sealed.size());

  auto r_result = handle_message(r_message, key, device_id, state);
  assert(r_result.reject == Reject::None);
  assert(r_result.counter == 3);
  assert(state.last_counter == 3);
  assert(state.contacts[2].last == 44);
  same_payload(r_result.payload, r);

  // Sequence state is independent per contact.
  Payload other = p;
  other.contact_id = 3;
  other.seq = 1;
  other.message_id = 11;

  auto other_sealed = seal(key, device_id, 4, encode(other));
  auto other_message = to_hex(other_sealed.data(), other_sealed.size());

  auto other_result = handle_message(other_message, key, device_id, state);
  assert(other_result.reject == Reject::None);
  assert(state.last_counter == 4);
  assert(state.contacts[2].last == 44);
  assert(state.contacts[3].last == 1);
  same_payload(other_result.payload, other);

  // Invalid telemetry does not block the message; the bad field is dropped.
  Payload telemetry = other;
  telemetry.seq = 2;
  telemetry.message_id = 12;
  telemetry.flags = FLAG_BATT_VALID;
  telemetry.battery_pct = 101;

  auto telemetry_sealed = seal(key, device_id, 5, encode(telemetry));
  auto telemetry_message =
      to_hex(telemetry_sealed.data(), telemetry_sealed.size());

  auto telemetry_result =
      handle_message(telemetry_message, key, device_id, state);
  assert(telemetry_result.reject == Reject::None);
  assert(telemetry_result.counter == 5);
  assert(state.last_counter == 5);
  assert(state.contacts[3].last == 2);
  assert(telemetry_result.payload.seq == 2);
  assert(telemetry_result.payload.contact_id == 3);
  assert(telemetry_result.payload.message_id == 12);
  assert((telemetry_result.payload.flags & FLAG_BATT_VALID) == 0);
  assert(telemetry_result.payload.battery_pct == 0);

  // Tampered message is rejected and does not advance state.
  auto tampered = from_hex(r_message);
  assert(tampered && tampered->size() == SEALED_SIZE);
  (*tampered)[HDR + PAYLOAD_SIZE] ^= 0x01;
  auto tampered_hex = to_hex(tampered->data(), tampered->size());
  auto bad = handle_message(tampered_hex, key, device_id, state);
  assert(bad.reject == Reject::BadSeal);
  assert(state.last_counter == 5);

  // Invalid hex is rejected.
  auto bad_hex = handle_message("not-hex", key, device_id, state);
  assert(bad_hex.reject == Reject::BadHex);
  assert(state.last_counter == 5);

  std::puts("ok");
}

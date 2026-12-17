#include "../src/crypto.hpp"
#include "../src/hex.hpp"
#include "../src/payload.hpp"
#include "../src/server.hpp"
#include <cassert>
#include <cstdio>
#include <string>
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

static std::string make_message(const Key &key, uint8_t device_id,
                                uint32_t counter, const Payload &p) {
  auto body = encode(p);
  auto sealed = seal(key, device_id, counter, body);
  return to_hex(sealed.data(), sealed.size());
}

static void test_accept_seq() {
  ContactSeq state;
  assert(accept_seq(state, 0)); // first value is always accepted
  assert(!accept_seq(state, 0));
  assert(accept_seq(state, 1));
  assert(!accept_seq(state, 0));

  ContactSeq wrap;
  assert(accept_seq(wrap, 255));
  assert(accept_seq(wrap, 0));
  assert(accept_seq(wrap, 1));
  assert(!accept_seq(wrap, 255));

  ContactSeq gap;
  assert(accept_seq(gap, 10));
  assert(accept_seq(gap, 12)); // gaps are allowed
  assert(!accept_seq(gap, 11)); // late older message is dropped
}

int main() {
  test_accept_seq();

  Key key{};
  for (size_t i = 0; i < key.size(); i++)
    key[i] = static_cast<uint8_t>(i);

  Payload p;
  p.seq = 1;
  p.contact_id = 2;
  p.message_id = 3;
  p.flags = FLAG_POS_VALID | FLAG_BATT_VALID;
  p.lat_e7 = 495000000;
  p.lon_e7 = -1232000000;
  p.battery_pct = 87;

  ServerState state;
  auto message = make_message(key, 1, 5, p);

  // Valid message is accepted and advances state.
  auto result = handle_message(message, key, 1, state);
  assert(result.reject == Reject::None);
  assert(result.counter == 5);
  assert(state.last_counter == 5);
  assert(state.contacts[2].seen);
  assert(state.contacts[2].last == 1);
  same_payload(result.payload, p);

  // Replaying the same counter is rejected and does not change state.
  auto replay = handle_message(message, key, 1, state);
  assert(replay.reject == Reject::Replay);
  assert(replay.counter == 5);
  assert(state.last_counter == 5);
  assert(state.contacts[2].last == 1);

  // Older counter is rejected.
  auto older = handle_message(make_message(key, 1, 4, p), key, 1, state);
  assert(older.reject == Reject::Replay);
  assert(older.counter == 4);
  assert(state.last_counter == 5);

  // Newer counter and newer sequence is accepted.
  Payload newer = p;
  newer.seq = 2;
  newer.message_id = 9;
  auto newer_result =
      handle_message(make_message(key, 1, 6, newer), key, 1, state);
  assert(newer_result.reject == Reject::None);
  assert(newer_result.counter == 6);
  assert(state.last_counter == 6);
  assert(state.contacts[2].last == 2);
  same_payload(newer_result.payload, newer);

  // Duplicate sequence for the same contact is rejected.
  Payload duplicate = p;
  duplicate.seq = 2;
  duplicate.message_id = 10;
  auto duplicate_result =
      handle_message(make_message(key, 1, 7, duplicate), key, 1, state);
  assert(duplicate_result.reject == Reject::OutOfOrder);
  assert(duplicate_result.counter == 7);
  assert(state.last_counter == 6);
  assert(state.contacts[2].last == 2);

  // Older sequence for the same contact is rejected.
  Payload stale = p;
  stale.seq = 1;
  stale.message_id = 11;
  auto stale_result =
      handle_message(make_message(key, 1, 7, stale), key, 1, state);
  assert(stale_result.reject == Reject::OutOfOrder);
  assert(state.last_counter == 6);
  assert(state.contacts[2].last == 2);

  // Sequence is tracked independently per contact: contact 3 can start at 1
  // even though contact 2 is already at 2.
  Payload other_contact = p;
  other_contact.seq = 1;
  other_contact.contact_id = 3;
  other_contact.message_id = 12;
  auto other_result =
      handle_message(make_message(key, 1, 7, other_contact), key, 1, state);
  assert(other_result.reject == Reject::None);
  assert(state.last_counter == 7);
  assert(state.contacts[2].last == 2);
  assert(state.contacts[3].last == 1);
  same_payload(other_result.payload, other_contact);

  // Contact 2 can continue with its next sequence.
  Payload next = p;
  next.seq = 3;
  next.message_id = 13;
  auto next_result =
      handle_message(make_message(key, 1, 8, next), key, 1, state);
  assert(next_result.reject == Reject::None);
  assert(state.last_counter == 8);
  assert(state.contacts[2].last == 3);

  // Invalid telemetry does not block the message. The bad field is dropped
  // and the message is still accepted.
  Payload telemetry = p;
  telemetry.seq = 4;
  telemetry.message_id = 14;
  telemetry.flags = FLAG_BATT_VALID;
  telemetry.battery_pct = 101;
  auto telemetry_result =
      handle_message(make_message(key, 1, 9, telemetry), key, 1, state);
  assert(telemetry_result.reject == Reject::None);
  assert(telemetry_result.counter == 9);
  assert(state.last_counter == 9);
  assert(state.contacts[2].last == 4);
  assert(telemetry_result.payload.seq == 4);
  assert(telemetry_result.payload.contact_id == 2);
  assert(telemetry_result.payload.message_id == 14);
  assert((telemetry_result.payload.flags & FLAG_BATT_VALID) == 0);
  assert(telemetry_result.payload.battery_pct == 0);

  // Malformed hex is rejected and does not change state.
  assert(handle_message("zz", key, 1, state).reject == Reject::BadHex);
  assert(handle_message("abc", key, 1, state).reject == Reject::BadHex);
  assert(handle_message("00 11", key, 1, state).reject == Reject::BadHex);
  assert(state.last_counter == 9);

  // Empty and short hex are valid hex, but not valid sealed messages.
  assert(handle_message("", key, 1, state).reject == Reject::BadSeal);
  assert(handle_message("00", key, 1, state).reject == Reject::BadSeal);
  assert(state.last_counter == 9);

  // A tampered tag is rejected.
  auto raw = from_hex(message);
  assert(raw && raw->size() == SEALED_SIZE);
  (*raw)[HDR + PAYLOAD_SIZE] ^= 0x01;
  auto tampered = to_hex(raw->data(), raw->size());
  assert(handle_message(tampered, key, 1, state).reject == Reject::BadSeal);
  assert(state.last_counter == 9);

  // Wrong key and wrong device ID are rejected.
  Key wrong_key = key;
  wrong_key[0] ^= 0x01;
  auto wrong_key_message = make_message(wrong_key, 1, 10, p);
  assert(handle_message(wrong_key_message, key, 1, state).reject ==
         Reject::BadSeal);
  auto wrong_device_message = make_message(key, 2, 10, p);
  assert(handle_message(wrong_device_message, key, 1, state).reject ==
         Reject::BadSeal);
  assert(state.last_counter == 9);

  // A valid message still works after the rejected ones.
  Payload recovered = p;
  recovered.seq = 5;
  recovered.message_id = 15;
  auto recovered_result =
      handle_message(make_message(key, 1, 10, recovered), key, 1, state);
  assert(recovered_result.reject == Reject::None);
  assert(recovered_result.counter == 10);
  assert(state.last_counter == 10);
  assert(state.contacts[2].last == 5);

  std::puts("ok");
}

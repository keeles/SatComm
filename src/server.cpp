#include "server.hpp"
#include "crypto.hpp"
#include "hex.hpp"
#include "payload.hpp"
#include <string_view>

namespace sat {

bool accept_seq(ContactSeq &state, uint8_t seq) {
  if (!state.seen) {
    state.last = seq;
    state.seen = true;
    return true;
  }

  uint8_t delta = static_cast<uint8_t>(seq - state.last);
  if (delta == 0 || delta >= 128)
    return false;

  state.last = seq;
  return true;
}

Handled handle_message(std::string_view hex, const Key &key, uint8_t device_id,
                       ServerState &state) {
  auto decoded = from_hex(hex);
  if (!decoded) {
    return Handled{Reject::BadHex};
  }

  auto opened = open(key, device_id, decoded->data(), decoded->size());
  if (!opened) {
    return Handled{Reject::BadSeal};
  }

  uint32_t message_counter = opened->counter;
  uint32_t candidate_counter = state.last_counter;
  if (!accept_counter(candidate_counter, message_counter)) {
    return Handled{Reject::Replay, {}, message_counter};
  }

  auto payload = decode(opened->body.data(), opened->body.size());
  if (!payload) {
    return Handled{Reject::BadPayload};
  }

  ContactSeq candidate_seq = state.contacts[payload->contact_id];
  if (!accept_seq(candidate_seq, payload->seq)) {
    return Handled{Reject::OutOfOrder, {}, message_counter};
  }

  state.last_counter = candidate_counter;
  state.contacts[payload->contact_id] = candidate_seq;
  return Handled{Reject::None, *payload, message_counter};
}

} // namespace sat

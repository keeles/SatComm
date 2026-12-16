#include "server.hpp"
#include "crypto.hpp"
#include "hex.hpp"
#include "payload.hpp"
#include <string_view>

namespace sat {

Handled handle_message(std::string_view hex, const Key &key, uint8_t device_id,
                       uint32_t &last_seen, uint32_t config_version) {
  auto decoded = from_hex(hex);
  if (!decoded) {
    return Handled{Reject::BadHex};
  }

  auto opened = open(key, device_id, decoded->data(), decoded->size());
  if (!opened) {
    return Handled{Reject::BadSeal};
  }

  uint32_t message_counter = opened->counter;
  uint32_t candidate = last_seen;
  if (!accept_counter(candidate, message_counter)) {
    return Handled{Reject::Replay, {}, message_counter};
  }

  auto payload = decode(opened->body.data(), opened->body.size());
  if (!payload) {
    return Handled{Reject::BadPayload};
  }

  bool version_match = payload->config_version == config_version;

  last_seen = candidate;
  return Handled{Reject::None, *payload, message_counter, version_match};
}

} // namespace sat

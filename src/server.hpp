#pragma once
#include "crypto.hpp"
#include "payload.hpp"
#include <string_view>

namespace sat {

enum class Reject {
  None,
  BadHex,     // from_hex failed
  BadSeal,    // wrong length, wrong version, or failed authentication
  Replay,     // authentic, but counter <= last_seen
  BadPayload, // authentic, but decode() failed
};

struct Handled {
  Reject reject = Reject::None;
  Payload payload{};    // valid only when reject == None
  uint32_t counter = 0; // valid when reject is None or Replay
  bool version_matches; // check version, don't reject but warn caller
};

// Runs the full server-side pipeline for one webhook message.
// `last_seen` is updated only when the message is fully accepted.
// The caller loads it from storage beforehand and persists it afterwards.
Handled handle_message(std::string_view hex, const Key &key, uint8_t device_id,
                       uint32_t &last_seen);

} // namespace sat

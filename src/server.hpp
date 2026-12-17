#pragma once
#include "crypto.hpp"
#include "payload.hpp"
#include <array>
#include <cstdint>
#include <string_view>

namespace sat {

enum class Reject {
  None,
  BadHex,     // from_hex failed
  BadSeal,    // wrong length, wrong version, or failed authentication
  Replay,     // authentic, but counter <= last_counter
  OutOfOrder, // authentic, but seq is not newer for this contact
  BadPayload, // authentic, but decode() failed
};

struct Handled {
  Reject reject = Reject::None;
  Payload payload{};    // valid only when reject == None
  uint32_t counter = 0; // valid when reject is None, Replay, or OutOfOrder
};

// Per-contact sequence high-water mark. `seen` distinguishes "no message yet"
// from a legitimate sequence value of zero.
struct ContactSeq {
  uint8_t last = 0;
  bool seen = false;
};

// Server-side state for one sending device. The caller loads it from storage
// before handling a message and persists it afterwards.
struct ServerState {
  uint32_t last_counter = 0;
  std::array<ContactSeq, 256> contacts{};
};

// Wrap-aware 8-bit sequence check. Updates state only when seq is newer.
// Differences of 1..127 are newer; 128..255 and zero are stale/duplicate.
bool accept_seq(ContactSeq &state, uint8_t seq);

// Runs the full server-side pipeline for one webhook message.
// `state` is updated only when the message is fully accepted.
Handled handle_message(std::string_view hex, const Key &key, uint8_t device_id,
                       ServerState &state);

} // namespace sat

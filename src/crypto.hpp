#pragma once
#include <array>
#include <cstdint>
#include <optional>

namespace sat {

using Key = std::array<uint8_t, 32>;

static constexpr uint8_t SEAL_VERSION = 1;
static constexpr size_t HDR = 5; // ver + counter

constexpr size_t BODY_SIZE = 15; // encode() output minus CRC
constexpr size_t SEALED_SIZE =
    1 + 4 + BODY_SIZE + 16; // ver + counter + ct + tag = 36

// Monocypher uses XChaCha20-Poly1305: 24-byte nonce = device_id + counter,
// zero-padded.
std::array<uint8_t, SEALED_SIZE>
seal(const Key &key, uint8_t device_id, uint32_t counter,
     const std::array<uint8_t, BODY_SIZE> &body);

struct Opened {
  uint32_t counter;
  std::array<uint8_t, BODY_SIZE> body;
};

// nullopt on wrong length, wrong version, or failed authentication.
std::optional<Opened> open(const Key &key, uint8_t device_id,
                           const uint8_t *data, size_t len);

// Server-side replay guard: accept only counter > last_seen, then update it.
bool accept_counter(uint32_t &last_seen, uint32_t counter);

} // namespace sat

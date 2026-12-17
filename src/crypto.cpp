#include "crypto.hpp"
#include "../lib/monocypher.h"
#include <array>

namespace sat {
static void put_u32(uint8_t *out, uint32_t value) {
  out[0] = static_cast<uint8_t>(value >> 24);
  out[1] = static_cast<uint8_t>(value >> 16);
  out[2] = static_cast<uint8_t>(value >> 8);
  out[3] = static_cast<uint8_t>(value);
}

static uint32_t get_u32(const uint8_t *input) {
  uint32_t value = (uint32_t(input[0]) << 24) | (uint32_t(input[1]) << 16) |
                   (uint32_t(input[2]) << 8) | uint32_t(input[3]);
  return value;
}

static std::array<uint8_t, 24> make_nonce(uint8_t device_id, uint32_t counter) {
  std::array<uint8_t, 24> n{}; // zero-filled
  n[0] = device_id;
  put_u32(&n[1], counter);
  return n;
}

std::array<uint8_t, SEALED_SIZE>
seal(const Key &key, uint8_t device_id, uint32_t counter,
     const std::array<uint8_t, PAYLOAD_SIZE> &body) {
  std::array<uint8_t, SEALED_SIZE> out{};
  out[0] = SEAL_VERSION;
  put_u32(&out[1], counter);
  auto nonce = make_nonce(device_id, counter);

  crypto_aead_lock(&out[HDR],                // ciphertext goes here
                   &out[HDR + PAYLOAD_SIZE], // 16-byte tag goes here
                   key.data(), nonce.data(), out.data(),
                   HDR, // additional data = the header itself
                   body.data(), PAYLOAD_SIZE);

  return out;
}

std::optional<Opened> open(const Key &key, uint8_t device_id,
                           const uint8_t *data, size_t len) {
  if (len != SEALED_SIZE || data[0] != SEAL_VERSION)
    return std::nullopt;

  Opened res{};
  res.counter = get_u32(&data[1]);
  auto nonce = make_nonce(device_id, res.counter);

  if (crypto_aead_unlock(res.body.data(),
                         &data[HDR + PAYLOAD_SIZE], // tag
                         key.data(), nonce.data(), data, HDR, &data[HDR],
                         PAYLOAD_SIZE) != 0)
    return std::nullopt;

  return res;
}

// NOTE: Counter must start at 1 when device initialized
bool accept_counter(uint32_t &last_seen, uint32_t counter) {
  if (counter <= last_seen)
    return false;
  last_seen = counter;
  return true;
}
} // namespace sat

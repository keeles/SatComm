#include "../../hex/src/hex.hpp"
#include "../src/crypto.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <string>
using namespace sat;

int main() {
  Key key{};
  for (size_t i = 0; i < key.size(); i++)
    key[i] = static_cast<uint8_t>(i);
  std::array<uint8_t, BODY_SIZE> body{};
  for (size_t i = 0; i < BODY_SIZE; i++)
    body[i] = static_cast<uint8_t>(i + 1);

  // Round trip: open(seal(x)) == x
  auto sealed = seal(key, 0x42, 123456, body);
  auto opened = open(key, 0x42, sealed.data(), sealed.size());
  assert(opened && opened->counter == 123456 && opened->body == body);

  // Output size is exactly 36 bytes
  static_assert(SEALED_SIZE == 36, "sealed output must be 36 bytes");
  assert(sealed.size() == 36);

  // Flipping a bit in version, counter, ciphertext, or tag is rejected
  auto bad = sealed;
  bad[0] ^= 0x01; // version
  assert(!open(key, 0x42, bad.data(), bad.size()));

  bad = sealed;
  bad[1] ^= 0x01; // counter
  assert(!open(key, 0x42, bad.data(), bad.size()));

  bad = sealed;
  bad[HDR] ^= 0x01; // ciphertext
  assert(!open(key, 0x42, bad.data(), bad.size()));

  bad = sealed;
  bad[HDR + BODY_SIZE] ^= 0x01; // tag
  assert(!open(key, 0x42, bad.data(), bad.size()));

  // Truncated (35) and extended (37) inputs are rejected
  assert(!open(key, 0x42, sealed.data(), 35));
  std::array<uint8_t, SEALED_SIZE + 1> extended{};
  for (size_t i = 0; i < SEALED_SIZE; i++)
    extended[i] = sealed[i];
  assert(!open(key, 0x42, extended.data(), 37));

  // Wrong key is rejected
  Key wrong_key = key;
  wrong_key[0] ^= 0x01;
  assert(!open(wrong_key, 0x42, sealed.data(), sealed.size()));

  // Wrong device ID is rejected (device ID is part of the nonce)
  assert(!open(key, 0x43, sealed.data(), sealed.size()));

  // Same body with different counters produces different ciphertext
  auto sealed1 = seal(key, 0x42, 1, body);
  auto sealed2 = seal(key, 0x42, 2, body);
  assert(sealed1 != sealed2);
  std::array<uint8_t, BODY_SIZE> ct1{}, ct2{};
  for (size_t i = 0; i < BODY_SIZE; i++) {
    ct1[i] = sealed1[HDR + i];
    ct2[i] = sealed2[HDR + i];
  }
  assert(ct1 != ct2);

  // Known answer: fixed key, device ID, counter, and body -> fixed hex
  const std::string known =
      "010001e240d34e4bc7b3fac845ed93e42f3ffc44e74ec9423e1218e08833539803"
      "d43e18";
  assert(to_hex(sealed.data(), sealed.size()) == known);

  // Replay guard: accepts 5, rejects 5 again, rejects 4, accepts 6
  uint32_t last_seen = 0;
  assert(accept_counter(last_seen, 5));
  assert(!accept_counter(last_seen, 5));
  assert(!accept_counter(last_seen, 4));
  assert(accept_counter(last_seen, 6));
  assert(last_seen == 6);

  // Hex pipeline: to_hex(seal(...)) -> from_hex -> open
  auto hex = to_hex(sealed.data(), sealed.size());
  auto decoded = from_hex(hex);
  assert(decoded.size() == SEALED_SIZE);
  auto opened_hex = open(key, 0x42, decoded.data(), decoded.size());
  assert(opened_hex && opened_hex->counter == 123456 &&
         opened_hex->body == body);

  std::puts("ok");
}

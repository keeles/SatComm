#include "../src/crypto.hpp"
#include <cassert>
#include <cstdio>
using namespace sat;

int main() {
  const Key key{};
  std::array<uint8_t, BODY_SIZE> body{};
  for (size_t i = 0; i < BODY_SIZE; i++)
    body[i] = static_cast<uint8_t>(i + 1);

  // Seal and open round trip
  auto sealed = seal(key, 0x42, 123456, body);
  assert(sealed[0] == SEAL_VERSION);
  auto opened = open(key, 0x42, sealed.data(), sealed.size());
  assert(opened && opened->counter == 123456 && opened->body == body);

  // Wrong key / device id / version / length are rejected
  Key wrong_key{};
  wrong_key[0] = 1;
  assert(!open(wrong_key, 0x42, sealed.data(), sealed.size()));
  assert(!open(key, 0x43, sealed.data(), sealed.size()));
  assert(!open(key, 0x42, sealed.data(), sealed.size() - 1));

  auto bad = sealed;
  bad[0] ^= 0x01; // corrupt version
  assert(!open(key, 0x42, bad.data(), bad.size()));

  // Tampering with header counter, ciphertext, or tag is rejected
  bad = sealed;
  bad[4] ^= 0x01;
  assert(!open(key, 0x42, bad.data(), bad.size()));

  bad = sealed;
  bad[HDR] ^= 0x01;
  assert(!open(key, 0x42, bad.data(), bad.size()));

  bad = sealed;
  bad[HDR + BODY_SIZE] ^= 0x01;
  assert(!open(key, 0x42, bad.data(), bad.size()));

  // Replay guard accepts only strictly increasing counters
  uint32_t last_seen = 0;
  assert(!accept_counter(last_seen, 0));
  assert(accept_counter(last_seen, 5));
  assert(!accept_counter(last_seen, 5));
  assert(!accept_counter(last_seen, 4));
  assert(accept_counter(last_seen, 6));
  assert(last_seen == 6);

  std::puts("ok");
}

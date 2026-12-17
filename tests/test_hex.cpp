#include "../src/hex.hpp"
#include <cassert>
#include <cctype>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

using namespace sat;

static std::vector<uint8_t> random_bytes(std::mt19937 &rng, size_t len) {
  std::vector<uint8_t> v(len);
  for (auto &b : v)
    b = static_cast<uint8_t>(rng() & 0xff);
  return v;
}

int main() {
  // to_hex emits lowercase hex.
  const std::vector<uint8_t> known{0x00, 0x0f, 0xa5, 0xff};
  assert(to_hex(known.data(), known.size()) == "000fa5ff");

  auto r = from_hex("00ff");

  assert(r);
  assert(r->size() == 2);  // -> accesses the vector inside the optional
  assert((*r)[0] == 0x00); // * gives the vector itself, then index it
  assert((*r)[1] == 0xff);

  // Or compare the whole vector at once:
  assert(*r == (std::vector<uint8_t>{0x00, 0xff}));

  // Uppercase should decode to the same bytes:
  auto u = from_hex("00FF");
  assert(u && *u == *r);

  // odd length, invalid hex should fail
  assert(!from_hex("abc"));
  assert(!from_hex("zz"));
  assert(!from_hex("og"));
  assert(!from_hex(" 00"));
  assert(!from_hex("00\n"));

  // empty value
  auto e = from_hex("");
  assert(e->empty());
  assert(e->size() == 0);

  // fixed seed, so a failure is reproducible
  std::mt19937 rng(12345);

  // 1. Random round trips, lowercase and uppercase
  for (int i = 0; i < 1000; ++i) {
    auto bytes = random_bytes(rng, rng() % 65); // 0..64 bytes
    std::string hex = to_hex(bytes.data(), bytes.size());
    assert(hex.size() == bytes.size() * 2);

    auto back = from_hex(hex);
    assert(back && *back == bytes);

    std::string upper = hex;
    for (char &c : upper)
      c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    auto back_up = from_hex(upper);
    assert(back_up && *back_up == bytes);
  }

  // 2. Corrupt one character of a valid string: must be rejected
  const std::string bad_chars = "gGzZxX -_:.\n\t\r+";
  for (int i = 0; i < 1000; ++i) {
    auto bytes = random_bytes(rng, 1 + rng() % 32);
    std::string hex = to_hex(bytes.data(), bytes.size());
    hex[rng() % hex.size()] = bad_chars[rng() % bad_chars.size()];
    assert(!from_hex(hex));
  }

  // 3. Odd lengths: one char too many or too few
  for (int i = 0; i < 200; ++i) {
    auto bytes = random_bytes(rng, 1 + rng() % 32);
    std::string hex = to_hex(bytes.data(), bytes.size());
    assert(!from_hex(hex + "a"));
    assert(!from_hex(hex.substr(0, hex.size() - 1)));
  }

  // 4. Every byte value survives a round trip
  std::vector<uint8_t> all(256);
  for (int i = 0; i < 256; ++i)
    all[i] = static_cast<uint8_t>(i);
  std::string all_hex = to_hex(all.data(), all.size());
  assert(all_hex.size() == 512);
  auto all_back = from_hex(all_hex);
  assert(all_back && *all_back == all);

  // 5. Exhaustive: for every pair of characters, accepted iff both are hex
  // digits
  for (int a = 0; a < 256; ++a)
    for (int b = 0; b < 256; ++b) {
      std::string s{static_cast<char>(a), static_cast<char>(b)};
      bool expect = std::isxdigit(a) && std::isxdigit(b);
      assert(from_hex(s).has_value() == expect);
    }

  std::puts("ok");
}

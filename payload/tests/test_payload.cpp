#include "../src/payload.hpp"
#include <cassert>
#include <cstdio>
using namespace sat;

int main() {
  // CRC-8 (poly 0x07, init 0) check value for "123456789" is 0xF4
  const char *s = "123456789";
  assert(crc8(reinterpret_cast<const uint8_t *>(s), 9) == 0xF4);

  Payload p;
  p.config_version = 3;
  p.seq = 42;
  p.contact_id = 2;
  p.message_id = 7;
  p.flags = 0x03;
  p.lat_e7 = 495000000;
  p.lon_e7 = -1232000000;
  p.battery_pct = 87;

  auto bytes = encode(p);
  std::printf("%s\n", to_hex(bytes.data(), bytes.size()).c_str());

  auto d = decode(bytes.data(), bytes.size());
  assert(d && d->seq == 42 && d->lon_e7 == -1232000000);

  auto bad = bytes;
  bad[6] ^= 0x01; // corrupt one byte
  assert(!decode(bad.data(), bad.size()));
  assert(!decode(bytes.data(), bytes.size() - 1)); // wrong length

  std::puts("ok");
}

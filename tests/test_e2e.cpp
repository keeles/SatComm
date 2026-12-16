#include "../src/crypto.hpp"
#include "../src/hex.hpp"
#include "../src/payload.hpp"
#include <cassert>
#include <cstdio>
using namespace sat;

int main() {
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
  auto bytes_hex = to_hex(bytes.data(), PAYLOAD_SIZE);

  Key key{};
  for (size_t i = 0; i < key.size(); i++)
    key[i] = static_cast<uint8_t>(i);

  uint8_t dev_id = 1;
  uint32_t counter = 1;

  auto encrypted = seal(key, dev_id, counter, bytes);
  auto enc_hex = to_hex(encrypted.data(), SEALED_SIZE);

  auto enc_unhexed = from_hex(enc_hex);
  auto decrypted = open(key, dev_id, enc_unhexed->data(), SEALED_SIZE);
  // assert decrypted exists
  assert(decrypted);

  auto decrypt_hex = to_hex(decrypted->body.data(), PAYLOAD_SIZE);

  // assert initial bytes is equal to decrypted
  assert(bytes_hex == decrypt_hex);

  // assert enc not equal to initial or decrypted
  assert(enc_hex != decrypt_hex);
  assert(bytes_hex != enc_hex);

  auto r = decode(decrypted->body.data(), PAYLOAD_SIZE);
  assert(r);

  // data is eqaul
  assert(p.config_version == r->config_version);
  assert(p.seq == r->seq);
  assert(p.contact_id == r->contact_id);
  assert(p.message_id == r->message_id);
  assert(p.flags == r->flags);
  assert(p.lat_e7 == r->lat_e7);
  assert(p.lon_e7 == r->lon_e7);
  assert(p.battery_pct == r->battery_pct);

  // TODO: test with new server.hpp function, test bad path or corrupted data

  std::puts("ok");
}

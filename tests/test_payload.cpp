#include "../src/hex.hpp"
#include "../src/payload.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <optional>
using namespace sat;

static void same_payload(const Payload &a, const Payload &b) {
  assert(a.seq == b.seq);
  assert(a.contact_id == b.contact_id);
  assert(a.message_id == b.message_id);
  assert(a.flags == b.flags);
  assert(a.lat_e7 == b.lat_e7);
  assert(a.lon_e7 == b.lon_e7);
  assert(a.battery_pct == b.battery_pct);
}

static std::optional<Payload> decode_payload(const Payload &p) {
  auto bytes = encode(p);
  return decode(bytes.data(), bytes.size());
}

int main() {
  // Exact wire layout: fields must appear in this order with no padding.
  Payload p;
  p.seq = 0x01;
  p.contact_id = 0x02;
  p.message_id = 0x03;
  p.flags = FLAG_POS_VALID | FLAG_BATT_VALID;
  p.lat_e7 = 0x11223344;
  p.lon_e7 = 0x55667788;
  p.battery_pct = 100;

  static_assert(PAYLOAD_SIZE == 13, "payload must be 13 bytes");
  auto bytes = encode(p);
  assert(bytes.size() == 13);
  assert(to_hex(bytes.data(), bytes.size()) == "01020303112233445566778864");

  auto d = decode(bytes.data(), bytes.size());
  assert(d);
  same_payload(*d, p);

  // Default payload is all zero bytes.
  auto zeros = encode(Payload{});
  assert(to_hex(zeros.data(), zeros.size()) ==
         "00000000000000000000000000");
  auto zero_decoded = decode(zeros.data(), zeros.size());
  assert(zero_decoded);
  same_payload(*zero_decoded, Payload{});

  // Unknown flag bits are masked. With both validity bits clear, telemetry
  // is not copied into the decoded payload.
  Payload unknown;
  unknown.seq = 9;
  unknown.contact_id = 8;
  unknown.message_id = 7;
  unknown.flags = 0xfc;
  unknown.lat_e7 = INT32_MIN;
  unknown.lon_e7 = INT32_MAX;
  unknown.battery_pct = 255;

  auto unknown_decoded = decode_payload(unknown);
  assert(unknown_decoded);
  assert(unknown_decoded->seq == 9);
  assert(unknown_decoded->contact_id == 8);
  assert(unknown_decoded->message_id == 7);
  assert(unknown_decoded->flags == 0);
  assert(unknown_decoded->lat_e7 == 0);
  assert(unknown_decoded->lon_e7 == 0);
  assert(unknown_decoded->battery_pct == 0);

  // Negative values are encoded as two's complement big-endian.
  Payload negative;
  negative.lat_e7 = -2;
  negative.lon_e7 = -1;
  auto negative_bytes = encode(negative);
  assert(to_hex(&negative_bytes[4], 8) == "fffffffeffffffff");

  // Wrong lengths are rejected.
  assert(!decode(bytes.data(), 0));
  assert(!decode(bytes.data(), bytes.size() - 1));

  std::array<uint8_t, PAYLOAD_SIZE + 1> extended{};
  for (size_t i = 0; i < PAYLOAD_SIZE; i++)
    extended[i] = bytes[i];
  assert(!decode(extended.data(), extended.size()));

  // A body with no valid telemetry still decodes.
  std::array<uint8_t, PAYLOAD_SIZE> arbitrary{};
  arbitrary.fill(0xaa);
  arbitrary[3] = 0;
  assert(decode(arbitrary.data(), arbitrary.size()));

  // Invalid latitude is dropped, but the message still goes through.
  Payload bad_position;
  bad_position.seq = 10;
  bad_position.contact_id = 2;
  bad_position.message_id = 3;
  bad_position.flags = FLAG_POS_VALID;
  bad_position.lat_e7 = 900000001;
  bad_position.lon_e7 = 0;

  auto bad_lat = decode_payload(bad_position);
  assert(bad_lat);
  assert(bad_lat->seq == 10);
  assert(bad_lat->contact_id == 2);
  assert(bad_lat->message_id == 3);
  assert((bad_lat->flags & FLAG_POS_VALID) == 0);
  assert(bad_lat->lat_e7 == 0);
  assert(bad_lat->lon_e7 == 0);

  // Invalid longitude is also dropped.
  bad_position.lat_e7 = 0;
  bad_position.lon_e7 = 1800000001;

  auto bad_lon = decode_payload(bad_position);
  assert(bad_lon);
  assert((bad_lon->flags & FLAG_POS_VALID) == 0);
  assert(bad_lon->lat_e7 == 0);
  assert(bad_lon->lon_e7 == 0);

  // Invalid battery is dropped, but contact/message still decode.
  Payload bad_battery;
  bad_battery.seq = 11;
  bad_battery.contact_id = 4;
  bad_battery.message_id = 5;
  bad_battery.flags = FLAG_BATT_VALID;
  bad_battery.battery_pct = 101;

  auto bad_batt = decode_payload(bad_battery);
  assert(bad_batt);
  assert(bad_batt->seq == 11);
  assert(bad_batt->contact_id == 4);
  assert(bad_batt->message_id == 5);
  assert((bad_batt->flags & FLAG_BATT_VALID) == 0);
  assert(bad_batt->battery_pct == 0);

  // Valid position boundaries are preserved.
  Payload position;
  position.flags = FLAG_POS_VALID;
  position.lat_e7 = 900000000;
  position.lon_e7 = -1800000000;

  auto position_decoded = decode_payload(position);
  assert(position_decoded);
  assert((position_decoded->flags & FLAG_POS_VALID) != 0);
  assert(position_decoded->lat_e7 == 900000000);
  assert(position_decoded->lon_e7 == -1800000000);

  // Battery 0 and 100 are valid.
  Payload battery;
  battery.flags = FLAG_BATT_VALID;
  battery.battery_pct = 0;
  auto zero_battery = decode_payload(battery);
  assert(zero_battery);
  assert((zero_battery->flags & FLAG_BATT_VALID) != 0);
  assert(zero_battery->battery_pct == 0);

  battery.battery_pct = 100;
  auto full_battery = decode_payload(battery);
  assert(full_battery);
  assert((full_battery->flags & FLAG_BATT_VALID) != 0);
  assert(full_battery->battery_pct == 100);

  std::puts("ok");
}

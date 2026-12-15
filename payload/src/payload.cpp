#include "payload.hpp"
#include <array>
#include <cstdint>
#include <optional>

namespace sat {
static void put_i32(uint8_t *out, int32_t value) {
  uint32_t u = static_cast<uint32_t>(value);
  out[0] = static_cast<uint8_t>(u >> 24);
  out[1] = static_cast<uint8_t>(u >> 16);
  out[2] = static_cast<uint8_t>(u >> 8);
  out[3] = static_cast<uint8_t>(u);
}

static int32_t get_i32(const uint8_t *input) {
  uint32_t u = (uint32_t(input[0]) << 24) | (uint32_t(input[1]) << 16) |
               (uint32_t(input[2]) << 8) | uint32_t(input[3]);
  return static_cast<int32_t>(u);
}

uint8_t crc8(const uint8_t *data, size_t len) {
  uint8_t crc = 0;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i]; // mix the next byte (XOR existing remainder with new byte)
    for (int b = 0; b < 8; b++) {
      // if leading bit is 1, XOR with crc8 polynomial and continue shifting
      crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x07)
                         : static_cast<uint8_t>(crc << 1);
    }
  }

  return crc;
}

std::array<uint8_t, PAYLOAD_SIZE> encode(const Payload &p) {
  std::array<uint8_t, PAYLOAD_SIZE> b{};
  b[0] = p.version;
  b[1] = p.config_version;
  b[2] = p.seq;
  b[3] = p.contact_id;
  b[4] = p.message_id;
  b[5] = p.flags;
  put_i32(&b[6], p.lat_e7);
  put_i32(&b[10], p.lon_e7);
  b[14] = p.battery_pct;
  b[15] = crc8(b.data(), PAYLOAD_SIZE - 1);
  return b;
}

std::optional<Payload> decode(const uint8_t *data, size_t len) {
  if ((len != PAYLOAD_SIZE) || (crc8(data, PAYLOAD_SIZE - 1) != data[15]) ||
      (data[0] != PROTOCOL_VERSION))
    return std::nullopt;

  Payload p;
  p.version = data[0];
  p.config_version = data[1];
  p.seq = data[2];
  p.contact_id = data[3];
  p.message_id = data[4];
  p.flags = data[5];
  p.lat_e7 = get_i32(&data[6]);
  p.lon_e7 = get_i32(&data[10]);
  p.battery_pct = data[14];

  return p;
}

std::string to_hex(const uint8_t *data, size_t len) {
  static const char *digits = "0123456789abcdef";
  std::string s;
  s.reserve(len * 2);
  for (size_t i = 0; i < len; i++) {
    s += digits[data[i] >> 4];
    s += digits[data[i] & 0x0f];
  }
  return s;
}
} // namespace sat

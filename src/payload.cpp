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

std::array<uint8_t, PAYLOAD_SIZE> encode(const Payload &p) {
  std::array<uint8_t, PAYLOAD_SIZE> b{};
  b[0] = p.seq;
  b[1] = p.contact_id;
  b[2] = p.message_id;
  b[3] = p.flags;
  put_i32(&b[4], p.lat_e7);
  put_i32(&b[8], p.lon_e7);
  b[12] = p.battery_pct;
  return b;
}

std::optional<Payload> decode(const uint8_t *data, size_t len) {
  if (len != PAYLOAD_SIZE)
    return std::nullopt; // layout mismatch: can't trust any field

  Payload p;
  p.seq = data[0];
  p.contact_id = data[1];
  p.message_id = data[2];
  p.flags = data[3] & FLAGS_KNOWN; // ignore unknown bits

  if (p.flags & FLAG_POS_VALID) {
    int32_t lat = get_i32(&data[4]);
    int32_t lon = get_i32(&data[8]);
    bool ok = lat >= -900000000 && lat <= 900000000 && lon >= -1800000000 &&
              lon <= 1800000000;
    if (ok) {
      p.lat_e7 = lat;
      p.lon_e7 = lon;
    } else {
      p.flags &= ~FLAG_POS_VALID;
    } // drop position, keep message
  }

  if (p.flags & FLAG_BATT_VALID) {
    if (data[12] <= 100)
      p.battery_pct = data[12];
    else
      p.flags &= ~FLAG_BATT_VALID;
  }

  return p;
}

} // namespace sat

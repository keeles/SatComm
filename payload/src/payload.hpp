#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace sat {

constexpr uint8_t PROTOCOL_VERSION = 1;
constexpr size_t PAYLOAD_SIZE = 16;

struct Payload {
  uint8_t version = PROTOCOL_VERSION;
  uint8_t config_version = 0;
  uint8_t seq = 0;
  uint8_t contact_id = 0;
  uint8_t message_id = 0;
  uint8_t flags = 0;
  int32_t lat_e7 = 0;
  int32_t lon_e7 = 0;
  uint8_t battery_pct = 0;
};

uint8_t crc8(const uint8_t *data, size_t len);
std::array<uint8_t, PAYLOAD_SIZE> encode(const Payload &p);
std::optional<Payload> decode(const uint8_t *data, size_t len);
std::string to_hex(const uint8_t *data, size_t len);

} // namespace sat

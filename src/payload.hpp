#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace sat {

constexpr size_t PAYLOAD_SIZE = 13;

constexpr uint8_t FLAG_POS_VALID = 1 << 0;
constexpr uint8_t FLAG_BATT_VALID = 1 << 1;
constexpr uint8_t FLAGS_KNOWN = FLAG_POS_VALID | FLAG_BATT_VALID;

struct Payload {
  /*
   * Sequence counts logical messages from one sender. The receiver tracks it
   * per contact and drops messages that arrive after a newer sequence.
   * Compare with wrap-aware logic, not a plain <=.
   */
  uint8_t seq = 0;
  // Match the ID to preset contacts on reciever
  uint8_t contact_id = 0;
  // Match the ID to preset messages on reciever
  uint8_t message_id = 0;
  /*
   * 8 bits to transfer metadata about GNSS info
   * bit 0 (0x01): position valid. If it's 0, ignore lat_e7 and lon_e7
   * bit 1 (0x02): battery valid. If it's 0, ignore battery_pct.
   * Other bits are currently ignored.
   */
  uint8_t flags = 0;
  // latitude
  int32_t lat_e7 = 0;
  // longitude
  int32_t lon_e7 = 0;
  // device battery
  uint8_t battery_pct = 0;
};

std::array<uint8_t, PAYLOAD_SIZE> encode(const Payload &p);
/*
 * Decode should only nullopt if payload size is incorrect.
 * As long as contact_id and message_id are present the data
 * should be given to the reciever to forward along.
 * Lat, Lon, battery are simply nice to haves
 */
std::optional<Payload> decode(const uint8_t *data, size_t len);

} // namespace sat

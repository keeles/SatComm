#pragma once
#include <vector>

namespace sat {

std::string to_hex(const uint8_t *data, size_t len);
std::optional<std::vector<uint8_t>> from_hex(std::string_view hex);

} // namespace sat

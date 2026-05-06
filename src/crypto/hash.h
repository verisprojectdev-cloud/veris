#pragma once
#include <array>
#include <cstdint>
#include <string>

using Hash256 = std::array<uint8_t, 32>;

Hash256 sha256(const uint8_t* data, size_t len);
Hash256 sha256d(const uint8_t* data, size_t len);
std::string toHex(const Hash256& hash);
#include "hash.h"
#include <openssl/sha.h>
#include <sstream>
#include <iomanip>

Hash256 sha256(const uint8_t* data, size_t len) {
    Hash256 result;
    SHA256(data, len, result.data());
    return result;
}

Hash256 sha256d(const uint8_t* data, size_t len) {
    Hash256 first = sha256(data, len);
    return sha256(first.data(), first.size());
}

std::string toHex(const Hash256& hash) {
    std::ostringstream oss;
    for (int i = 0; i < 32; i++) {
        oss << std::hex
            << std::setw(2)
            << std::setfill('0')
            << (int)hash[i];
    }
    return oss.str();
}
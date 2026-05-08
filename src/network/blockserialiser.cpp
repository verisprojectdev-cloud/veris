#include "blockserialiser.h"
#include "core/transaction.h"
#include "core/block.h"
#include <cstring>
#include <stdexcept>
#include <iostream>

namespace veris {
namespace net {

// ── serialise() ───────────────────────────────────────────────────────────
std::string BlockSerialiser::serialise(const MinedBlock& block) {
    std::string out;
    out.reserve(116 + 256); // header + hash + typical coinbase

    // 4 bytes: height (little-endian)
    uint32_t h = block.height;
    out.push_back(char(h        & 0xFF));
    out.push_back(char((h >> 8) & 0xFF));
    out.push_back(char((h >>16) & 0xFF));
    out.push_back(char((h >>24) & 0xFF));

    // 80 bytes: BlockHeader (raw packed struct — safe because pragma pack(1))
    const char* hdr = reinterpret_cast<const char*>(&block.header);
    out.append(hdr, sizeof(BlockHeader));

    // 32 bytes: Hash256
    out.append(reinterpret_cast<const char*>(block.hash.data()), 32);

    // Variable: coinbase transaction
    std::vector<uint8_t> txBytes = serialiseTx(block.coinbase);
    out.append(reinterpret_cast<const char*>(txBytes.data()), txBytes.size());

    return out;
}

// ── deserialise() ─────────────────────────────────────────────────────────
MinedBlock BlockSerialiser::deserialise(const std::string& raw) {
    constexpr size_t MIN_SIZE = 4 + 80 + 32 + 5; // +5 for smallest possible tx
    if (raw.size() < MIN_SIZE)
        throw std::runtime_error("BlockSerialiser: data too short ("
                                 + std::to_string(raw.size()) + " bytes)");

    const uint8_t* p = reinterpret_cast<const uint8_t*>(raw.data());
    size_t off = 0;

    MinedBlock block;

    // 4 bytes: height
    block.height = uint32_t(p[0])
                 | uint32_t(p[1]) <<  8
                 | uint32_t(p[2]) << 16
                 | uint32_t(p[3]) << 24;
    off += 4;

    // 80 bytes: BlockHeader
    std::memcpy(&block.header, p + off, sizeof(BlockHeader));
    off += 80;

    // 32 bytes: Hash256
    std::memcpy(block.hash.data(), p + off, 32);
    off += 32;

    // Remaining bytes: coinbase transaction
    size_t remaining = raw.size() - off;
    if (remaining == 0)
        throw std::runtime_error("BlockSerialiser: missing coinbase");

    size_t txBytesRead = 0;
    block.coinbase = deserialiseTx(p + off, remaining, txBytesRead);

    return block;
}

// ── verifyPoW() ───────────────────────────────────────────────────────────
// Recompute the double-SHA256 of the header and compare to stored hash.
// This is the core security check — never skip it on received blocks.
bool BlockSerialiser::verifyPoW(const MinedBlock& block) {
    Hash256 computed = hashBlockHeader(block.header);
    if (computed != block.hash) {
        std::cerr << "[BlockSerialiser] PoW FAIL — hash mismatch\n";
        return false;
    }
    return true;
}

} // namespace net
} // namespace veris
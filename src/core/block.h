// Veris Network (VRS)
// block.h — The 80-byte Block Header
// Every block in Veris history starts with this structure

#pragma once
#include <cstdint>
#include <array>
#include <string>
#include "crypto/hash.h"

// The 80-byte block header — identical layout to what we locked in protocol
#pragma pack(push, 1)
struct BlockHeader {
    uint32_t version;          // 4 bytes — protocol rulebook version
    uint8_t  prev_hash[32];    // 32 bytes — SHA-256d of parent block
    uint8_t  merkle_root[32];  // 32 bytes — SHA-256d of transaction tree
    uint32_t timestamp;        // 4 bytes  — Unix epoch seconds
    uint32_t bits;             // 4 bytes  — compact difficulty target
    uint32_t nonce;            // 4 bytes  — miner search counter
};
#pragma pack(pop)

static_assert(sizeof(BlockHeader) == 80, "BlockHeader must be exactly 80 bytes");

// Compute the SHA-256d hash of a block header
Hash256 hashBlockHeader(const BlockHeader& header);

// Print a block header to the terminal (for inspection)
void printBlockHeader(const BlockHeader& header);
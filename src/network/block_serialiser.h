#pragma once

#include "core/blockchain.h"   // MinedBlock
#include <string>
#include <stdexcept>

namespace veris {
namespace net {

// ── Wire format for a MinedBlock ──────────────────────────────────────────
//  [4  bytes] height          (little-endian uint32)
//  [80 bytes] BlockHeader     (raw packed struct — matches consensus exactly)
//  [32 bytes] Hash256         (block hash)
//  [N  bytes] coinbase tx     (serialiseTx() format)
//
// Total: 116 + sizeof(coinbase) bytes per block
// This is what travels over the P2P BLOCK message payload.

struct BlockSerialiser {

    // Encode a MinedBlock into a byte string for transmission
    static std::string  serialise(const MinedBlock& block);

    // Decode a received byte string back into a MinedBlock
    // Throws std::runtime_error on malformed data
    static MinedBlock   deserialise(const std::string& data);

    // Verify PoW: recompute the hash and compare — always call before addBlockFromNetwork()
    static bool         verifyPoW(const MinedBlock& block);
};

} // namespace net
} // namespace veris
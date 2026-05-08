// Veris Network (VRS)
// blockchain.cpp — Integrated chain + UTXO node

#include "blockchain.h"
#include <iostream>
#include <iomanip>
#include <cstring>

static const uint32_t GENESIS_TS   = 1746403200;
static const uint32_t GENESIS_BITS = 0x1e0ffff0;
static const char* GENESIS_MSG  = "Finance should be transparent, not mysterious.";

// ── Internal helper for PoW validation ────────────────────────
static bool meetsTarget(const Hash256& hash, uint32_t bits) {
    uint8_t  exp      = static_cast<uint8_t>(bits >> 24);
    uint32_t mantissa = bits & 0x007FFFFF;
    uint8_t target[32] = {};
    int offset = 32 - exp;
    if (offset >= 0 && offset + 2 < 32) {
        target[offset] = (mantissa >> 16) & 0xFF;
        target[offset+1] = (mantissa >> 8) & 0xFF;
        target[offset+2] = mantissa & 0xFF;
    }
    for (int i = 0; i < 32; i++) {
        if (hash[i] < target[i]) return true;
        if (hash[i] > target[i]) return false;
    }
    return true;
}

MinedBlock Blockchain::buildNext(const std::string& miner_addr, uint32_t timestamp) {
    uint32_t height = (uint32_t)blocks_.size();
    Transaction cb = makeCoinbase(height, miner_addr);

    BlockHeader header;
    header.version   = 1;
    header.timestamp = timestamp;
    header.bits      = GENESIS_BITS;
    header.nonce     = 0;

    if (blocks_.empty()) memset(header.prev_hash, 0x00, 32);
    else memcpy(header.prev_hash, blocks_.back().hash.data(), 32);

    Hash256 cb_txid = cb.txid();
    memcpy(header.merkle_root, cb_txid.data(), 32);

    std::cout << "\n── Mining Block " << height << " ──\n";
    mineBlock(header);

    MinedBlock mb;
    mb.height   = height;
    mb.header   = header;
    mb.hash     = hashBlockHeader(header);
    mb.coinbase = cb;

    utxos_.add(cb);
    return mb;
}

Blockchain::Blockchain(const std::string& miner_address) {
    std::cout << "Initialising Veris Node...\n";
    blocks_.push_back(buildNext(miner_address, GENESIS_TS));
}

void Blockchain::addBlock(const std::string& miner_address) {
    uint32_t next_ts = blocks_.back().header.timestamp + 60;
    blocks_.push_back(buildNext(miner_address, next_ts));
}

bool Blockchain::addBlockFromNetwork(const MinedBlock& block) {
    if (block.height != static_cast<uint32_t>(blocks_.size())) return false;
    
    if (!blocks_.empty()) {
        if (memcmp(block.header.prev_hash, blocks_.back().hash.data(), 32) != 0) return false;
    }

    Hash256 computed = hashBlockHeader(block.header);
    if (computed != block.hash) return false;

    if (!meetsTarget(block.hash, block.header.bits)) return false;

    blocks_.push_back(block);
    utxos_.add(block.coinbase);
    std::cout << "[Blockchain] ✅ Network block accepted | height=" << block.height << "\n";
    return true;
}

bool Blockchain::isValid() const {
    for (size_t i = 0; i < blocks_.size(); i++) {
        const MinedBlock& mb = blocks_[i];
        if (hashBlockHeader(mb.header) != mb.hash) return false;
        if (i > 0 && memcmp(mb.header.prev_hash, blocks_[i-1].hash.data(), 32) != 0) return false;
    }
    return true;
}

void Blockchain::printChain() const {
    for (const auto& mb : blocks_) {
        std::cout << "Block " << mb.height << " | Hash: " << toHex(mb.hash) << "\n";
    }
}
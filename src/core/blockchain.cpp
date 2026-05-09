// Veris Network (VRS)
// blockchain.cpp — Integrated chain + UTXO node + Persistence

#include "blockchain.h"
#include <iostream>
#include <iomanip>
#include <cstring>  // FIX: Provides std::memcpy
#include <fstream>  // Required for loadChain and saveChain

static const uint32_t GENESIS_TS   = 1746403200;
static const uint32_t GENESIS_BITS = 0x1e0ffff0;
static const char* GENESIS_MSG  = "Finance should be transparent, not mysterious.";

// ── Chain file magic header ────────────────────────────────────────────────
static constexpr char CHAIN_MAGIC[12] = "VERISCHAIN1";

// ── Internal helper for PoW validation ────────────────────────
static bool meetsTarget(const Hash256& hash, uint32_t bits) {
    uint8_t  exp      = static_cast<uint8_t>(bits >> 24);
    uint32_t mantissa = bits & 0x007FFFFF;
    uint8_t target[32] = {};
    int offset = 32 - exp;
    
    if (offset >= 0 && offset + 2 < 32) {
        target[offset]   = (mantissa >> 16) & 0xFF;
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

    if (blocks_.empty()) {
        std::memset(header.prev_hash, 0x00, 32);
    } else {
        std::memcpy(header.prev_hash, blocks_.back().hash.data(), 32);
    }

    Hash256 cb_txid = cb.txid();
    std::memcpy(header.merkle_root, cb_txid.data(), 32);

    std::cout << "\n── Mining Block " << height << " ──\n";
    mineBlock(header);

    MinedBlock mb;
    mb.height   = height;
    mb.header   = header;
    mb.hash     = hashBlockHeader(header);
    mb.coinbase = cb;

    utxos_.add(cb); // Update local UTXO state
    return mb;
}

Blockchain::Blockchain(const std::string& miner_address) {
    std::cout << "Initialising Veris Node...\n";
    
    // Attempt to resume from local file before creating genesis
    if (!loadChain("chain.dat")) {
        std::cout << "[Blockchain] Generating new Genesis block...\n";
        blocks_.push_back(buildNext(miner_address, GENESIS_TS));
        saveChain("chain.dat"); // Lock in genesis
    }
}

void Blockchain::addBlock(const std::string& miner_address) {
    uint32_t next_ts = blocks_.back().header.timestamp + 60;
    blocks_.push_back(buildNext(miner_address, next_ts));
    
    saveChain("chain.dat"); // Persistence: Save every time we mine
}

bool Blockchain::addBlockFromNetwork(const MinedBlock& block) {
    if (block.height != static_cast<uint32_t>(blocks_.size())) return false;
    
    if (!blocks_.empty()) {
        if (std::memcmp(block.header.prev_hash, blocks_.back().hash.data(), 32) != 0) return false;
    }

    Hash256 computed = hashBlockHeader(block.header);
    if (computed != block.hash) return false;

    if (!meetsTarget(block.hash, block.header.bits)) return false;

    blocks_.push_back(block);
    utxos_.add(block.coinbase); // Validated block adds new spendable coins
    
    std::cout << "[Blockchain] ✅ Network block accepted | height=" << block.height << "\n";
    
    saveChain("chain.dat"); // Persistence: Save network-received blocks
    return true;
}

bool Blockchain::isValid() const {
    for (size_t i = 0; i < blocks_.size(); i++) {
        const MinedBlock& mb = blocks_[i];
        if (hashBlockHeader(mb.header) != mb.hash) return false;
        if (i > 0 && std::memcmp(mb.header.prev_hash, blocks_[i-1].hash.data(), 32) != 0) return false;
    }
    return true;
}

void Blockchain::printChain() const {
    for (const auto& mb : blocks_) {
        std::cout << "Block " << mb.height << " | Hash: " << toHex(mb.hash) << "\n";
    }
}

// ── saveChain() ────────────────────────────────────────────────────────────
bool Blockchain::saveChain(const std::string& path) const {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) {
        std::cerr << "[ChainStore] ❌  Cannot write: " << path << "\n";
        return false;
    }

    f.write(CHAIN_MAGIC, sizeof(CHAIN_MAGIC));

    uint32_t count = static_cast<uint32_t>(blocks_.size());
    f.write(reinterpret_cast<const char*>(&count), 4);

    for (const MinedBlock& b : blocks_) {
        f.write(reinterpret_cast<const char*>(&b.height),        4);
        f.write(reinterpret_cast<const char*>(&b.header),        sizeof(BlockHeader));
        f.write(reinterpret_cast<const char*>(b.hash.data()),    32);

        auto txBytes = serialiseTx(b.coinbase);
        uint32_t txLen = static_cast<uint32_t>(txBytes.size());
        f.write(reinterpret_cast<const char*>(&txLen),            4);
        f.write(reinterpret_cast<const char*>(txBytes.data()),    txLen);
    }
    return f.good();
}

// ── loadChain() ────────────────────────────────────────────────────────────
bool Blockchain::loadChain(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;  

    char magic[12];
    f.read(magic, sizeof(magic));
    if (std::memcmp(magic, CHAIN_MAGIC, sizeof(CHAIN_MAGIC)) != 0) {
        std::cerr << "[ChainStore] ❌  Invalid chain file format\n";
        return false;
    }

    uint32_t count;
    f.read(reinterpret_cast<char*>(&count), 4);

    blocks_.clear();
    blocks_.reserve(count);

    for (uint32_t i = 0; i < count; ++i) {
        MinedBlock b;
        f.read(reinterpret_cast<char*>(&b.height),     4);
        f.read(reinterpret_cast<char*>(&b.header),     sizeof(BlockHeader));
        f.read(reinterpret_cast<char*>(b.hash.data()), 32);

        uint32_t txLen;
        f.read(reinterpret_cast<char*>(&txLen), 4);

        std::vector<uint8_t> txBytes(txLen);
        f.read(reinterpret_cast<char*>(txBytes.data()), txLen);

        if (!f) {
            std::cerr << "[ChainStore] ❌  Block " << i << " corrupt\n";
            blocks_.clear();
            return false;
        }

        size_t bytesRead = 0;
        b.coinbase = deserialiseTx(txBytes.data(), txLen, bytesRead);
        
        // CRITICAL: Rebuild the UTXO set from the saved coinbase transactions
        utxos_.add(b.coinbase);
        
        blocks_.push_back(std::move(b));
    }

    std::cout << "[ChainStore] ✅  Loaded " << blocks_.size()
              << " blocks from " << path << "\n";
    return true;
}

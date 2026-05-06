// Veris Network (VRS)
// blockchain.cpp — Chain construction and validation

#include "blockchain.h"
#include <iostream>
#include <iomanip>
#include <cstring>

// ── Genesis constants ─────────────────────────────────────────
static const char* GENESIS_MSG =
    "Finance should be transparent, not mysterious.";
static const uint32_t GENESIS_TIMESTAMP = 1746403200; // 5 May 2026
static const uint32_t GENESIS_BITS      = 0x1e0ffff0;

// ── Build and mine the next block ────────────────────────────
MinedBlock Blockchain::buildNext(const std::string& data,
                                 uint32_t timestamp) {
    BlockHeader header;
    header.version   = 1;
    header.timestamp = timestamp;
    header.bits      = GENESIS_BITS;
    header.nonce     = 0;

    // prev_hash = hash of last block (all zeros for genesis)
    if (blocks_.empty()) {
        memset(header.prev_hash, 0x00, 32);
    } else {
        const Hash256& tip_hash = blocks_.back().hash;
        memcpy(header.prev_hash, tip_hash.data(), 32);
    }

    // merkle_root = SHA-256d of this block's data
    Hash256 data_hash = sha256d(
        reinterpret_cast<const uint8_t*>(data.c_str()),
        data.size()
    );
    memcpy(header.merkle_root, data_hash.data(), 32);

    // Mine it
    uint32_t height = (uint32_t)blocks_.size();
    std::cout << "\n── Mining Block " << height
              << " ──────────────────────────\n";
    std::cout << "Data      : " << data << "\n";

    uint32_t winning_nonce = mineBlock(header);
    header.nonce = winning_nonce;

    // Record the confirmed hash
    MinedBlock mb;
    mb.height = height;
    mb.header = header;
    mb.hash   = hashBlockHeader(header);

    return mb;
}

// ── Constructor: mine genesis block ──────────────────────────
Blockchain::Blockchain() {
    std::cout << "Initialising Veris Blockchain...\n";
    blocks_.push_back(buildNext(GENESIS_MSG, GENESIS_TIMESTAMP));
    std::cout << "Genesis block confirmed.\n";
}

// ── Add next block ────────────────────────────────────────────
void Blockchain::addBlock(const std::string& data) {
    // Each block is 60 seconds after the previous
    uint32_t next_ts = blocks_.back().header.timestamp + 60;
    blocks_.push_back(buildNext(data, next_ts));
}

// ── Validate chain integrity ──────────────────────────────────
bool Blockchain::isValid() const {
    for (size_t i = 0; i < blocks_.size(); i++) {
        const MinedBlock& mb = blocks_[i];

        // 1. Recompute hash and verify it matches stored hash
        Hash256 recomputed = hashBlockHeader(mb.header);
        if (recomputed != mb.hash) {
            std::cout << "✗ Block " << i
                      << ": hash mismatch — CHAIN CORRUPTED\n";
            return false;
        }

        // 2. Verify hash meets difficulty target
        uint8_t target[32];
        bitsToTarget(mb.header.bits, target);
        if (!meetsTarget(mb.hash, target)) {
            std::cout << "✗ Block " << i
                      << ": does not meet target — INVALID PoW\n";
            return false;
        }

        // 3. Verify prev_hash linkage (skip for genesis)
        if (i > 0) {
            const Hash256& expected_prev = blocks_[i - 1].hash;
            if (memcmp(mb.header.prev_hash,
                       expected_prev.data(), 32) != 0) {
                std::cout << "✗ Block " << i
                          << ": broken chain link — TAMPERED\n";
                return false;
            }
        }
    }
    return true;
}

// ── Print chain summary ───────────────────────────────────────
void Blockchain::printChain() const {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║         VERIS BLOCKCHAIN SUMMARY             ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n";
    std::cout << "Blocks : " << blocks_.size() << "\n\n";

    for (const MinedBlock& mb : blocks_) {
        std::cout << "┌── Block " << mb.height << " ";
        if (mb.height == 0) std::cout << "(Genesis)";
        std::cout << "\n";
        std::cout << "│ Hash  : " << toHex(mb.hash)      << "\n";
        std::cout << "│ Nonce : " << mb.header.nonce     << "\n";
        std::cout << "│ Time  : " << mb.header.timestamp << "\n";
        std::cout << "│ Prev  : ";
        for (int i = 0; i < 32; i++)
            std::cout << std::hex << std::setw(2)
                      << std::setfill('0')
                      << (int)mb.header.prev_hash[i];
        std::cout << std::dec << "\n└──\n\n";
    }
}
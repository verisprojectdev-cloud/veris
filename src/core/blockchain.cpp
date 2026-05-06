// Veris Network (VRS)
// blockchain.cpp — Integrated chain + UTXO node

#include "blockchain.h"
#include <iostream>
#include <iomanip>
#include <cstring>

static const uint32_t GENESIS_TS   = 1746403200;
static const uint32_t GENESIS_BITS = 0x1e0ffff0;
static const char*    GENESIS_MSG  =
    "Finance should be transparent, not mysterious.";

MinedBlock Blockchain::buildNext(const std::string& miner_addr,
                                 uint32_t timestamp) {
    uint32_t height = (uint32_t)blocks_.size();

    // ── 1. Build coinbase transaction ──────────────────────
    Transaction cb = makeCoinbase(height, miner_addr);

    // ── 2. Build block header ──────────────────────────────
    BlockHeader header;
    header.version   = 1;
    header.timestamp = timestamp;
    header.bits      = GENESIS_BITS;
    header.nonce     = 0;

    // prev_hash: all zeros for genesis, tip hash otherwise
    if (blocks_.empty())
        memset(header.prev_hash, 0x00, 32);
    else {
        const Hash256& tip = blocks_.back().hash;
        memcpy(header.prev_hash, tip.data(), 32);
    }

    // merkle_root = coinbase TXID
    // (real Veris uses full Merkle tree — Phase 7)
    Hash256 cb_txid = cb.txid();
    memcpy(header.merkle_root, cb_txid.data(), 32);

    // ── 3. Mine ────────────────────────────────────────────
    std::cout << "\n── Mining Block " << height
              << " ─────────────────────────────\n";
    std::cout << "Miner     : " << miner_addr          << "\n";
    std::cout << "Reward    : "
              << (cb.outputs[0].value / 100000000.0)
              << " VRS\n";
    std::cout << "Coinbase  : " << toHex(cb_txid)      << "\n";

    mineBlock(header);

    // ── 4. Record the confirmed block ─────────────────────
    MinedBlock mb;
    mb.height   = height;
    mb.header   = header;
    mb.hash     = hashBlockHeader(header);
    mb.coinbase = cb;

    // ── 5. Update UTXO set ─────────────────────────────────
    utxos_.add(cb);

    std::cout << "Supply now: "
              << (utxos_.totalSupply() / 100000000.0)
              << " VRS in " << utxos_.size()
              << " unspent outputs\n";

    return mb;
}

Blockchain::Blockchain(const std::string& miner_address) {
    std::cout << "Initialising Veris Node...\n";
    std::cout << "Genesis message: " << GENESIS_MSG << "\n";
    blocks_.push_back(buildNext(miner_address, GENESIS_TS));
    std::cout << "Genesis block confirmed.\n";
}

void Blockchain::addBlock(const std::string& miner_address) {
    uint32_t next_ts = blocks_.back().header.timestamp + 60;
    blocks_.push_back(buildNext(miner_address, next_ts));
}

bool Blockchain::isValid() const {
    std::cout << "\nValidating chain...\n";
    int64_t expected_supply = 0;

    for (size_t i = 0; i < blocks_.size(); i++) {
        const MinedBlock& mb = blocks_[i];

        // Check 1: hash recomputes correctly
        Hash256 recomputed = hashBlockHeader(mb.header);
        if (recomputed != mb.hash) {
            std::cout << "✗ Block " << i << ": hash mismatch\n";
            return false;
        }

        // Check 2: PoW target met
        uint8_t target[32];
        bitsToTarget(mb.header.bits, target);
        if (!meetsTarget(mb.hash, target)) {
            std::cout << "✗ Block " << i << ": PoW invalid\n";
            return false;
        }

        // Check 3: chain linkage
        if (i > 0) {
            const Hash256& prev = blocks_[i-1].hash;
            if (memcmp(mb.header.prev_hash, prev.data(), 32) != 0) {
                std::cout << "✗ Block " << i << ": broken link\n";
                return false;
            }
        }

        // Check 4: coinbase output correct
        if (mb.coinbase.outputs.empty()) {
            std::cout << "✗ Block " << i << ": no coinbase output\n";
            return false;
        }

        expected_supply += mb.coinbase.outputs[0].value;
        std::cout << "✓ Block " << i << " — hash valid"
                  << " — link valid — PoW valid\n";
    }

    // Check 5: supply matches UTXO set
    if (utxos_.totalSupply() != expected_supply) {
        std::cout << "✗ Supply mismatch — possible inflation bug\n";
        return false;
    }
    std::cout << "✓ Supply verified: "
              << (expected_supply / 100000000.0)
              << " VRS\n";
    return true;
}

void Blockchain::printChain() const {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║      VERIS BLOCKCHAIN — INTEGRATED NODE      ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n";
    std::cout << "Blocks : " << blocks_.size() << "\n";
    std::cout << "Supply : " << (totalSupply()/100000000.0)
              << " VRS\n\n";

    for (const MinedBlock& mb : blocks_) {
        std::cout << "┌── Block " << mb.height;
        if (mb.height == 0) std::cout << " (Genesis)";
        std::cout << "\n";

        std::cout << "│ Block Hash : "
                  << toHex(mb.hash) << "\n";
        std::cout << "│ Nonce      : "
                  << mb.header.nonce << "\n";
        std::cout << "│ Timestamp  : "
                  << mb.header.timestamp << "\n";

        std::cout << "│ Prev Hash  : ";
        for (int i = 0; i < 32; i++)
            std::cout << std::hex << std::setw(2)
                      << std::setfill('0')
                      << (int)mb.header.prev_hash[i];
        std::cout << std::dec << "\n";

        std::cout << "│ Coinbase   : "
                  << toHex(mb.coinbase.txid()) << "\n";
        std::cout << "│ Reward     : "
                  << (mb.coinbase.outputs[0].value/100000000.0)
                  << " VRS → "
                  << mb.coinbase.outputs[0].script_pubkey
                  << "\n";
        std::cout << "└──\n\n";
    }
}
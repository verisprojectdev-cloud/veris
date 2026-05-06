// Veris Network (VRS)
// main.cpp — Genesis Block Construction
// Phase 3 Step 2: The first real Veris block header

#include <iostream>
#include <cstring>
#include <ctime>
#include "crypto/hash.h"
#include "core/block.h"

int main() {

    // ── Step 1: Compute the genesis message hash ──────────────
    const char* msg =
        "Finance should be transparent, not mysterious.";

    Hash256 genesis_msg_hash = sha256d(
        reinterpret_cast<const uint8_t*>(msg), 46
    );

    std::cout << "Genesis Message Hash:\n"
              << toHex(genesis_msg_hash) << "\n";

    // ── Step 2: Build Block Zero ──────────────────────────────
    BlockHeader genesis;

    // Version 1 — protocol rules v1
    genesis.version = 1;

    // prev_hash = all zeros (no parent — this IS the parent)
    memset(genesis.prev_hash, 0x00, 32);

    // merkle_root = genesis message hash
    // (Block Zero has one transaction: the coinbase)
    memcpy(genesis.merkle_root,
           genesis_msg_hash.data(), 32);

    // Timestamp: 5 May 2026 — the day Veris was born
    genesis.timestamp = 1746403200;

    // Bits: genesis difficulty target (very easy for first block)
    // 0x1e0ffff0 = standard easy difficulty used by many chains at launch
    genesis.bits = 0x1e0ffff0;

    // Nonce starts at 0 — miner will increment this
    genesis.nonce = 0;

    // ── Step 3: Print the genesis block header ────────────────
    printBlockHeader(genesis);

    // ── Step 4: Show static_assert passed ────────────────────
    std::cout << "Protocol check: BlockHeader = "
              << sizeof(BlockHeader) << " bytes ";
    std::cout << "(must be 80) ";
    std::cout << (sizeof(BlockHeader) == 80 ? "✓ PASS" : "✗ FAIL");
    std::cout << "\n\n";

    std::cout << "Block Zero is constructed.\n";
    std::cout << "Veris is alive.\n\n";

    return 0;
}
// Veris Network (VRS)
// main.cpp — Phase 3 Step 3: Mine Block Zero

#include <iostream>
#include <cstring>
#include "crypto/hash.h"
#include "core/block.h"
#include "core/miner.h"

int main() {

    // ── Genesis message hash ──────────────────────────────
    const char* msg =
        "Finance should be transparent, not mysterious.";

    Hash256 genesis_msg_hash = sha256d(
        reinterpret_cast<const uint8_t*>(msg), 46
    );

    std::cout << "===========================================\n";
    std::cout << "  VERIS NETWORK (VRS) — Block Zero Miner  \n";
    std::cout << "===========================================\n\n";
    std::cout << "Genesis Msg Hash:\n"
              << toHex(genesis_msg_hash) << "\n\n";

    // ── Build Block Zero header ───────────────────────────
    BlockHeader genesis;
    genesis.version   = 1;
    memset(genesis.prev_hash,    0x00, 32); // no parent
    memcpy(genesis.merkle_root,
           genesis_msg_hash.data(), 32);
    genesis.timestamp = 1746403200; // 5 May 2026
    genesis.bits      = 0x1e0ffff0; // genesis difficulty
    genesis.nonce     = 0;

    // ── Print the unconfirmed header ──────────────────────
    printBlockHeader(genesis);

    // ── Mine it ──────────────────────────────────────────
    mineBlock(genesis);

    std::cout << "Veris genesis block is mined.\n";
    std::cout << "The chain has begun.\n\n";

    return 0;
}
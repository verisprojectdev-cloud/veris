// Veris Network (VRS)
// main.cpp — Phase 6: Tamper Detection
// Four attacks. Four automatic catches. Zero human referees.

#include <iostream>
#include <cstring>
#include "crypto/hash.h"
#include "core/blockchain.h"

// Print attack header
void attack(int n, const std::string& desc) {
    std::cout << "\n══════════════════════════════════════════\n";
    std::cout << "  ATTACK " << n << ": " << desc << "\n";
    std::cout << "══════════════════════════════════════════\n";
}

// Print result
void result(bool caught) {
    if (caught)
        std::cout << "→ Result : ✓ ATTACK CAUGHT — chain rejected\n";
    else
        std::cout << "→ Result : ✗ ATTACK SLIPPED THROUGH — BUG!\n";
}

int main() {
    std::cout << "==========================================\n";
    std::cout << "  VERIS NETWORK — Phase 6: Tamper Test   \n";
    std::cout << "==========================================\n";

    // ── Build a clean honest chain first ─────────────────
    std::cout << "\nBuilding honest 3-block chain...\n";
    Blockchain chain("VERIS_FOUNDER");
    chain.addBlock("MINER_NIGERIA_2");
    chain.addBlock("MINER_ABUJA_3");

    std::cout << "\nHonest chain validation:\n";
    bool honest = chain.isValid();
    std::cout << (honest ? "✓ Honest chain VALID — baseline confirmed\n"
                         : "✗ Honest chain failed — abort\n");
    if (!honest) return 1;

    // ══════════════════════════════════════════════════════
    // ATTACK 1: Corrupt the stored block hash directly
    // A dishonest node swaps out Block 1's hash for a fake
    // ══════════════════════════════════════════════════════
    attack(1, "Corrupt Block 1 stored hash");
    std::cout << "→ Action  : Replacing Block 1 hash with all-zeros\n";

    Hash256 real_hash = chain.blockAt(1).hash;  // save original
    chain.blockAt(1).hash.fill(0x00);           // corrupt it

    std::cout << "→ Checking: Does hash recompute to stored value?\n";
    bool caught1 = !chain.isValid();
    result(caught1);

    chain.blockAt(1).hash = real_hash;          // restore for next test

    // ══════════════════════════════════════════════════════
    // ATTACK 2: Break the chain link
    // Attacker rewrites Block 0 but forgets to update Block 1
    // ══════════════════════════════════════════════════════
    attack(2, "Break chain linkage between Block 0 and Block 1");
    std::cout << "→ Action  : Corrupting Block 1's prev_hash\n";

    uint8_t real_prev[32];
    memcpy(real_prev, chain.blockAt(1).header.prev_hash, 32);
    memset(chain.blockAt(1).header.prev_hash, 0xAB, 32); // corrupt

    std::cout << "→ Checking: Does Block 1 prev_hash match Block 0 hash?\n";
    bool caught2 = !chain.isValid();
    result(caught2);

    memcpy(chain.blockAt(1).header.prev_hash, real_prev, 32); // restore

    // ══════════════════════════════════════════════════════
    // ATTACK 3: Inflate the block reward — print extra VRS
    // Miner edits their coinbase to pay themselves 1,000 VRS
    // ══════════════════════════════════════════════════════
    attack(3, "Inflate Block 2 coinbase reward (20 VRS → 1,000 VRS)");
    std::cout << "→ Action  : Changing Block 2 reward to 1,000 VRS\n";

    int64_t real_reward = chain.blockAt(2).coinbase.outputs[0].value;
    chain.blockAt(2).coinbase.outputs[0].value = 1000LL * COIN; // cheat!

    std::cout << "→ Checking: Does total supply match UTXO set?\n";
    bool caught3 = !chain.isValid();
    result(caught3);

    chain.blockAt(2).coinbase.outputs[0].value = real_reward;   // restore

    // ══════════════════════════════════════════════════════
    // ATTACK 4: Submit block with invalid Proof of Work
    // Attacker changes nonce so hash no longer meets target,
    // then updates stored hash to match — but PoW check fails
    // ══════════════════════════════════════════════════════
    attack(4, "Invalid Proof of Work — fake nonce submission");
    std::cout << "→ Action  : Setting Block 1 nonce to 0, updating stored hash\n";

    uint32_t real_nonce  = chain.blockAt(1).header.nonce;
    Hash256  real_hash1  = chain.blockAt(1).hash;

    chain.blockAt(1).header.nonce = 0;                          // bad nonce
    chain.blockAt(1).hash = hashBlockHeader(               // recalculate hash
                                chain.blockAt(1).header);       // (won't meet target)

    std::cout << "→ Checking: Does block hash meet difficulty target?\n";
    bool caught4 = !chain.isValid();
    result(caught4);

    chain.blockAt(1).header.nonce = real_nonce;                 // restore
    chain.blockAt(1).hash         = real_hash1;

    // ══════════════════════════════════════════════════════
    // FINAL: Confirm honest chain still valid after all attacks
    // ══════════════════════════════════════════════════════
    std::cout << "\n══════════════════════════════════════════\n";
    std::cout << "  FINAL: Honest chain after all attacks\n";
    std::cout << "══════════════════════════════════════════\n";
    bool final_valid = chain.isValid();

    std::cout << "\n==========================================\n";
    std::cout << "TAMPER DETECTION RESULTS\n";
    std::cout << "─────────────────────────────────────────\n";
    std::cout << "Attack 1 — Corrupt hash      : "
              << (caught1 ? "✓ CAUGHT" : "✗ MISSED") << "\n";
    std::cout << "Attack 2 — Break chain link  : "
              << (caught2 ? "✓ CAUGHT" : "✗ MISSED") << "\n";
    std::cout << "Attack 3 — Inflate supply    : "
              << (caught3 ? "✓ CAUGHT" : "✗ MISSED") << "\n";
    std::cout << "Attack 4 — Fake PoW          : "
              << (caught4 ? "✓ CAUGHT" : "✗ MISSED") << "\n";
    std::cout << "Honest chain intact          : "
              << (final_valid ? "✓ YES" : "✗ NO") << "\n";
    std::cout << "─────────────────────────────────────────\n";

    bool all_caught = caught1 && caught2 && caught3 && caught4 && final_valid;
    if (all_caught) {
        std::cout << "✓ ALL ATTACKS CAUGHT\n";
        std::cout << "✓ CODE IS LAW — PROTOCOL ENFORCES TRUTH\n";
    } else {
        std::cout << "✗ VULNERABILITY DETECTED — REVIEW REQUIRED\n";
    }
    std::cout << "==========================================\n\n";
    std::cout << "Phase 6 complete.\n\n";

    return all_caught ? 0 : 1;
}
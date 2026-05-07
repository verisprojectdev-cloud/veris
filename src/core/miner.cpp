// Veris Network (VRS)
// miner.cpp — PoW mining + Difficulty Adjustment Algorithm

#include "miner.h"
#include <cstring>
#include <iostream>
#include <iomanip>
#include <chrono>
#include <cmath>

// ── Compact bits ↔ target ─────────────────────────────────────
void bitsToTarget(uint32_t bits, uint8_t target[32]) {
    memset(target, 0, 32);
    uint8_t  exp  = (bits >> 24) & 0xFF;
    uint32_t coef = bits & 0x007FFFFF;
    int pos = (int)exp - 3;
    if (pos >= 0 && pos < 32) {
        if (32-pos-1 >= 0) target[32-pos-1] =  coef        & 0xFF;
        if (32-pos-2 >= 0) target[32-pos-2] = (coef >>  8) & 0xFF;
        if (32-pos-3 >= 0) target[32-pos-3] = (coef >> 16) & 0xFF;
    }
}

bool meetsTarget(const Hash256& hash, const uint8_t target[32]) {
    for (int i = 0; i < 32; i++) {
        if (hash[i] < target[i]) return true;
        if (hash[i] > target[i]) return false;
    }
    return false;
}

// ── Miner ─────────────────────────────────────────────────────
uint32_t mineBlock(BlockHeader& header) {
    uint8_t target[32];
    bitsToTarget(header.bits, target);

    std::cout << "Target    : ";
    for (int i = 0; i < 32; i++)
        std::cout << std::hex << std::setw(2)
                  << std::setfill('0') << (int)target[i];
    std::cout << std::dec << "\n\n";
    std::cout << "Mining Veris Block Zero...\n";
    std::cout << "─────────────────────────────────────────\n";

    auto   t0    = std::chrono::steady_clock::now();
    uint32_t nonce = 0;

    while (true) {
        header.nonce   = nonce;
        Hash256 hash   = hashBlockHeader(header);

        if (meetsTarget(hash, target)) {
            auto   t1   = std::chrono::steady_clock::now();
            double secs = std::chrono::duration<double>(t1-t0).count();

            std::cout << "\n✓ BLOCK MINED — VERIS IS RUNNING\n";
            std::cout << "─────────────────────────────────────────\n";
            std::cout << "Nonce     : " << nonce << "\n";
            std::cout << "Hash      : " << toHex(hash) << "\n";
            std::cout << "Time      : " << secs << " seconds\n";
            if (secs > 0)
                std::cout << "Hashrate  : "
                          << (uint64_t)(nonce/secs)
                          << " hashes/sec\n";
            std::cout << "─────────────────────────────────────────\n\n";
            return nonce;
        }

        nonce++;
        if (nonce % 500000 == 0)
            std::cout << "Tried " << nonce << " nonces...\r" << std::flush;
        if (nonce == 0) {
            std::cout << "Nonce space exhausted.\n";
            return 0;
        }
    }
}

// ── DAA: recalibrate compact bits ────────────────────────────
uint32_t recalibrateBits(uint32_t old_bits,
                          int64_t actual_window_seconds) {
    // Step 1: Calculate raw ratio
    double ratio = (double)actual_window_seconds
                 / (double)EXPECTED_WINDOW;

    // Step 2: Apply Nigerian Grid clamp
    if (ratio < CLAMP_MIN) ratio = CLAMP_MIN;
    if (ratio > CLAMP_MAX) ratio = CLAMP_MAX;

    // Step 3: Decode compact bits
    uint32_t exp   = (old_bits >> 24) & 0xFF;
    double   coeff = (double)(old_bits & 0x007FFFFF);

    // Step 4: Multiply coefficient by ratio
    // (larger ratio = larger target = easier mining)
    coeff *= ratio;

    // Step 5: Normalise — keep coeff in 23-bit range
    while (coeff > 0x7FFFFF && exp < 0xFF) {
        coeff /= 256.0;
        exp++;
    }
    while (coeff < 0x008000 && exp > 3) {
        coeff *= 256.0;
        exp--;
    }

    return (exp << 24) | ((uint32_t)coeff & 0x7FFFFF);
}

// ── Difficulty relative to genesis ───────────────────────────
double getDifficulty(uint32_t bits) {
    static const uint32_t GENESIS = 0x1e0ffff0;
    double g_exp   = (GENESIS >> 24) & 0xFF;
    double g_coeff = GENESIS & 0x7FFFFF;
    double b_exp   = (bits   >> 24) & 0xFF;
    double b_coeff =  bits   & 0x7FFFFF;

    // difficulty ∝ 1/target
    // target_ratio = (b_coeff / g_coeff) × 256^(b_exp - g_exp)
    double target_ratio = (b_coeff / g_coeff)
                        * pow(256.0, b_exp - g_exp);
    return 1.0 / target_ratio; // relative difficulty
}

// ── Print DAA window report ───────────────────────────────────
void printDAA(const std::string& scenario,
              uint32_t old_bits,
              int64_t  actual_seconds,
              uint32_t new_bits) {
    double ratio       = (double)actual_seconds / (double)EXPECTED_WINDOW;
    double clamped     = (ratio < CLAMP_MIN) ? CLAMP_MIN
                       : (ratio > CLAMP_MAX) ? CLAMP_MAX : ratio;
    double old_diff    = getDifficulty(old_bits);
    double new_diff    = getDifficulty(new_bits);
    double diff_change = (new_diff / old_diff - 1.0) * 100.0;
    int64_t new_block_time = (int64_t)(TARGET_SECONDS / clamped * ratio
                                       / ratio * clamped);

    std::cout << "\n┌── " << scenario << "\n";
    std::cout << "│ Window       : "
              << DAA_WINDOW << " blocks\n";
    std::cout << "│ Expected     : "
              << EXPECTED_WINDOW << "s ("
              << (EXPECTED_WINDOW/3600.0) << " hours)\n";
    std::cout << "│ Actual       : "
              << actual_seconds << "s ("
              << (actual_seconds/3600.0) << " hours)\n";
    std::cout << "│ Raw ratio    : " << ratio << "x\n";
    std::cout << "│ Clamped ratio: " << clamped << "x";
    if (ratio != clamped)
        std::cout << "  ← CLAMP ENGAGED";
    std::cout << "\n";
    std::cout << "│ Old bits     : 0x" << std::hex
              << old_bits << std::dec << "\n";
    std::cout << "│ New bits     : 0x" << std::hex
              << new_bits << std::dec << "\n";
    std::cout << "│ Old diff     : " << old_diff << "x\n";
    std::cout << "│ New diff     : " << new_diff << "x\n";
    std::cout << "│ Diff change  : "
              << std::showpos << diff_change
              << std::noshowpos << "%\n";
    std::cout << "│ Est block/s  : ~"
              << (int64_t)(TARGET_SECONDS * clamped)
              << "s → corrects to ~" << TARGET_SECONDS
              << "s next window\n";
    std::cout << "└──\n";
}
// Veris Network (VRS)
// miner.cpp — Proof of Work implementation

#include "miner.h"
#include <cstring>
#include <iostream>
#include <iomanip>
#include <chrono>

// Decode compact bits into a 32-byte big-endian target
void bitsToTarget(uint32_t bits, uint8_t target[32]) {
    memset(target, 0, 32);
    uint8_t  exp  = (bits >> 24) & 0xFF;
    uint32_t coef = bits & 0x007FFFFF;

    // Place coefficient bytes starting at position (32 - exp)
    int pos = (int)exp - 3;
    if (pos >= 0 && pos < 32) {
        if (32 - pos - 1 >= 0) target[32 - pos - 1] = coef & 0xFF;
        if (32 - pos - 2 >= 0) target[32 - pos - 2] = (coef >> 8) & 0xFF;
        if (32 - pos - 3 >= 0) target[32 - pos - 3] = (coef >> 16) & 0xFF;
    }
}

// Compare hash < target byte by byte (big-endian)
bool meetsTarget(const Hash256& hash, const uint8_t target[32]) {
    for (int i = 0; i < 32; i++) {
        if (hash[i] < target[i]) return true;
        if (hash[i] > target[i]) return false;
    }
    return false;
}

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

    auto t_start = std::chrono::steady_clock::now();
    uint32_t nonce = 0;

    while (true) {
        header.nonce = nonce;
        Hash256 hash = hashBlockHeader(header);

        if (meetsTarget(hash, target)) {
            auto t_end = std::chrono::steady_clock::now();
            double secs = std::chrono::duration<double>
                          (t_end - t_start).count();

            std::cout << "\n";
            std::cout << "✓ BLOCK MINED — VERIS IS RUNNING\n";
            std::cout << "─────────────────────────────────────────\n";
            std::cout << "Nonce     : " << nonce << "\n";
            std::cout << "Hash      : " << toHex(hash) << "\n";
            std::cout << "Time      : " << secs << " seconds\n";
            if (secs > 0)
                std::cout << "Hashrate  : "
                          << (uint64_t)(nonce / secs)
                          << " hashes/sec\n";
            std::cout << "─────────────────────────────────────────\n\n";
            return nonce;
        }

        nonce++;

        // Progress report every 500,000 attempts
        if (nonce % 500000 == 0) {
            std::cout << "Tried " << nonce
                      << " nonces...\r" << std::flush;
        }

        // Nonce exhausted — should not happen at this difficulty
        if (nonce == 0) {
            std::cout << "Nonce space exhausted.\n";
            return 0;
        }
    }
}
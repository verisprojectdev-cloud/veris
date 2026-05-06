// Veris Network (VRS)
// main.cpp — Phase 5: Integrated Chain + UTXO Node

#include <iostream>
#include "crypto/hash.h"
#include "core/blockchain.h"

int main() {
    std::cout << "==========================================\n";
    std::cout << "  VERIS NETWORK (VRS)                    \n";
    std::cout << "  Integrated PoW Node — Phase 5          \n";
    std::cout << "==========================================\n\n";

    const std::string FOUNDER = "VERIS_FOUNDER";
    const std::string MINER_B = "MINER_NIGERIA_2";
    const std::string MINER_C = "MINER_ABUJA_3";

    // Genesis block mines automatically in constructor
    Blockchain chain(FOUNDER);

    // Block 1 — different miner
    chain.addBlock(MINER_B);

    // Block 2 — another miner
    chain.addBlock(MINER_C);

    // Print the full integrated chain
    chain.printChain();

    // Full validation: PoW + linkage + supply
    bool ok = chain.isValid();

    std::cout << "\n==========================================\n";
    if (ok) {
        std::cout << "✓ CHAIN VALID\n";
        std::cout << "✓ UTXO SUPPLY VERIFIED\n";
        std::cout << "✓ ALL " << chain.height()
                  << " BLOCKS CONFIRMED\n";
        std::cout << "✓ TOTAL SUPPLY: "
                  << (chain.totalSupply() / 100000000.0)
                  << " VRS\n";
    } else {
        std::cout << "✗ VALIDATION FAILED\n";
    }
    std::cout << "==========================================\n\n";
    std::cout << "Veris integrated node: OPERATIONAL\n";
    std::cout << "Phase 5 complete.\n\n";

    return 0;
}
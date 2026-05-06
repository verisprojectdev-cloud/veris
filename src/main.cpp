// Veris Network (VRS)
// main.cpp — Phase 3 Step 4: Build the chain

#include <iostream>
#include "crypto/hash.h"
#include "core/blockchain.h"

int main() {

    std::cout << "==========================================\n";
    std::cout << "  VERIS NETWORK (VRS) — Local Blockchain \n";
    std::cout << "==========================================\n";

    // Build the chain — genesis block mines automatically
    Blockchain chain;

    // Mine Block 1
    chain.addBlock("Veris Block 1 — Nigerian financial freedom");

    // Mine Block 2
    chain.addBlock("Veris Block 2 — Code is law, not the user");

    // Print the full chain
    chain.printChain();

    // Validate every block and every link
    std::cout << "Running chain validation...\n\n";
    bool valid = chain.isValid();

    if (valid) {
        std::cout << "✓ CHAIN VALID — " << chain.height()
                  << " blocks — all links confirmed\n\n";
    } else {
        std::cout << "✗ CHAIN INVALID — tampering detected\n\n";
    }

    std::cout << "Veris local prototype is operational.\n";
    std::cout << "Phase 3 complete.\n\n";

    return 0;
}
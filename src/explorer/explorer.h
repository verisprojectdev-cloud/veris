#pragma once
#include "core/blockchain.h"
#include <string>
#include <cstdint>

namespace veris {

class Explorer {
public:
    // Show full details of a single block
    static void printBlock(Blockchain& chain, uint32_t height);

    // Show overall chain statistics
    static void printChainStats(Blockchain& chain);

    // Show a compact table of the last N blocks
    static void printRecentBlocks(Blockchain& chain, uint32_t lastN = 10);
};

} // namespace veris
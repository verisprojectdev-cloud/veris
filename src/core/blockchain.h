// Veris Network (VRS)
// blockchain.h — The chain that links every block

#pragma once
#include "block.h"
#include "miner.h"
#include <vector>
#include <string>

// A fully mined block with its confirmed hash and height
struct MinedBlock {
    uint32_t    height;
    BlockHeader header;
    Hash256     hash;
};

class Blockchain {
public:
    // Constructor mines the genesis block automatically
    Blockchain();

    // Mine a new block and append it to the chain
    void addBlock(const std::string& block_data);

    // Walk every block and verify chain linkage
    bool isValid() const;

    // Print a summary of every block in the chain
    void printChain() const;

    // How many blocks exist
    size_t height() const { return blocks_.size(); }

private:
    std::vector<MinedBlock> blocks_;

    // Build and mine the next block on top of current tip
    MinedBlock buildNext(const std::string& data,
                         uint32_t timestamp);
};
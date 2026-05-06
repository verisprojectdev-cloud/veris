// Veris Network (VRS)
// blockchain.h — Chain + UTXO integrated node

#pragma once
#include "block.h"
#include "miner.h"
#include "transaction.h"
#include "utxo.h"
#include <vector>
#include <string>

struct MinedBlock {
    uint32_t    height;
    BlockHeader header;
    Hash256     hash;
    Transaction coinbase;   // real coinbase transaction
};

class Blockchain {
public:
    // Genesis block mines automatically
    explicit Blockchain(const std::string& miner_address);

    // Mine next block with coinbase reward to miner_address
    void addBlock(const std::string& miner_address);

    // Validate chain linkage + PoW + UTXO supply
    bool isValid() const;

    // Print full chain with UTXO state
    void printChain() const;

    size_t  height()      const { return blocks_.size(); }
    int64_t totalSupply() const { return utxos_.totalSupply(); }

    // Adversarial testing — exposes block internals for attack simulation
    MinedBlock& blockAt(size_t i) { return blocks_.at(i); }
    

private:
    std::vector<MinedBlock> blocks_;
    UTXOSet                 utxos_;

    MinedBlock buildNext(const std::string& miner_addr,
                         uint32_t timestamp);
};
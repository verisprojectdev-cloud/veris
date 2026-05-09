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
    Transaction coinbase;
};

class Blockchain {
public:
    explicit Blockchain(const std::string& miner_address);

    void addBlock(const std::string& miner_address);
    
    // Naming matched to main.cpp usage
    bool addBlockFromNetwork(const MinedBlock& block);

    bool    isValid()      const;
    void    printChain()   const;
    size_t  height()       const { return blocks_.size(); }
    int64_t totalSupply()  const { return utxos_.totalSupply(); }

    MinedBlock& blockAt(size_t i) { return blocks_.at(i); }

    // ── Phase 11: Chain Persistence ───────────────────────────────────────
    // Save every block to disk — call after each new block
    bool saveChain(const std::string& path = "veris_chain.dat") const;

    // Load chain from disk — call once on startup before mining begins
    // Returns true if file found and loaded, false if fresh start
    bool loadChain(const std::string& path = "veris_chain.dat");
    
private:
    std::vector<MinedBlock> blocks_;
    UTXOSet                 utxos_;
    MinedBlock buildNext(const std::string& miner_addr, uint32_t timestamp);
};

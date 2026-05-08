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

    // Mine next block internally (called by local miner thread)
    void addBlock(const std::string& miner_address);

    // ── Phase 9: accept a validated block arriving from the network ───────
    // Returns true if block was accepted, false if rejected
    bool addBlockFromNetwork(const MinedBlock& block);

    bool    isValid()      const;
    void    printChain()   const;
    size_t  height()       const { return blocks_.size(); }
    int64_t totalSupply()  const { return utxos_.totalSupply(); }

    MinedBlock& blockAt(size_t i) { return blocks_.at(i); }

private:
    std::vector<MinedBlock> blocks_;
    UTXOSet                 utxos_;

    MinedBlock buildNext(const std::string& miner_addr, uint32_t timestamp);
};
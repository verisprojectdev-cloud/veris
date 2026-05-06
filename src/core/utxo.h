// Veris Network (VRS)
// utxo.h — The unspent transaction output database

#pragma once
#include "transaction.h"
#include <unordered_map>

// Hash function so OutPoint works as a map key
struct OutPointHash {
    size_t operator()(const OutPoint& op) const {
        size_t h = 0;
        for (uint8_t b : op.tx_hash) h = h * 31 + b;
        return h * 31 + op.index;
    }
};

class UTXOSet {
public:
    // Register all outputs of a transaction as unspent
    void add(const Transaction& tx);

    // Mark a UTXO as spent — returns false if not found
    bool spend(const OutPoint& op);

    // Check existence and value
    bool    exists(const OutPoint& op)   const;
    int64_t getValue(const OutPoint& op) const;

    // Total VRS in existence right now
    int64_t totalSupply() const;

    size_t size() const { return set_.size(); }

    void print() const;

private:
    std::unordered_map<OutPoint, TxOutput, OutPointHash> set_;
};
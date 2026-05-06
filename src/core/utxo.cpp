// Veris Network (VRS)
// utxo.cpp — UTXO set operations

#include "utxo.h"
#include <iostream>

void UTXOSet::add(const Transaction& tx) {
    Hash256 id = tx.txid();
    for (uint32_t i = 0; i < (uint32_t)tx.outputs.size(); i++) {
        OutPoint op;
        op.tx_hash = id;
        op.index   = i;
        set_[op]   = tx.outputs[i];
    }
}

bool UTXOSet::spend(const OutPoint& op) {
    auto it = set_.find(op);
    if (it == set_.end()) return false;
    set_.erase(it);
    return true;
}

bool UTXOSet::exists(const OutPoint& op) const {
    return set_.find(op) != set_.end();
}

int64_t UTXOSet::getValue(const OutPoint& op) const {
    auto it = set_.find(op);
    return (it == set_.end()) ? -1 : it->second.value;
}

int64_t UTXOSet::totalSupply() const {
    int64_t total = 0;
    for (const auto& kv : set_) total += kv.second.value;
    return total;
}

void UTXOSet::print() const {
    std::cout << "\n┌─ UTXO Set (" << set_.size()
              << " unspent outputs)\n";
    for (const auto& kv : set_) {
        std::cout << "│  " << kv.second.script_pubkey
                  << "  →  " << kv.second.value
                  << " μVRS  ("
                  << (kv.second.value / 100000000.0)
                  << " VRS)\n";
    }
    std::cout << "└─ Total supply: "
              << totalSupply() << " μVRS  ("
              << (totalSupply() / 100000000.0)
              << " VRS)\n\n";
}
// Veris Network (VRS)
// transaction.h — UTXO transaction structures

#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include "crypto/hash.h"

// ── Protocol constants ────────────────────────────────────────
static constexpr int64_t COIN          = 100000000LL; // μVRS per VRS
static constexpr int64_t BLOCK_REWARD  = 20LL * COIN; // 20 VRS
static constexpr int64_t DUST_LIMIT    = 5460LL;      // min output
static constexpr int64_t MIN_RELAY_FEE = 1000LL;      // min fee

// ── OutPoint — points to a specific UTXO ─────────────────────
struct OutPoint {
    Hash256  tx_hash;   // which transaction
    uint32_t index;     // which output in that tx

    bool operator==(const OutPoint& o) const {
        return tx_hash == o.tx_hash && index == o.index;
    }
};

// ── TxInput — spends an existing UTXO ────────────────────────
struct TxInput {
    OutPoint    prev_out;    // what we are spending
    std::string script_sig;  // unlock proof
    uint32_t    sequence;    // 0xFFFFFFFF default
};

// ── TxOutput — creates a new spendable coin ───────────────────
struct TxOutput {
    int64_t     value;         // amount in micro-VRS
    std::string script_pubkey; // recipient lock (address)
};

// ── Transaction ───────────────────────────────────────────────
struct Transaction {
    uint32_t              version;
    std::vector<TxInput>  inputs;
    std::vector<TxOutput> outputs;
    uint32_t              locktime;

    Hash256 txid()       const; // SHA-256d of serialised tx
    bool    isCoinbase() const; // true if no real inputs
};

// ── Free functions ────────────────────────────────────────────
Transaction          makeCoinbase(uint32_t height,
                                  const std::string& miner_addr,
                                  int64_t extra_fees = 0);

bool                 validateOutputs(const Transaction& tx);
std::vector<uint8_t> serialiseTx(const Transaction& tx);
Transaction          deserialiseTx(const std::vector<uint8_t>& b);
// P2P Wrapper for blockserialiser compatibility
Transaction          deserialiseTx(const uint8_t* data, size_t len, size_t& bytesRead);

void                 printTx(const Transaction& tx,
                              const std::string& label);

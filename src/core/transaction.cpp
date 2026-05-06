// Veris Network (VRS)
// transaction.cpp — Transaction logic

#include "transaction.h"
#include <iostream>
#include <iomanip>

// ── Serialisation helpers ─────────────────────────────────────
static void pushU32(std::vector<uint8_t>& b, uint32_t v) {
    b.push_back(v & 0xFF);
    b.push_back((v >> 8) & 0xFF);
    b.push_back((v >> 16) & 0xFF);
    b.push_back((v >> 24) & 0xFF);
}
static void pushI64(std::vector<uint8_t>& b, int64_t v) {
    for (int i = 0; i < 8; i++)
        b.push_back((v >> (8 * i)) & 0xFF);
}
static void pushStr(std::vector<uint8_t>& b, const std::string& s) {
    b.push_back((uint8_t)s.size());
    b.insert(b.end(), s.begin(), s.end());
}

// ── Serialise ─────────────────────────────────────────────────
std::vector<uint8_t> serialiseTx(const Transaction& tx) {
    std::vector<uint8_t> b;
    pushU32(b, tx.version);

    b.push_back((uint8_t)tx.inputs.size());
    for (const TxInput& in : tx.inputs) {
        b.insert(b.end(),
                 in.prev_out.tx_hash.begin(),
                 in.prev_out.tx_hash.end());
        pushU32(b, in.prev_out.index);
        pushStr(b, in.script_sig);
        pushU32(b, in.sequence);
    }

    b.push_back((uint8_t)tx.outputs.size());
    for (const TxOutput& out : tx.outputs) {
        pushI64(b, out.value);
        pushStr(b, out.script_pubkey);
    }

    pushU32(b, tx.locktime);
    return b;
}

// ── TXID ──────────────────────────────────────────────────────
Hash256 Transaction::txid() const {
    auto bytes = serialiseTx(*this);
    return sha256d(bytes.data(), bytes.size());
}

// ── Is coinbase? ──────────────────────────────────────────────
bool Transaction::isCoinbase() const {
    return inputs.size() == 1 &&
           inputs[0].prev_out.index == 0xFFFFFFFF;
}

// ── Validate outputs ──────────────────────────────────────────
bool validateOutputs(const Transaction& tx) {
    for (const TxOutput& o : tx.outputs) {
        if (o.value < 0) return false;
        if (!tx.isCoinbase() && o.value < DUST_LIMIT)
            return false;
    }
    return true;
}

// ── Build coinbase ────────────────────────────────────────────
Transaction makeCoinbase(uint32_t height,
                         const std::string& miner_addr,
                         int64_t extra_fees) {
    Transaction tx;
    tx.version  = 1;
    tx.locktime = 0;

    // Special coinbase input marker
    TxInput in;
    in.prev_out.tx_hash.fill(0xFF);
    in.prev_out.index = 0xFFFFFFFF;
    in.script_sig     = "block:" + std::to_string(height);
    in.sequence       = 0xFFFFFFFF;
    tx.inputs.push_back(in);

    // Block reward with halving every 2,500,000 blocks
    int64_t  reward   = BLOCK_REWARD;
    uint32_t halvings = height / 2500000;
    if (halvings >= 64) reward = 0;
    else                reward = BLOCK_REWARD >> halvings;

    // One output: reward + fees → miner
    TxOutput out;
    out.value         = reward + extra_fees;
    out.script_pubkey = "PAY:" + miner_addr;
    tx.outputs.push_back(out);

    return tx;
}

// ── Print transaction ─────────────────────────────────────────
void printTx(const Transaction& tx, const std::string& label) {
    std::cout << "\n── " << label << "\n";
    std::cout << "TXID      : " << toHex(tx.txid())     << "\n";
    std::cout << "Coinbase  : " << (tx.isCoinbase() ? "YES" : "NO") << "\n";

    for (size_t i = 0; i < tx.inputs.size(); i++)
        std::cout << "Input  [" << i << "]: "
                  << tx.inputs[i].script_sig << "\n";

    for (size_t i = 0; i < tx.outputs.size(); i++) {
        const TxOutput& o = tx.outputs[i];
        std::cout << "Output [" << i << "]: "
                  << o.script_pubkey << "  →  "
                  << std::dec << o.value << " μVRS  ("
                  << (o.value / 100000000.0) << " VRS)\n";
    }
    std::cout << "Valid     : "
              << (validateOutputs(tx) ? "✓ PASS" : "✗ FAIL") << "\n";
}
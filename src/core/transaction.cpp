// Veris Network (VRS)
// transaction.cpp — Transaction logic

#include "transaction.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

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

// ── Deserialisation helpers ───────────────────────────────────
static uint32_t readU32(const std::vector<uint8_t>& b, size_t& pos) {
    uint32_t v = b[pos] | (b[pos+1] << 8) | (b[pos+2] << 16) | (b[pos+3] << 24);
    pos += 4;
    return v;
}
static int64_t readI64(const std::vector<uint8_t>& b, size_t& pos) {
    int64_t v = 0;
    for (int i = 0; i < 8; i++) v |= ((int64_t)b[pos+i] << (8 * i));
    pos += 8;
    return v;
}
static std::string readStr(const std::vector<uint8_t>& b, size_t& pos) {
    uint8_t len = b[pos++];
    std::string s(b.begin() + pos, b.begin() + pos + len);
    pos += len;
    return s;
}

// ── Serialise ─────────────────────────────────────────────────
std::vector<uint8_t> serialiseTx(const Transaction& tx) {
    std::vector<uint8_t> b;
    pushU32(b, tx.version);
    b.push_back((uint8_t)tx.inputs.size());
    for (const auto& in : tx.inputs) {
        b.insert(b.end(), in.prev_out.tx_hash.begin(), in.prev_out.tx_hash.end());
        pushU32(b, in.prev_out.index);
        pushStr(b, in.script_sig);
        pushU32(b, in.sequence);
    }
    b.push_back((uint8_t)tx.outputs.size());
    for (const auto& out : tx.outputs) {
        pushI64(b, out.value);
        pushStr(b, out.script_pubkey);
    }
    pushU32(b, tx.locktime);
    return b;
}

// ── Deserialise ───────────────────────────────────────────────
Transaction deserialiseTx(const std::vector<uint8_t>& b) {
    Transaction tx;
    size_t pos = 0;
    tx.version = readU32(b, pos);
    uint8_t inCount = b[pos++];
    for (int i = 0; i < inCount; i++) {
        TxInput in;
        std::copy(b.begin() + pos, b.begin() + pos + 32, in.prev_out.tx_hash.begin());
        pos += 32;
        in.prev_out.index = readU32(b, pos);
        in.script_sig = readStr(b, pos);
        in.sequence = readU32(b, pos);
        tx.inputs.push_back(in);
    }
    uint8_t outCount = b[pos++];
    for (int i = 0; i < outCount; i++) {
        TxOutput out;
        out.value = readI64(b, pos);
        out.script_pubkey = readStr(b, pos);
        tx.outputs.push_back(out);
    }
    tx.locktime = readU32(b, pos);
    return tx;
}

// P2P Wrapper
Transaction deserialiseTx(const uint8_t* data, size_t len, size_t& bytesRead) {
    std::vector<uint8_t> vec(data, data + len);
    Transaction tx = deserialiseTx(vec);
    // Note: Simple pos tracking for this wrapper
    bytesRead = len; 
    return tx;
}

// ── TXID (SCOPED TO CLASS) ────────────────────────────────────
Hash256 Transaction::txid() const {
    auto bytes = serialiseTx(*this);
    return sha256d(bytes.data(), bytes.size());
}

bool Transaction::isCoinbase() const {
    return inputs.size() == 1 && inputs[0].prev_out.index == 0xFFFFFFFF;
}

bool validateOutputs(const Transaction& tx) {
    for (const TxOutput& o : tx.outputs) {
        if (o.value < 0) return false;
        if (!tx.isCoinbase() && o.value < DUST_LIMIT) return false;
    }
    return true;
}

Transaction makeCoinbase(uint32_t height, const std::string& miner_addr, int64_t extra_fees) {
    Transaction tx;
    tx.version = 1;
    tx.locktime = 0;
    TxInput in;
    in.prev_out.tx_hash.fill(0xFF);
    in.prev_out.index = 0xFFFFFFFF;
    in.script_sig = "block:" + std::to_string(height);
    in.sequence = 0xFFFFFFFF;
    tx.inputs.push_back(in);

    int64_t reward = BLOCK_REWARD;
    uint32_t halvings = height / 2102400; // 4-year halving
    if (halvings >= 64) reward = 0;
    else reward = BLOCK_REWARD >> halvings;

    TxOutput out;
    out.value = reward + extra_fees;
    out.script_pubkey = "PAY:" + miner_addr;
    tx.outputs.push_back(out);
    return tx;
}

void printTx(const Transaction& tx, const std::string& label) {
    std::cout << "\n── " << label << "\n";
    std::cout << "TXID      : " << toHex(tx.txid()) << "\n";
    std::cout << "Coinbase  : " << (tx.isCoinbase() ? "YES" : "NO") << "\n";
    for (size_t i = 0; i < tx.outputs.size(); i++) {
        const TxOutput& o = tx.outputs[i];
        std::cout << "Output [" << i << "]: " << o.script_pubkey << " → "
                  << std::fixed << std::setprecision(8) << (o.value / 100000000.0) << " VRS\n";
    }
}

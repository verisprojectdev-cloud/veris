#include "explorer.h"
#include "crypto/hash.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <ctime>

namespace veris {

// ── Helpers ───────────────────────────────────────────────────────────────
static std::string hex32(const uint8_t* data) {
    std::ostringstream ss;
    ss << std::hex << std::setfill('0');
    for (int i = 0; i < 32; ++i)
        ss << std::setw(2) << static_cast<int>(data[i]);
    return ss.str();
}

static std::string shortHash(const Hash256& h) {
    // First 8 bytes (16 hex chars) + "..." for compact display
    std::string full = toHex(h);
    return full.substr(0, 16) + "...";
}

static std::string fmtTime(uint32_t ts) {
    time_t t = static_cast<time_t>(ts);
    char buf[32];
    struct tm* ti = gmtime(&t);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", ti);
    return buf;
}

static std::string fmtVRS(int64_t microVRS) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(8)
       << (microVRS / 100000000.0) << " VRS";
    return ss.str();
}

// ── printBlock() ──────────────────────────────────────────────────────────
void Explorer::printBlock(Blockchain& chain, uint32_t height) {
    if (height >= chain.height()) {
        std::cout << "[Explorer] Block " << height
                  << " not found. Current height: "
                  << chain.height() << "\n";
        return;
    }

    MinedBlock& b = chain.blockAt(height);

    std::cout
        << "\n╔══════════════════════════════════════════════════════════╗\n"
        << "║  BLOCK #" << std::left << std::setw(4) << height
        << "                                               ║\n"
        << "╠══════════════════════════════════════════════════════════╣\n"
        << std::right
        << "  Height    : " << b.height                              << "\n"
        << "  Hash      : " << toHex(b.hash)                         << "\n"
        << "  Prev Hash : " << hex32(b.header.prev_hash)             << "\n"
        << "  Merkle    : " << hex32(b.header.merkle_root)           << "\n"
        << "  Timestamp : " << fmtTime(b.header.timestamp) << " UTC" << "\n"
        << "  Bits      : 0x" << std::hex << b.header.bits
                              << std::dec                            << "\n"
        << "  Nonce     : " << b.header.nonce                        << "\n"
        << "  Version   : " << b.header.version                      << "\n"
        << "──────────────────────────────────────────────────────────\n"
        << "  COINBASE TRANSACTION\n"
        << "  TXID      : " << toHex(b.coinbase.txid())              << "\n";

    if (!b.coinbase.outputs.empty()) {
        std::cout
            << "  Reward    : " << fmtVRS(b.coinbase.outputs[0].value) << "\n"
            << "  Recipient : " << b.coinbase.outputs[0].script_pubkey << "\n";
    }
    std::cout << "\n";
}

// ── printChainStats() ─────────────────────────────────────────────────────
void Explorer::printChainStats(Blockchain& chain) {
    size_t  h      = chain.height();
    int64_t supply = chain.totalSupply();
    double  pct    = (supply / 100000000.0) / 100000000.0 * 100.0;

    std::cout
        << "\n╔══════════════════════════════════════════════════════════╗\n"
        << "║               VERIS CHAIN STATS                         ║\n"
        << "╚══════════════════════════════════════════════════════════╝\n"
        << "  Chain Height   : " << h                                 << " blocks\n"
        << "  Total Minted   : " << fmtVRS(supply)                    << "\n"
        << "  Max Supply     : 100,000,000 VRS (hard cap)\n"
        << "  Minted %       : " << std::fixed << std::setprecision(6)
                                 << pct << "%\n"
        << "  Block Reward   : 20 VRS  (halving every ~2.1M blocks)\n"
        << "  Target Time    : 60 seconds / block\n"
        << "  Algorithm      : SHA-256 PoW  (Nakamoto Fair Launch)\n"
        << "  Network        : Veris Testnet\n\n";
}

// ── printRecentBlocks() ───────────────────────────────────────────────────
void Explorer::printRecentBlocks(Blockchain& chain, uint32_t lastN) {
    size_t h = chain.height();
    if (h == 0) { std::cout << "[Explorer] Chain is empty.\n"; return; }

    uint32_t start = (h > lastN) ? static_cast<uint32_t>(h) - lastN : 0;

    std::cout << "\n  #       Nonce        Hash                 Time (UTC)\n";
    std::cout << "  ───────────────────────────────────────────────────────\n";

    for (uint32_t i = start; i < static_cast<uint32_t>(h); ++i) {
        MinedBlock& b = chain.blockAt(i);
        std::cout << "  " << std::setw(5)  << std::left  << b.height
                  << "   " << std::setw(11) << std::right << b.header.nonce
                  << "   " << shortHash(b.hash)
                  << "   " << fmtTime(b.header.timestamp) << "\n";
    }
    std::cout << "\n";
}

} // namespace veris
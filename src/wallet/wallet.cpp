#include "wallet.h"
#include <openssl/ec.h>
#include <openssl/bn.h>
#include <openssl/obj_mac.h>
#include <openssl/sha.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

// OpenSSL 3.0 marks EC_KEY API as deprecated (replaced by EVP).
// We keep using EC_KEY — it still compiles and works perfectly.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

namespace veris {

// ── Internal helpers ──────────────────────────────────────────────────────
static std::string bytesToHex(const uint8_t* data, size_t len) {
    std::ostringstream ss;
    ss << std::hex << std::setfill('0');
    for (size_t i = 0; i < len; ++i)
        ss << std::setw(2) << static_cast<int>(data[i]);
    return ss.str();
}

// ── deriveAddress() ───────────────────────────────────────────────────────
// Algorithm: SHA256(compressedPubKey) → take first 20 bytes → hex → prefix
// Result  : "VRS" + 40 hex chars  (e.g. VRSa1b2c3d4e5...)
// Why 20 bytes? Bitcoin does the same — 160 bits is collision-safe and compact.
std::string Wallet::deriveAddress(const std::vector<uint8_t>& pubKeyBytes) {
    uint8_t hash[SHA256_DIGEST_LENGTH]; // 32 bytes
    SHA256(pubKeyBytes.data(), pubKeyBytes.size(), hash);
    return "VRS" + bytesToHex(hash, 20); // first 20 bytes = 40 hex chars
}

// ── generate() ────────────────────────────────────────────────────────────
KeyPair Wallet::generate() {
    // secp256k1 — the same elliptic curve Bitcoin uses.
    // Game theory note: using the same curve means Veris wallets are
    // compatible with existing Bitcoin tooling — lower barrier to entry
    // for Nigerian users already familiar with BTC.
    EC_KEY* key = EC_KEY_new_by_curve_name(NID_secp256k1);
    if (!key) throw std::runtime_error("Failed to create EC key context");

    if (EC_KEY_generate_key(key) != 1) {
        EC_KEY_free(key);
        throw std::runtime_error("EC key generation failed");
    }

    // Compressed public key: 33 bytes (02 or 03 prefix + 32-byte X coord)
    // Compressed = half the size of uncompressed, standard in modern wallets
    EC_KEY_set_conv_form(key, POINT_CONVERSION_COMPRESSED);

    // ── Private key: 32 bytes, left-padded with zeros if needed ──────────
    const BIGNUM* privBN   = EC_KEY_get0_private_key(key);
    std::vector<uint8_t> privBytes(32, 0x00);
    int numBytes = BN_num_bytes(privBN);
    BN_bn2bin(privBN, privBytes.data() + (32 - numBytes)); // right-align
    std::string privHex = bytesToHex(privBytes.data(), 32);

    // ── Compressed public key ─────────────────────────────────────────────
    int pubLen = i2o_ECPublicKey(key, nullptr);
    std::vector<uint8_t> pubBytes(pubLen);
    uint8_t* p = pubBytes.data();
    i2o_ECPublicKey(key, &p);
    std::string pubHex = bytesToHex(pubBytes.data(), pubLen);

    EC_KEY_free(key);

    KeyPair kp;
    kp.privateKeyHex = privHex;
    kp.publicKeyHex  = pubHex;
    kp.address       = deriveAddress(pubBytes);
    return kp;
}

// ── save() ────────────────────────────────────────────────────────────────
bool Wallet::save(const KeyPair& kp, const std::string& path) {
    std::ofstream f(path);
    if (!f) return false;
    f << "VERIS_WALLET_V1\n"
      << "address=" << kp.address       << "\n"
      << "pubkey="  << kp.publicKeyHex  << "\n"
      << "privkey=" << kp.privateKeyHex << "\n";
    return f.good();
}

// ── load() ────────────────────────────────────────────────────────────────
KeyPair Wallet::load(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Wallet file not found: " + path);

    std::string line, header;
    std::getline(f, header);
    if (header != "VERIS_WALLET_V1")
        throw std::runtime_error("Unrecognised wallet format");

    KeyPair kp;
    while (std::getline(f, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq);
        std::string v = line.substr(eq + 1);
        if      (k == "address") kp.address       = v;
        else if (k == "pubkey")  kp.publicKeyHex  = v;
        else if (k == "privkey") kp.privateKeyHex = v;
    }
    return kp;
}

bool Wallet::exists(const std::string& path) {
    return std::ifstream(path).good();
}

// ── print() ───────────────────────────────────────────────────────────────
void Wallet::print(const KeyPair& kp) {
    std::cout
        << "\n╔══════════════════════════════════════════════════════════════╗\n"
        << "║                    VERIS WALLET                             ║\n"
        << "╚══════════════════════════════════════════════════════════════╝\n"
        << "  Address  : " << kp.address       << "\n"
        << "  PubKey   : " << kp.publicKeyHex  << "\n"
        << "  PrivKey  : " << kp.privateKeyHex << "\n"
        << "\n  ⚠  Never share your private key with anyone.\n"
        << "  ✅ Share your Address freely — it is public.\n\n";
}

} // namespace veris

#pragma GCC diagnostic pop
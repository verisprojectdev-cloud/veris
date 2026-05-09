#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace veris {

// One complete identity on the Veris network.
// address   = The Shareable cryptographic identifier for receiving VRS tokens
// publicKey = proves ownership without revealing secret
// privateKey = NEVER share — signs your transactions
struct KeyPair {
    std::string address;        // "VRS" + 40 hex chars  (43 chars total)
    std::string publicKeyHex;   // 66 hex chars  (33 bytes compressed secp256k1)
    std::string privateKeyHex;  // 64 hex chars  (32 bytes) — KEEP SECRET
};

class Wallet {
public:
    // Generate a fresh secp256k1 key pair (same elliptic curve as Bitcoin)
    static KeyPair generate();

    // Address = "VRS" + hex( SHA256(compressedPubKey)[0:20] )
    static std::string deriveAddress(const std::vector<uint8_t>& pubKeyBytes);

    // Persist to / restore from a simple text file
    static bool    save(const KeyPair& kp,
                        const std::string& path = "veris_wallet.dat");
    static KeyPair load(const std::string& path = "veris_wallet.dat");
    static bool    exists(const std::string& path = "veris_wallet.dat");

    static void print(const KeyPair& kp);
};

} // namespace veris
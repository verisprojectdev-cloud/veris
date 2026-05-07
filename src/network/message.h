#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace veris {
namespace net {

enum class MessageType : uint8_t {
    HANDSHAKE     = 0x01,
    HANDSHAKE_ACK = 0x02,
    PING          = 0x03,
    PONG          = 0x04,
    // Phase 9+: BLOCK = 0x05, TX = 0x06, GETBLOCKS = 0x07, INV = 0x08
};

// ── Wire Format ────────────────────────────────────────────────────────────
// [1 byte: MessageType] [4 bytes: payload length, big-endian] [N bytes: payload]
// "Length-prefixed framing" — tells receiver exactly how many bytes = one message.
// Without this, TCP (a stream) doesn't know where one message ends.

struct Message {
    MessageType          type;
    std::vector<uint8_t> payload;

    std::vector<uint8_t> serialise() const {
        uint32_t len = static_cast<uint32_t>(payload.size());
        std::vector<uint8_t> out;
        out.reserve(5 + len);
        out.push_back(static_cast<uint8_t>(type));
        out.push_back((len >> 24) & 0xFF);
        out.push_back((len >> 16) & 0xFF);
        out.push_back((len >>  8) & 0xFF);
        out.push_back((len      ) & 0xFF);
        out.insert(out.end(), payload.begin(), payload.end());
        return out;
    }

    // Handshake body: "VERIS/0.1.0|port=<port>|height=<height>"
    // Carries our listening port + chain height so peers know our state
    static Message makeHandshake(uint16_t listenPort, uint64_t chainHeight) {
        Message m;
        m.type = MessageType::HANDSHAKE;
        std::string body = "VERIS/0.1.0|port=" + std::to_string(listenPort)
                         + "|height=" + std::to_string(chainHeight);
        m.payload.assign(body.begin(), body.end());
        return m;
    }

    static Message makePing() { return { MessageType::PING,  {} }; }
    static Message makePong() { return { MessageType::PONG,  {} }; }
};

} // namespace net
} // namespace veris
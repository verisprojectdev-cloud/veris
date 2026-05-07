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
    BLOCK         = 0x05,   // Phase 9
    GETBLOCKS     = 0x06,   // Phase 9
};

// Wire format: [1 byte type][4 bytes length big-endian][N bytes payload]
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

    static Message makeHandshake(uint16_t port, uint64_t height) {
        Message m;
        m.type = MessageType::HANDSHAKE;
        std::string body = "VERIS/0.1.0|port=" + std::to_string(port)
                         + "|height="          + std::to_string(height);
        m.payload.assign(body.begin(), body.end());
        return m;
    }

    static Message makeBlock(const std::string& data) {
        Message m;
        m.type = MessageType::BLOCK;
        m.payload.assign(data.begin(), data.end());
        return m;
    }

    static Message makeGetBlocks() { return { MessageType::GETBLOCKS, {} }; }
    static Message makePing()      { return { MessageType::PING,      {} }; }
    static Message makePong()      { return { MessageType::PONG,      {} }; }
};

} // namespace net
} // namespace veris
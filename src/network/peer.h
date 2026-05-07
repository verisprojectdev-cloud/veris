#pragma once

#include "message.h"
#include <boost/asio.hpp>
#include <array>
#include <memory>
#include <string>
#include <functional>

namespace veris {
namespace net {

using boost::asio::ip::tcp;

// ─── Peer ─────────────────────────────────────────────────────────────────
// Represents ONE connected remote node.
// Uses shared_ptr so it stays alive as long as async operations reference it.
// (Classic Boost.Asio pattern — never allocate Peer on the stack.)
class Peer : public std::enable_shared_from_this<Peer> {
public:
    // Callback types — Server or Node can subscribe to these events
    using OnMessage      = std::function<void(std::shared_ptr<Peer>, const Message&)>;
    using OnDisconnect   = std::function<void(std::shared_ptr<Peer>)>;

    explicit Peer(tcp::socket socket);

    // Start the async read loop (call once after construction)
    void start(OnMessage onMsg, OnDisconnect onDisc);

    // Send a Message to this peer (async, non-blocking)
    void send(const Message& msg);

    // Human-readable IP:port string e.g. "192.168.1.5:8344"
    std::string address() const;

    bool connected() const { return socket_.is_open(); }
    void disconnect();

private:
    // ── Internal async pipeline ──────────────────────────────────────────
    // Step 1: read the 5-byte header (1 type + 4 length)
    void readHeader();

    // Step 2: once we know payload length, read the body
    void readBody(MessageType type, uint32_t bodyLen);

    // ── State ────────────────────────────────────────────────────────────
    tcp::socket              socket_;
    std::array<uint8_t, 5>  headerBuf_;   // 1 type + 4 length bytes
    std::vector<uint8_t>    bodyBuf_;

    OnMessage    onMessage_;
    OnDisconnect onDisconnect_;
};

} // namespace net
} // namespace veris
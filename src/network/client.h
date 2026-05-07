#pragma once

#include "peer.h"
#include <boost/asio.hpp>
#include <functional>
#include <string>
#include <cstdint>

namespace veris {
namespace net {

using boost::asio::ip::tcp;

// Client: outbound connection to a remote node.
// Mirrors Server but in reverse — we dial out instead of listening.
// Same Peer result either way → Node treats inbound/outbound identically.
class Client {
public:
    using OnConnected = std::function<void(std::shared_ptr<Peer>)>;
    using OnError     = std::function<void(const std::string& reason)>;

    // Async DNS resolve → async TCP connect → returns live Peer
    // Non-blocking: returns immediately, calls back when done
    static void connect(
        boost::asio::io_context& io,
        const std::string& host,
        uint16_t port,
        OnConnected onConnected,
        OnError     onError
    );
};

} // namespace net
} // namespace veris
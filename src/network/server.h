#pragma once

#include "peer.h"
#include <boost/asio.hpp>
#include <cstdint>
#include <functional>
#include <memory>

namespace veris {
namespace net {

using boost::asio::ip::tcp;

// Server's only job: accept TCP connections, hand each socket
// to Node as a Peer. All message logic lives in Node.
class Server {
public:
    static constexpr uint16_t DEFAULT_PORT = 8344;

    using OnNewPeer = std::function<void(std::shared_ptr<Peer>)>;

    Server(boost::asio::io_context& io, uint16_t port = DEFAULT_PORT);

    void start(OnNewPeer callback);
    void stop();

    uint16_t port() const { return port_; }

private:
    void acceptNext();

    boost::asio::io_context& io_;
    tcp::acceptor             acceptor_;
    uint16_t                  port_;
    OnNewPeer                 onNewPeer_;
};

} // namespace net
} // namespace veris
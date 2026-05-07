#include "server.h"
#include <iostream>

namespace veris {
namespace net {

Server::Server(boost::asio::io_context& io, uint16_t port)
    : io_(io)
    , acceptor_(io, tcp::endpoint(tcp::v4(), port))
    , port_(port)
{
    // Restart quickly without "address already in use" error
    acceptor_.set_option(boost::asio::socket_base::reuse_address(true));
}

void Server::start(OnNewPeer callback) {
    onNewPeer_ = std::move(callback);
    std::cout << "[Server] Listening on TCP port " << port_ << "\n";
    acceptNext();
}

void Server::stop() {
    boost::system::error_code ec;
    acceptor_.close(ec);
    std::cout << "[Server] Acceptor closed.\n";
}

void Server::acceptNext() {
    acceptor_.async_accept(
        [this](boost::system::error_code ec, tcp::socket socket) {
            if (ec) {
                if (ec == boost::asio::error::operation_aborted) return;
                std::cerr << "[Server] Accept error: " << ec.message() << "\n";
                acceptNext();
                return;
            }

            // Wrap socket in Peer and pass to Node
            auto peer = std::make_shared<Peer>(std::move(socket));
            if (onNewPeer_) onNewPeer_(peer);

            acceptNext(); // loop — always ready for next connection
        }
    );
}

} // namespace net
} // namespace veris
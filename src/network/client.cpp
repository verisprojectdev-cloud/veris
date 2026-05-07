#include "client.h"
#include <iostream>
#include <memory>

namespace veris {
namespace net {

void Client::connect(
    boost::asio::io_context& io,
    const std::string& host,
    uint16_t port,
    OnConnected onConnected,
    OnError onError)
{
    auto resolver = std::make_shared<tcp::resolver>(io);

    resolver->async_resolve(host, std::to_string(port),
        [resolver, &io, host, port, onConnected, onError](
            boost::system::error_code ec,
            tcp::resolver::results_type endpoints)
        {
            if (ec) {
                onError("Resolve failed [" + host + ":" +
                        std::to_string(port) + "]: " + ec.message());
                return;
            }

            auto socket = std::make_shared<tcp::socket>(io);
            boost::asio::async_connect(*socket, endpoints,
                [socket, host, port, onConnected, onError](
                    boost::system::error_code ec,
                    const tcp::endpoint& ep)
                {
                    if (ec) {
                        onError("Connect failed [" + host + ":" +
                                std::to_string(port) + "]: " + ec.message());
                        return;
                    }
                    std::cout << "[Client] ✅  Connected to "
                              << ep.address().to_string()
                              << ":" << ep.port() << "\n";
                    auto peer = std::make_shared<Peer>(std::move(*socket));
                    onConnected(peer);
                }
            );
        }
    );
}

} // namespace net
} // namespace veris
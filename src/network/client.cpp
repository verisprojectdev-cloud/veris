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
    // Step 1: DNS resolve (works for IPs too — "192.168.1.5" resolves fine)
    auto resolver = std::make_shared<tcp::resolver>(io);

    resolver->async_resolve(
        host,
        std::to_string(port),
        [resolver, &io, host, port, onConnected, onError](
            boost::system::error_code ec,
            tcp::resolver::results_type endpoints)
        {
            if (ec) {
                onError("DNS resolve failed for " + host + ":" +
                        std::to_string(port) + " — " + ec.message());
                return;
            }

            // Step 2: TCP connect to first resolved endpoint
            auto socket = std::make_shared<tcp::socket>(io);

            boost::asio::async_connect(
                *socket,
                endpoints,
                [socket, host, port, onConnected, onError](
                    boost::system::error_code ec,
                    const tcp::endpoint& ep)
                {
                    if (ec) {
                        onError("TCP connect failed to " + host + ":" +
                                std::to_string(port) + " — " + ec.message());
                        return;
                    }

                    std::cout << "[Client] ✅  Connected to "
                              << ep.address().to_string()
                              << ":" << ep.port() << "\n";

                    // Step 3: wrap socket in Peer — identical to inbound
                    auto peer = std::make_shared<Peer>(std::move(*socket));
                    onConnected(peer);
                }
            );
        }
    );
}

} // namespace net
} // namespace veris
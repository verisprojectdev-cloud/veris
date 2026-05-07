#pragma once

#include "peer.h"
#include <boost/asio.hpp>
#include <functional>
#include <string>
#include <cstdint>

namespace veris {
namespace net {

using boost::asio::ip::tcp;

class Client {
public:
    using OnConnected = std::function<void(std::shared_ptr<Peer>)>;
    using OnError     = std::function<void(const std::string&)>;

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
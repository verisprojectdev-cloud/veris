#include "peer.h"
#include <iostream>
#include <boost/asio.hpp>

namespace veris {
namespace net {

Peer::Peer(tcp::socket socket)
    : socket_(std::move(socket))
{}

// ─── address() ────────────────────────────────────────────────────────────
std::string Peer::address() const {
    try {
        auto ep = socket_.remote_endpoint();
        return ep.address().to_string() + ":" + std::to_string(ep.port());
    } catch (...) {
        return "unknown";
    }
}

// ─── start() ──────────────────────────────────────────────────────────────
// Save the callbacks then kick off the read pipeline.
void Peer::start(OnMessage onMsg, OnDisconnect onDisc) {
    onMessage_     = std::move(onMsg);
    onDisconnect_  = std::move(onDisc);
    readHeader();
}

// ─── send() ───────────────────────────────────────────────────────────────
// Serialise the Message and write it to the socket asynchronously.
// shared_from_this() keeps the Peer alive until the write completes.
void Peer::send(const Message& msg) {
    auto bytes = std::make_shared<std::vector<uint8_t>>(msg.serialise());

    boost::asio::async_write(
        socket_,
        boost::asio::buffer(*bytes),
        [self = shared_from_this(), bytes](
            boost::system::error_code ec, std::size_t /*written*/)
        {
            if (ec) {
                std::cerr << "[Peer] Send error to "
                          << self->address() << ": " << ec.message() << "\n";
                self->disconnect();
            }
        }
    );
}

// ─── disconnect() ─────────────────────────────────────────────────────────
void Peer::disconnect() {
    boost::system::error_code ec;
    socket_.shutdown(tcp::socket::shutdown_both, ec);
    socket_.close(ec);
    if (onDisconnect_) {
        onDisconnect_(shared_from_this());
    }
}

// ─── readHeader() ─────────────────────────────────────────────────────────
// Read exactly 5 bytes: [type(1)] [length(4)]
void Peer::readHeader() {
    boost::asio::async_read(
        socket_,
        boost::asio::buffer(headerBuf_),
        [self = shared_from_this()](
            boost::system::error_code ec, std::size_t /*n*/)
        {
            if (ec) {
                // EOF or reset = peer disconnected cleanly
                if (ec != boost::asio::error::eof)
                    std::cerr << "[Peer] Read error from "
                              << self->address() << ": " << ec.message() << "\n";
                self->disconnect();
                return;
            }

            // Parse header
            auto type      = static_cast<MessageType>(self->headerBuf_[0]);
            uint32_t bodyLen =
                (static_cast<uint32_t>(self->headerBuf_[1]) << 24) |
                (static_cast<uint32_t>(self->headerBuf_[2]) << 16) |
                (static_cast<uint32_t>(self->headerBuf_[3]) <<  8) |
                (static_cast<uint32_t>(self->headerBuf_[4])      );

            // Sanity check — reject absurdly large messages (max 4 MB)
            if (bodyLen > 4 * 1024 * 1024) {
                std::cerr << "[Peer] Oversized message from "
                          << self->address() << " (" << bodyLen << " bytes). Dropping.\n";
                self->disconnect();
                return;
            }

            self->readBody(type, bodyLen);
        }
    );
}

// ─── readBody() ───────────────────────────────────────────────────────────
// Read exactly bodyLen bytes, then fire onMessage_ and loop back.
void Peer::readBody(MessageType type, uint32_t bodyLen) {
    bodyBuf_.resize(bodyLen);

    boost::asio::async_read(
        socket_,
        boost::asio::buffer(bodyBuf_),
        [self = shared_from_this(), type](
            boost::system::error_code ec, std::size_t /*n*/)
        {
            if (ec) {
                std::cerr << "[Peer] Body read error from "
                          << self->address() << ": " << ec.message() << "\n";
                self->disconnect();
                return;
            }

            // Reconstruct the Message
            Message msg;
            msg.type    = type;
            msg.payload = self->bodyBuf_;

            // Fire the callback (Server decides what to do with it)
            if (self->onMessage_)
                self->onMessage_(self->shared_from_this(), msg);

            // Loop — wait for the next message header
            self->readHeader();
        }
    );
}

} // namespace net
} // namespace veris
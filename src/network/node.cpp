#include "node.h"
#include <algorithm>
#include <iostream>
#include <sstream>

namespace veris {
namespace net {

Node::Node(uint16_t listenPort)
    : io_()
    , server_(io_, listenPort)
    , listenPort_(listenPort)
{}

void Node::start() {
    std::cout
        << "\n╔══════════════════════════════════════════════════╗\n"
        <<   "║       VERIS NETWORK (VRS) — NODE ONLINE         ║\n"
        <<   "║  Port  : " << listenPort_
        <<   "                                    ║\n"
        <<   "║  Phase : 8 Complete — P2P Active                ║\n"
        <<   "╚══════════════════════════════════════════════════╝\n\n";

    server_.start([this](std::shared_ptr<Peer> peer) {
        onNewPeer(peer);
    });

    io_.run(); // blocks — returns when stop() closes all async ops
}

void Node::stop() {
    // Post to io_ thread so teardown is safe
    boost::asio::post(io_, [this]() {
        server_.stop();

        {
            std::lock_guard<std::mutex> lock(peersMu_);
            for (auto& p : peers_) p->disconnect();
            peers_.clear();
        }

        io_.stop(); // causes io_.run() to return
        std::cout << "[Node] Shutdown complete.\n";
    });
}

void Node::connectTo(const std::string& host, uint16_t port) {
    boost::asio::post(io_, [this, host, port]() {
        std::cout << "[Node] Dialing " << host << ":" << port << "...\n";

        Client::connect(io_, host, port,
            [this](std::shared_ptr<Peer> peer) {
                registerPeer(peer);
                sendHandshake(peer);
            },
            [host, port](const std::string& err) {
                std::cerr << "[Node] ❌  " << err << "\n";
            }
        );
    });
}

void Node::onBlockMined(const std::string& blockData) {
    boost::asio::post(io_, [this, blockData]() {
        chainHeight_++;
        std::cout << "[Node] ⛏  Block mined — height=" << chainHeight_
                  << " broadcasting to " << peerCount() << " peer(s)\n";
        broadcast(Message::makeBlock(blockData));
    });
}

void Node::broadcast(const Message& msg) {
    std::lock_guard<std::mutex> lock(peersMu_);
    for (auto& peer : peers_)
        if (peer->connected()) peer->send(msg);
}

std::size_t Node::peerCount() const {
    std::lock_guard<std::mutex> lock(peersMu_);
    return peers_.size();
}

void Node::printPeers() const {
    std::lock_guard<std::mutex> lock(peersMu_);
    if (peers_.empty()) { std::cout << "[Node] No peers connected.\n"; return; }
    std::cout << "[Node] Peers (" << peers_.size() << "):\n";
    for (std::size_t i = 0; i < peers_.size(); ++i)
        std::cout << "  [" << i << "] " << peers_[i]->address()
                  << (peers_[i]->connected() ? "  ACTIVE" : "  DEAD") << "\n";
}

// ═══════════════════════════════════════════════════════════════════════════
// INTERNAL
// ═══════════════════════════════════════════════════════════════════════════

void Node::onNewPeer(std::shared_ptr<Peer> peer) {
    std::cout << "[Node] ✅  Inbound: " << peer->address() << "\n";
    registerPeer(peer);
    sendHandshake(peer);
}

void Node::registerPeer(std::shared_ptr<Peer> peer) {
    {
        std::lock_guard<std::mutex> lock(peersMu_);
        peers_.push_back(peer);
    }
    peer->start(
        [this](std::shared_ptr<Peer> p, const Message& msg){ onMessage(p, msg); },
        [this](std::shared_ptr<Peer> p)                    { onDisconnect(p);   }
    );
}

void Node::sendHandshake(std::shared_ptr<Peer> peer) {
    peer->send(Message::makeHandshake(listenPort_, chainHeight_));
}

void Node::onMessage(std::shared_ptr<Peer> peer, const Message& msg) {
    std::string body(msg.payload.begin(), msg.payload.end());
    switch (msg.type) {
        case MessageType::HANDSHAKE:     handleHandshake   (peer, body); break;
        case MessageType::HANDSHAKE_ACK: handleHandshakeAck(peer, body); break;
        case MessageType::PING:          handlePing        (peer);       break;
        case MessageType::PONG:          handlePong        (peer);       break;
        case MessageType::BLOCK:         handleBlock       (peer, body); break;
        case MessageType::GETBLOCKS:     handleGetBlocks   (peer);       break;
        default:
            std::cerr << "[Node] Unknown msg 0x"
                      << std::hex << static_cast<int>(msg.type)
                      << std::dec << " from " << peer->address() << "\n";
    }
}

void Node::handleHandshake(std::shared_ptr<Peer> peer, const std::string& body) {
    std::cout << "[Node] 🤝 HANDSHAKE from " << peer->address()
              << "  [" << body << "]\n";

    // Check if peer is ahead — request their blocks
    auto hPos = body.find("height=");
    if (hPos != std::string::npos) {
        try {
            uint64_t peerHeight = std::stoull(body.substr(hPos + 7));
            if (peerHeight > chainHeight_) {
                std::cout << "[Node] ⚠  Peer ahead (peer=" << peerHeight
                          << " us=" << chainHeight_ << ") — requesting blocks\n";
                peer->send(Message::makeGetBlocks());
            }
        } catch (...) {}
    }

    // Send our ACK
    std::string ackBody = "VERIS/0.1.0|port=" + std::to_string(listenPort_)
                        + "|height=" + std::to_string(chainHeight_);
    Message ack;
    ack.type = MessageType::HANDSHAKE_ACK;
    ack.payload.assign(ackBody.begin(), ackBody.end());
    peer->send(ack);

    std::cout << "[Node] ✅  Handshake done — active peers: "
              << peerCount() << "\n";
}

void Node::handleHandshakeAck(std::shared_ptr<Peer> peer, const std::string& body) {
    std::cout << "[Node] ✅  ACK from " << peer->address()
              << "  [" << body << "]\n";
    std::cout << "[Node] Active peers: " << peerCount() << "\n";
}

void Node::handlePing(std::shared_ptr<Peer> peer) {
    std::cout << "[Node] PING ← " << peer->address() << "\n";
    peer->send(Message::makePong());
}

void Node::handlePong(std::shared_ptr<Peer> peer) {
    std::cout << "[Node] PONG ← " << peer->address() << "\n";
}

void Node::handleBlock(std::shared_ptr<Peer> peer, const std::string& blockData) {
    std::cout << "[Node] 📦  BLOCK from " << peer->address()
              << " (" << blockData.size() << " bytes)\n";
    if (onNetworkBlock_) {
        onNetworkBlock_(blockData);
        chainHeight_++;
        std::cout << "[Node] ✅  Block accepted — height: " << chainHeight_ << "\n";
    }
}

void Node::handleGetBlocks(std::shared_ptr<Peer> peer) {
    std::cout << "[Node] 📋  GETBLOCKS from " << peer->address()
              << " — full sync in Phase 9\n";
}

void Node::onDisconnect(std::shared_ptr<Peer> peer) {
    std::cout << "[Node] ❌  Disconnected: " << peer->address() << "\n";
    {
        std::lock_guard<std::mutex> lock(peersMu_);
        peers_.erase(
            std::remove(peers_.begin(), peers_.end(), peer),
            peers_.end()
        );
    }
    std::cout << "[Node] Active peers: " << peerCount() << "\n";
}

} // namespace net
} // namespace veris
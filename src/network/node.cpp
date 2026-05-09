#include "node.h"
#include <algorithm>
#include <iostream>

namespace veris {
namespace net {

Node::Node(uint16_t listenPort)
    : io_()
    , server_(io_, listenPort)
    , listenPort_(listenPort)
{}

void Node::start() {
    std::cout << "\n╔══════════════════════════════════════════════════╗\n"
              << "║       VERIS NETWORK (VRS) — NODE ONLINE         ║\n"
              << "║  Port  : " << listenPort_ << "                             ║\n"
              << "║  Status: Phase 11 Mainnet Active                ║\n"
              << "╚══════════════════════════════════════════════════╝\n\n";

    server_.start([this](std::shared_ptr<Peer> peer) { onNewPeer(peer); });
    io_.run();
}

void Node::stop() {
    boost::asio::post(io_, [this]() {
        server_.stop();
        {
            std::lock_guard<std::mutex> lock(peersMu_);
            for (auto& p : peers_) p->disconnect();
            peers_.clear();
        }
        io_.stop();
    });
}

void Node::connectTo(const std::string& host, uint16_t port) {
    boost::asio::post(io_, [this, host, port]() {
        Client::connect(io_, host, port,
            [this](std::shared_ptr<Peer> peer) { registerPeer(peer); sendHandshake(peer); },
            [host, port](const std::string& err) { std::cerr << "[Node] ❌ Connection failed to " << host << "\n"; }
        );
    });
}

void Node::onBlockMined(const std::string& blockData) {
    boost::asio::post(io_, [this, blockData]() {
        broadcast(Message::makeBlock(blockData));
    });
}

void Node::broadcast(const Message& msg) {
    std::lock_guard<std::mutex> lock(peersMu_);
    for (auto& peer : peers_) if (peer->connected()) peer->send(msg);
}

void Node::onNewPeer(std::shared_ptr<Peer> peer) {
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
        case MessageType::HANDSHAKE:     handleHandshake(peer, body); break;
        case MessageType::HANDSHAKE_ACK: handleHandshakeAck(peer, body); break;
        case MessageType::PING:          peer->send(Message::makePong()); break;
        case MessageType::BLOCK:         handleBlock(peer, body); break;
        default: break;
    }
}

void Node::handleHandshake(std::shared_ptr<Peer> peer, const std::string& body) {
    std::cout << "[Node] 🤝 Handshake from " << peer->address() << "\n";
    std::string ackBody = "VERIS_ACK|port=" + std::to_string(listenPort_);
    Message ack;
    ack.type = MessageType::HANDSHAKE_ACK;
    ack.payload.assign(ackBody.begin(), ackBody.end());
    peer->send(ack);
}

void Node::handleHandshakeAck(std::shared_ptr<Peer> peer, const std::string& body) {
    std::cout << "[Node] ✅ Peer Verified: " << peer->address() << "\n";
}

void Node::handleBlock(std::shared_ptr<Peer> peer, const std::string& blockData) {
    if (onNetworkBlock_) onNetworkBlock_(blockData);
}

void Node::onDisconnect(std::shared_ptr<Peer> peer) {
    std::lock_guard<std::mutex> lock(peersMu_);
    peers_.erase(std::remove(peers_.begin(), peers_.end(), peer), peers_.end());
    std::cout << "[Node] ❌ Peer Disconnected. Active: " << peers_.size() << "\n";
}

std::size_t Node::peerCount() const {
    std::lock_guard<std::mutex> lock(peersMu_);
    return peers_.size();
}

void Node::printPeers() const {
    std::lock_guard<std::mutex> lock(peersMu_);
    for (auto& p : peers_) std::cout << " -> " << p->address() << "\n";
}

} // namespace net
} // namespace veris

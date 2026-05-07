#include "node.h"
#include <algorithm>
#include <iostream>
#include <sstream>

namespace veris {
namespace net {

// ── Constructor ────────────────────────────────────────────────────────────
Node::Node(uint16_t listenPort)
    : io_()
    , workGuard_(boost::asio::make_work_guard(io_))
    , server_(io_, listenPort)
    , listenPort_(listenPort)
{}

// ── start() ───────────────────────────────────────────────────────────────
void Node::start() {
    std::cout
        << "\n╔══════════════════════════════════════════════════════════╗\n"
        <<   "║           VERIS NETWORK (VRS) — NODE ONLINE             ║\n"
        <<   "║  P2P Port  : " << listenPort_
        <<   "                                        ║\n"
        <<   "║  Phase 8   : P2P Networking Complete                    ║\n"
        <<   "╚══════════════════════════════════════════════════════════╝\n\n";

    // Server hands each new inbound socket to us
    server_.start([this](std::shared_ptr<Peer> peer) {
        onNewPeer(peer);
    });

    io_.run(); // blocks until stop() is called
}

// ── stop() ────────────────────────────────────────────────────────────────
void Node::stop() {
    // Post to io_ thread so teardown is thread-safe
    boost::asio::post(io_, [this]() {
        server_.stop();
        workGuard_.reset(); // allows io_.run() to return
        std::cout << "[Node] Shutdown complete.\n";
    });
}

// ── connectTo() ───────────────────────────────────────────────────────────
// CLI thread calls this → we post to io_ so all socket work stays on one thread
void Node::connectTo(const std::string& host, uint16_t port) {
    boost::asio::post(io_, [this, host, port]() {
        std::cout << "[Node] Dialing " << host << ":" << port << "...\n";

        Client::connect(
            io_, host, port,
            // onConnected — outbound peer is ready
            [this](std::shared_ptr<Peer> peer) {
                registerPeer(peer);
                sendHandshake(peer); // we go first since we dialled out
            },
            // onError
            [host, port](const std::string& err) {
                std::cerr << "[Node] ❌  " << err << "\n";
            }
        );
    });
}

// ── broadcast() ──────────────────────────────────────────────────────────
void Node::broadcast(const Message& msg) {
    std::lock_guard<std::mutex> lock(peersMu_);
    for (auto& peer : peers_)
        if (peer->connected()) peer->send(msg);
}

// ── peerCount() ───────────────────────────────────────────────────────────
std::size_t Node::peerCount() const {
    std::lock_guard<std::mutex> lock(peersMu_);
    return peers_.size();
}

void Node::printPeers() const {
    std::lock_guard<std::mutex> lock(peersMu_);
    if (peers_.empty()) {
        std::cout << "[Node] No connected peers.\n";
        return;
    }
    std::cout << "[Node] ── Connected Peers (" << peers_.size() << ") ──\n";
    for (std::size_t i = 0; i < peers_.size(); ++i)
        std::cout << "  [" << i << "] "
                  << peers_[i]->address()
                  << (peers_[i]->connected() ? "  ACTIVE" : "  DEAD") << "\n";
}

// ═══════════════════════════════════════════════════════════════════════════
// INTERNAL
// ═══════════════════════════════════════════════════════════════════════════

void Node::onNewPeer(std::shared_ptr<Peer> peer) {
    std::cout << "[Node] ✅  Inbound: " << peer->address() << "\n";
    registerPeer(peer);
    // Inbound peer speaks first in our protocol — we echo back after handshake
    // But we also send ours proactively so the exchange can happen in parallel
    sendHandshake(peer);
}

void Node::registerPeer(std::shared_ptr<Peer> peer) {
    {
        std::lock_guard<std::mutex> lock(peersMu_);
        peers_.push_back(peer);
    }

    // Wire up callbacks — Peer calls us on every message / disconnect
    peer->start(
        [this](std::shared_ptr<Peer> p, const Message& msg) {
            onMessage(p, msg);
        },
        [this](std::shared_ptr<Peer> p) {
            onDisconnect(p);
        }
    );
}

void Node::sendHandshake(std::shared_ptr<Peer> peer) {
    peer->send(Message::makeHandshake(listenPort_, chainHeight_));
}

// ── onMessage() ─────────────────────────────────────────────────────────
void Node::onMessage(std::shared_ptr<Peer> peer, const Message& msg) {
    std::string body(msg.payload.begin(), msg.payload.end());
    switch (msg.type) {
        case MessageType::HANDSHAKE:     handleHandshake   (peer, body); break;
        case MessageType::HANDSHAKE_ACK: handleHandshakeAck(peer, body); break;
        case MessageType::PING:          handlePing        (peer);       break;
        case MessageType::PONG:          handlePong        (peer);       break;
        default:
            std::cerr << "[Node] Unknown msg type 0x"
                      << std::hex << static_cast<int>(msg.type)
                      << std::dec << " from " << peer->address() << "\n";
    }
}

void Node::handleHandshake(std::shared_ptr<Peer> peer, const std::string& body) {
    std::cout << "[Node] 🤝 HANDSHAKE  from " << peer->address()
              << "  [" << body << "]\n";

    // Reply with ACK carrying our own info
    std::string ackBody = "VERIS/0.1.0|port=" + std::to_string(listenPort_)
                        + "|height=" + std::to_string(chainHeight_);
    Message ack;
    ack.type = MessageType::HANDSHAKE_ACK;
    ack.payload.assign(ackBody.begin(), ackBody.end());
    peer->send(ack);

    std::cout << "[Node] ✅  Handshake complete — "
              << peer->address() << "\n";
    std::cout << "[Node] Active peers: " << peerCount() << "\n";
}

void Node::handleHandshakeAck(std::shared_ptr<Peer> peer, const std::string& body) {
    std::cout << "[Node] ✅  HANDSHAKE_ACK from " << peer->address()
              << "  [" << body << "]\n";
    std::cout << "[Node] Active peers: " << peerCount() << "\n";
}

void Node::handlePing(std::shared_ptr<Peer> peer) {
    std::cout << "[Node] PING from " << peer->address() << "\n";
    peer->send(Message::makePong());
}

void Node::handlePong(std::shared_ptr<Peer> peer) {
    std::cout << "[Node] PONG from " << peer->address() << "\n";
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
#pragma once

#include "server.h"
#include "client.h"
#include "message.h"
#include "peer.h"

#include <boost/asio.hpp>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace veris {
namespace net {

// Node = the brain of Veris networking.
// Owns the io_context, Server, and all Peers.
// Inbound  → Server calls onNewPeer()
// Outbound → connectTo() calls Client::connect()
// Both paths produce the same Peer object → treated identically.
class Node {
public:
    static constexpr uint16_t DEFAULT_PORT = Server::DEFAULT_PORT;

    explicit Node(uint16_t listenPort = DEFAULT_PORT);

    // Start the node. BLOCKS — runs io_context on calling thread.
    void start();

    // Graceful shutdown (safe to call from any thread, e.g. CLI thread)
    void stop();

    // Dial out to a peer. Thread-safe — posts to io_context internally.
    void connectTo(const std::string& host, uint16_t port);

    // Broadcast a message to every connected peer
    void broadcast(const Message& msg);

    // Status
    std::size_t peerCount() const;
    void        printPeers()  const;

    // Will wire to Blockchain in Phase 9
    void     setChainHeight(uint64_t h) { chainHeight_ = h; }
    uint64_t chainHeight()        const { return chainHeight_; }

private:
    // ── Peer lifecycle ──────────────────────────────────────────────────
    void onNewPeer   (std::shared_ptr<Peer> peer);              // inbound
    void registerPeer(std::shared_ptr<Peer> peer);              // inbound + outbound
    void onDisconnect(std::shared_ptr<Peer> peer);

    // ── Message routing ─────────────────────────────────────────────────
    void onMessage        (std::shared_ptr<Peer>, const Message&);
    void handleHandshake  (std::shared_ptr<Peer>, const std::string& body);
    void handleHandshakeAck(std::shared_ptr<Peer>, const std::string& body);
    void handlePing       (std::shared_ptr<Peer>);
    void handlePong       (std::shared_ptr<Peer>);

    void sendHandshake(std::shared_ptr<Peer> peer);

    // ── Members ─────────────────────────────────────────────────────────
    boost::asio::io_context io_;

    // work_guard keeps io_context::run() alive even when no async ops are
    // pending — important during idle periods between peer connections
    boost::asio::executor_work_guard
        boost::asio::io_context::executor_type> workGuard_;

    Server server_;

    mutable std::mutex                    peersMu_;
    std::vector<std::shared_ptr<Peer>>    peers_;

    uint16_t listenPort_;
    uint64_t chainHeight_{ 0 };
};

} // namespace net
} // namespace veris
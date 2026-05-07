#pragma once

#include "server.h"
#include "client.h"
#include "message.h"
#include "peer.h"

#include <boost/asio.hpp>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace veris {
namespace net {

// ── No executor_work_guard needed ─────────────────────────────────────────
// The Server's async_accept loop keeps io_context alive automatically.
// io_.run() only returns when all async operations complete (i.e. after stop()).
class Node {
public:
    static constexpr uint16_t DEFAULT_PORT = Server::DEFAULT_PORT;

    explicit Node(uint16_t listenPort = DEFAULT_PORT);

    // Blocks on io_context — run on main thread
    void start();

    // Thread-safe — can call from CLI thread
    void stop();

    // Dial out to a peer
    void connectTo(const std::string& host, uint16_t port);

    // Send a message to every connected peer
    void broadcast(const Message& msg);

    // Status
    std::size_t peerCount()  const;
    void        printPeers() const;

    // Phase 9 hooks (wired to blockchain in Phase 9)
    void onBlockMined(const std::string& blockData);

    using OnNetworkBlock = std::function<void(const std::string&)>;
    void setOnNetworkBlock(OnNetworkBlock cb) { onNetworkBlock_ = std::move(cb); }

    void     setChainHeight(uint64_t h) { chainHeight_ = h; }
    uint64_t chainHeight()        const { return chainHeight_; }

private:
    // Peer lifecycle
    void onNewPeer   (std::shared_ptr<Peer> peer);
    void registerPeer(std::shared_ptr<Peer> peer);
    void onDisconnect(std::shared_ptr<Peer> peer);

    // Message routing
    void onMessage        (std::shared_ptr<Peer>, const Message&);
    void sendHandshake    (std::shared_ptr<Peer>);

    // Message handlers
    void handleHandshake   (std::shared_ptr<Peer>, const std::string& body);
    void handleHandshakeAck(std::shared_ptr<Peer>, const std::string& body);
    void handlePing        (std::shared_ptr<Peer>);
    void handlePong        (std::shared_ptr<Peer>);
    void handleBlock       (std::shared_ptr<Peer>, const std::string& body);
    void handleGetBlocks   (std::shared_ptr<Peer>);

    // ── Members ──────────────────────────────────────────────────────────
    boost::asio::io_context            io_;      // event loop
    Server                             server_;  // TCP acceptor

    mutable std::mutex                 peersMu_;
    std::vector<std::shared_ptr<Peer>> peers_;

    uint16_t       listenPort_;
    uint64_t       chainHeight_{ 0 };
    OnNetworkBlock onNetworkBlock_;
};

} // namespace net
} // namespace veris
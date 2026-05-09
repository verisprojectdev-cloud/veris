#pragma once
#include "server.h"
#include "client.h"
#include "message.h"
#include "peer.h"
#include <boost/asio.hpp>
#include <mutex>
#include <vector>

namespace veris {
namespace net {

class Node {
public:
    // Protocol Standard Port
    static constexpr uint16_t DEFAULT_PORT = 8344;

    explicit Node(uint16_t listenPort = DEFAULT_PORT);

    void start();
    void stop();
    void connectTo(const std::string& host, uint16_t port);
    void broadcast(const Message& msg);
    
    std::size_t peerCount()  const;
    void        printPeers() const;
    void        onBlockMined(const std::string& blockData);
    
    void     setChainHeight(uint64_t h) { chainHeight_ = h; }
    uint64_t chainHeight()        const { return chainHeight_; }
    
    using OnNetworkBlock = std::function<void(const std::string&)>;
    void setOnNetworkBlock(OnNetworkBlock cb) { onNetworkBlock_ = std::move(cb); }

private:
    void onNewPeer   (std::shared_ptr<Peer> peer);
    void registerPeer(std::shared_ptr<Peer> peer);
    void onDisconnect(std::shared_ptr<Peer> peer);
    void onMessage   (std::shared_ptr<Peer>, const Message&);
    void sendHandshake(std::shared_ptr<Peer>);
    
    void handleHandshake   (std::shared_ptr<Peer>, const std::string& body);
    void handleHandshakeAck(std::shared_ptr<Peer>, const std::string& body);
    void handlePing        (std::shared_ptr<Peer>);
    void handlePong        (std::shared_ptr<Peer>);
    void handleBlock       (std::shared_ptr<Peer>, const std::string& body);

    boost::asio::io_context            io_;
    Server                             server_;
    mutable std::mutex                 peersMu_;
    std::vector<std::shared_ptr<Peer>> peers_;
    uint16_t                           listenPort_;
    uint64_t                           chainHeight_{ 0 };
    OnNetworkBlock                     onNetworkBlock_;
};

} // namespace net
} // namespace veris

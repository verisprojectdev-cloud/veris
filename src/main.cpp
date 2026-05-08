#include <atomic>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>

#include "core/blockchain.h"
#include "network/blockserialiser.h"
#include "network/node.h"
#include "util/logger.h"

using namespace veris::net;

static const std::string MINER_ADDR = "veris-testnet-miner-v1";

// ── CLI ───────────────────────────────────────────────────────────────────
void cliLoop(Node& node, Blockchain& chain) {
    std::string line;

    VLOG("┌──────────────────────────────────────────────┐");
    VLOG("│  VERIS CLI  — Phase 9 Testnet               │");
    VLOG("│  connect <ip> <port>  dial a peer           │");
    VLOG("│  peers                list connections      │");
    VLOG("│  ping                 ping all peers        │");
    VLOG("│  height               chain height          │");
    VLOG("│  quit                 shutdown              │");
    VLOG("└──────────────────────────────────────────────┘\n");

    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string cmd; iss >> cmd;

        if (cmd == "connect") {
            std::string host;
            uint16_t port = Node::DEFAULT_PORT;
            iss >> host >> port;
            if (host.empty()) VLOG("Usage: connect <ip> <port>");
            else              node.connectTo(host, port);

        } else if (cmd == "peers") {
            node.printPeers();

        } else if (cmd == "ping") {
            node.broadcast(Message::makePing());

        } else if (cmd == "height") {
            std::lock_guard<std::mutex> lock(veris::logMutex());
            std::cout << "[Chain] height=" << chain.height()
                      << "  supply="       << chain.totalSupply()
                      << " μVRS\n";

        } else if (cmd == "quit" || cmd == "exit") {
            node.stop();
            break;

        } else {
            VLOG("Unknown: " + cmd);
        }
    }
}

int main(int argc, char* argv[]) {
    uint16_t port = (argc > 1)
                  ? static_cast<uint16_t>(std::stoi(argv[1]))
                  : Node::DEFAULT_PORT;

    VLOG("VERIS NETWORK (VRS) — Phase 9: Testnet Launch");
    VLOG("===============================================\n");

    Blockchain blockchain(MINER_ADDR);
    Node       node(port);

    std::mutex chainMu;

    // ── Network block → blockchain ────────────────────────────────────────
    node.setOnNetworkBlock([&blockchain, &chainMu](const std::string& data) {
        try {
            MinedBlock block = BlockSerialiser::deserialise(data);

            if (!BlockSerialiser::verifyPoW(block)) {
                VLOG("[Main] ❌ PoW failed — block rejected");
                return;
            }

            std::lock_guard<std::mutex> lock(chainMu);
            blockchain.addBlockFromNetwork(block);

        } catch (const std::exception& e) {
            VLOG(std::string("[Main] ❌ Block error: ") + e.what());
        }
    });

    // ── Mining thread ─────────────────────────────────────────────────────
    std::atomic<bool> running{ true };

    std::thread miner([&]() {
        VLOG("[Miner] ⛏  Mining thread started");

        while (running) {
            std::string serialisedBlock;
            size_t      newHeight = 0;

            {
                std::lock_guard<std::mutex> lock(chainMu);
                blockchain.addBlock(MINER_ADDR);
                newHeight = blockchain.height();
                MinedBlock& latest = blockchain.blockAt(newHeight - 1);
                serialisedBlock = BlockSerialiser::serialise(latest);
            }

            node.setChainHeight(newHeight);
            node.onBlockMined(serialisedBlock);

            // Clean single-line output per block
            {
                std::lock_guard<std::mutex> lock(veris::logMutex());
                const MinedBlock& b = blockchain.blockAt(newHeight - 1);
                std::cout << "[Miner] ✅  Block " << newHeight
                          << "  nonce=" << b.header.nonce
                          << "  peers=" << node.peerCount() << "\n";
            }
        }
        VLOG("[Miner] Thread stopped.");
    });

    // ── CLI thread ────────────────────────────────────────────────────────
    std::thread cli([&]() { cliLoop(node, blockchain); });
    cli.detach();

    node.start(); // blocks on io_context

    running = false;
    if (miner.joinable()) miner.join();

    return 0;
}
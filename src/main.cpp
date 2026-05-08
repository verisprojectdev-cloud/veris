#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>

#include "core/blockchain.h"
#include "network/blockserialiser.h"
#include "network/node.h"

using namespace veris::net;

static const std::string MINER_ADDR = "veris-testnet-miner-v1";

// ── CLI ───────────────────────────────────────────────────────────────────
void cliLoop(Node& node, const Blockchain& chain) {
    std::string line;
    std::cout
        << "┌──────────────────────────────────────────────┐\n"
        << "│  VERIS CLI  — Phase 9 Testnet               │\n"
        << "│  connect <ip> <port>  dial a peer           │\n"
        << "│  peers                list connections      │\n"
        << "│  ping                 ping all peers        │\n"
        << "│  height               chain height          │\n"
        << "│  quit                 shutdown              │\n"
        << "└──────────────────────────────────────────────┘\n\n";

    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string cmd; iss >> cmd;

        if (cmd == "connect") {
            std::string host; uint16_t port = Node::DEFAULT_PORT;
            iss >> host >> port;
            if (host.empty()) std::cout << "Usage: connect <ip> <port>\n";
            else              node.connectTo(host, port);

        } else if (cmd == "peers") {
            node.printPeers();

        } else if (cmd == "ping") {
            node.broadcast(Message::makePing());

        } else if (cmd == "height") {
            std::cout << "[Chain] height=" << chain.height()
                      << "  supply="       << chain.totalSupply() << " μVRS\n";

        } else if (cmd == "quit" || cmd == "exit") {
            node.stop(); break;

        } else {
            std::cout << "Unknown: " << cmd << "\n";
        }
    }
}

int main(int argc, char* argv[]) {
    // ./build/veris          → port 8344  (Node A)
    // ./build/veris 8345     → port 8345  (Node B — same machine testing)
    uint16_t port = (argc > 1)
                  ? static_cast<uint16_t>(std::stoi(argv[1]))
                  : Node::DEFAULT_PORT;

    std::cout << "VERIS NETWORK (VRS) — Phase 9: Testnet Launch\n"
              << "===============================================\n\n";

    // ── Core objects ──────────────────────────────────────────────────────
    Blockchain blockchain(MINER_ADDR); // genesis block mined in constructor
    Node       node(port);

    // chainMu guards all Blockchain reads/writes across threads
    std::mutex chainMu;

    // ── Wire: network block → blockchain ──────────────────────────────────
    // Called from io_context thread when BLOCK message arrives
    node.setOnNetworkBlock([&blockchain, &chainMu](const std::string& data) {
        try {
            MinedBlock block = BlockSerialiser::deserialise(data);

            // ALWAYS verify PoW before touching our chain
            if (!BlockSerialiser::verifyPoW(block)) {
                std::cerr << "[Main] ❌ PoW failed — block rejected\n";
                return;
            }

            std::lock_guard<std::mutex> lock(chainMu);
            blockchain.addBlockFromNetwork(block);

        } catch (const std::exception& e) {
            std::cerr << "[Main] ❌ Block parse error: " << e.what() << "\n";
        }
    });

    // ── Mining thread ─────────────────────────────────────────────────────
    // Mines one block at a time (~60s per block at target difficulty).
    // After each block: serialise → broadcast to all peers.
    std::atomic<bool> running{ true };

    std::thread miner([&]() {
        std::cout << "[Miner] ⛏  Mining thread started — target 60s/block\n";

        while (running) {
            std::string serialisedBlock;
            size_t      newHeight = 0;

            {
                std::lock_guard<std::mutex> lock(chainMu);

                // This blocks until PoW is found (~60s at target)
                blockchain.addBlock(MINER_ADDR);

                newHeight = blockchain.height();
                MinedBlock& latest = blockchain.blockAt(newHeight - 1);
                serialisedBlock = BlockSerialiser::serialise(latest);
            }

            // Update node's height so handshakes carry correct info
            node.setChainHeight(newHeight);

            // Broadcast the new block — posted to io_context, non-blocking
            node.onBlockMined(serialisedBlock);

            std::cout << "[Miner] ✅  Block " << newHeight
                      << " mined + broadcast ("
                      << serialisedBlock.size() << " bytes)\n";
        }

        std::cout << "[Miner] Thread stopped.\n";
    });

    // ── CLI thread ────────────────────────────────────────────────────────
    std::thread cli([&]() { cliLoop(node, blockchain); });
    cli.detach();

    // ── Run (blocks main thread on io_context) ────────────────────────────
    node.start();

    running = false;
    if (miner.joinable()) miner.join();

    return 0;
}
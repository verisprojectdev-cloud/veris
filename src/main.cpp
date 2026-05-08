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
#include "wallet/wallet.h"
#include "explorer/explorer.h"

using namespace veris::net;

static const std::string MINER_ADDR = "veris-testnet-miner-v1";

// ── CLI ───────────────────────────────────────────────────────────────────
void cliLoop(Node& node, Blockchain& chain, std::mutex& chainMu) {
    std::string line;

    VLOG("┌───────────────────────────────────────────────────────┐");
    VLOG("│  VERIS CLI  — Phase 10  Wallet + Explorer            │");
    VLOG("│                                                       │");
    VLOG("│  NETWORK                                              │");
    VLOG("│   connect <ip> <port>   dial a peer                  │");
    VLOG("│   peers                 list connections              │");
    VLOG("│   ping                  ping all peers               │");
    VLOG("│                                                       │");
    VLOG("│  WALLET                                               │");
    VLOG("│   wallet new            generate key pair + address  │");
    VLOG("│   wallet show           display your wallet          │");
    VLOG("│                                                       │");
    VLOG("│  EXPLORER                                             │");
    VLOG("│   chain                 chain stats + recent blocks  │");
    VLOG("│   block <N>             show block #N details        │");
    VLOG("│   height                current chain height         │");
    VLOG("│                                                       │");
    VLOG("│   quit                  shutdown node                │");
    VLOG("└───────────────────────────────────────────────────────┘\n");

    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        // ── Network commands ──────────────────────────────────────────────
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

        // ── Wallet commands ───────────────────────────────────────────────
        } else if (cmd == "wallet") {
            std::string sub; iss >> sub;

            if (sub == "new") {
                try {
                    auto kp = veris::Wallet::generate();
                    veris::Wallet::print(kp);
                    if (veris::Wallet::save(kp))
                        VLOG("[Wallet] ✅  Saved to veris_wallet.dat");
                    else
                        VLOG("[Wallet] ❌  Could not save wallet file.");
                } catch (const std::exception& e) {
                    VLOG(std::string("[Wallet] ❌  ") + e.what());
                }

            } else if (sub == "show") {
                if (veris::Wallet::exists()) {
                    try {
                        auto kp = veris::Wallet::load();
                        veris::Wallet::print(kp);
                    } catch (const std::exception& e) {
                        VLOG(std::string("[Wallet] ❌  ") + e.what());
                    }
                } else {
                    VLOG("[Wallet] No wallet found. Type: wallet new");
                }
            } else {
                VLOG("Usage: wallet new | wallet show");
            }

        // ── Explorer commands ─────────────────────────────────────────────
        } else if (cmd == "chain") {
            std::lock_guard<std::mutex> lock(chainMu);
            veris::Explorer::printChainStats(chain);
            veris::Explorer::printRecentBlocks(chain, 10);

        } else if (cmd == "block") {
            uint32_t h = 0;
            if (!(iss >> h)) {
                VLOG("Usage: block <height>");
            } else {
                std::lock_guard<std::mutex> lock(chainMu);
                veris::Explorer::printBlock(chain, h);
            }

        } else if (cmd == "height") {
            std::lock_guard<std::mutex> lock(chainMu);
            std::cout << "[Chain] height=" << chain.height()
                      << "  supply=" << chain.totalSupply() << " μVRS\n";

        // ── Quit ──────────────────────────────────────────────────────────
        } else if (cmd == "quit" || cmd == "exit") {
            node.stop();
            break;

        } else {
            VLOG("Unknown command: " + cmd);
        }
    }
}

int main(int argc, char* argv[]) {
    uint16_t port = (argc > 1)
                  ? static_cast<uint16_t>(std::stoi(argv[1]))
                  : Node::DEFAULT_PORT;

    VLOG("VERIS NETWORK (VRS) — Phase 10: Wallet + Explorer");
    VLOG("==================================================\n");

    Blockchain blockchain(MINER_ADDR);
    Node       node(port);
    std::mutex chainMu;

    // ── Wire network blocks into blockchain ───────────────────────────────
    node.setOnNetworkBlock([&blockchain, &chainMu](const std::string& data) {
        try {
            MinedBlock block = BlockSerialiser::deserialise(data);
            if (!BlockSerialiser::verifyPoW(block)) {
                VLOG("[Main] ❌  PoW failed — block rejected");
                return;
            }
            std::lock_guard<std::mutex> lock(chainMu);
            blockchain.addBlockFromNetwork(block);
        } catch (const std::exception& e) {
            VLOG(std::string("[Main] ❌  Block error: ") + e.what());
        }
    });

    // ── Mining thread ─────────────────────────────────────────────────────
    std::atomic<bool> running{ true };

    std::thread miner([&]() {
        VLOG("[Miner] ⛏  Mining thread started");

        while (running) {
            std::string data;
            size_t      newHeight = 0;
            uint32_t    nonce     = 0;

            {
                std::lock_guard<std::mutex> lock(chainMu);
                blockchain.addBlock(MINER_ADDR);
                newHeight = blockchain.height();
                MinedBlock& latest = blockchain.blockAt(newHeight - 1);
                nonce = latest.header.nonce;
                data  = BlockSerialiser::serialise(latest);
            }

            node.setChainHeight(newHeight);
            node.onBlockMined(data);

            {
                std::lock_guard<std::mutex> lock(veris::logMutex());
                std::cout << "[Miner] ✅  Block " << newHeight
                          << "  nonce=" << nonce
                          << "  peers=" << node.peerCount()
                          << "  size="  << data.size() << "B\n";
            }
        }
        VLOG("[Miner] Thread stopped.");
    });

    // ── CLI thread ────────────────────────────────────────────────────────
    std::thread cli([&]() { cliLoop(node, blockchain, chainMu); });
    cli.detach();

    node.start(); // blocks

    running = false;
    if (miner.joinable()) miner.join();
    return 0;
}
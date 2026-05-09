#include <atomic>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "core/blockchain.h"
#include "network/blockserialiser.h"
#include "network/node.h"
#include "util/logger.h"
#include "wallet/wallet.h"
#include "explorer/explorer.h"

using namespace veris::net;

static const std::string MINER_ADDR   = "veris-testnet-miner-v1";
static const std::string CHAIN_FILE   = "veris_chain.dat";
static const std::string WALLET_FILE  = "veris_wallet.dat";

// ── Seed nodes — add your friends' IPs here before distributing ───────────
// Format: { "ip", port }
static const std::vector<std::pair<std::string,uint16_t>> SEED_NODES = {
    // { "192.168.1.xx", 8344 },   // ← uncomment + fill in your friend's IP
};

// ── CLI ───────────────────────────────────────────────────────────────────
void cliLoop(Node& node, Blockchain& chain, std::mutex& chainMu) {
    std::string line;

    VLOG("┌────────────────────────────────────────────────────────┐");
    VLOG("│  VERIS CLI  — Phase 11 Mainnet                        │");
    VLOG("│                                                        │");
    VLOG("│  NETWORK                                               │");
    VLOG("│   connect <ip> <port>   dial a peer                   │");
    VLOG("│   peers                 list connections               │");
    VLOG("│   ping                  ping all peers                 │");
    VLOG("│                                                        │");
    VLOG("│  WALLET                                                │");
    VLOG("│   wallet new            generate key pair + address   │");
    VLOG("│   wallet show           display your wallet           │");
    VLOG("│                                                        │");
    VLOG("│  EXPLORER                                              │");
    VLOG("│   chain                 stats + last 10 blocks        │");
    VLOG("│   block <N>             show block #N                 │");
    VLOG("│   height                current chain height          │");
    VLOG("│   save                  force-save chain to disk      │");
    VLOG("│                                                        │");
    VLOG("│   quit                  shutdown + save               │");
    VLOG("└────────────────────────────────────────────────────────┘\n");

    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "connect") {
            std::string host; uint16_t port = Node::DEFAULT_PORT;
            iss >> host >> port;
            if (host.empty()) VLOG("Usage: connect <ip> <port>");
            else              node.connectTo(host, port);

        } else if (cmd == "peers") {
            node.printPeers();

        } else if (cmd == "ping") {
            node.broadcast(Message::makePing());

        } else if (cmd == "wallet") {
            std::string sub; iss >> sub;
            if (sub == "new") {
                try {
                    auto kp = veris::Wallet::generate();
                    veris::Wallet::print(kp);
                    if (veris::Wallet::save(kp, WALLET_FILE))
                        VLOG("[Wallet] ✅  Saved to " + WALLET_FILE);
                } catch (const std::exception& e) {
                    VLOG(std::string("[Wallet] ❌  ") + e.what());
                }
            } else if (sub == "show") {
                if (veris::Wallet::exists(WALLET_FILE)) {
                    try {
                        auto kp = veris::Wallet::load(WALLET_FILE);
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

        } else if (cmd == "chain") {
            std::lock_guard<std::mutex> lock(chainMu);
            veris::Explorer::printChainStats(chain);
            veris::Explorer::printRecentBlocks(chain, 10);

        } else if (cmd == "block") {
            uint32_t h = 0;
            if (!(iss >> h)) VLOG("Usage: block <height>");
            else {
                std::lock_guard<std::mutex> lock(chainMu);
                veris::Explorer::printBlock(chain, h);
            }

        } else if (cmd == "height") {
            std::lock_guard<std::mutex> lock(chainMu);
            std::cout << "[Chain] height=" << chain.height()
                      << "  supply=" << chain.totalSupply() << " μVRS\n";

        } else if (cmd == "save") {
            std::lock_guard<std::mutex> lock(chainMu);
            if (chain.saveChain(CHAIN_FILE))
                VLOG("[Chain] ✅  Saved " + std::to_string(chain.height()) + " blocks");
            else
                VLOG("[Chain] ❌  Save failed");

        } else if (cmd == "quit" || cmd == "exit") {
            VLOG("[Node] Saving chain before shutdown...");
            {
                std::lock_guard<std::mutex> lock(chainMu);
                chain.saveChain(CHAIN_FILE);
            }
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

    VLOG("╔══════════════════════════════════════════════════════════╗");
    VLOG("║        VERIS NETWORK (VRS) — MAINNET NODE               ║");
    VLOG("║        Phase 11: Persistent Chain + Seed Peers          ║");
    VLOG("╚══════════════════════════════════════════════════════════╝\n");

    Blockchain blockchain(MINER_ADDR);
    Node       node(port);
    std::mutex chainMu;

    // ── Load existing chain from disk ─────────────────────────────────────
    {
        std::lock_guard<std::mutex> lock(chainMu);
        if (blockchain.loadChain(CHAIN_FILE)) {
            node.setChainHeight(blockchain.height());
            VLOG("[Chain] ▶  Resuming from block " +
                 std::to_string(blockchain.height()));
        } else {
            VLOG("[Chain] ▶  No chain file — starting fresh");
        }
    }

    // ── Wire network blocks into blockchain ───────────────────────────────
    node.setOnNetworkBlock([&blockchain, &chainMu](const std::string& data) {
        try {
            MinedBlock block = BlockSerialiser::deserialise(data);
            if (!BlockSerialiser::verifyPoW(block)) {
                VLOG("[Main] ❌  PoW failed — rejected");
                return;
            }
            std::lock_guard<std::mutex> lock(chainMu);
            if (blockchain.addBlockFromNetwork(block))
                blockchain.saveChain(CHAIN_FILE); // persist immediately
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

                // Save every block — the chain is now permanent
                blockchain.saveChain(CHAIN_FILE);
            }

            node.setChainHeight(newHeight);
            node.onBlockMined(data);

            {
                std::lock_guard<std::mutex> lock(veris::logMutex());
                std::cout << "[Miner] ✅  Block " << newHeight
                          << "  nonce=" << nonce
                          << "  peers=" << node.peerCount()
                          << "  size="  << data.size() << "B"
                          << "  💾saved\n";
            }
        }
        VLOG("[Miner] Thread stopped.");
    });

    // ── Auto-connect to seed nodes ────────────────────────────────────────
    if (!SEED_NODES.empty()) {
        std::thread seeder([&node]() {
            std::this_thread::sleep_for(std::chrono::seconds(3)); // let server start
            for (const auto& [ip, p] : SEED_NODES) {
                VLOG("[Seed] Connecting to " + ip + ":" + std::to_string(p));
                node.connectTo(ip, p);
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
        });
        seeder.detach();
    }

    // ── CLI + main loop ───────────────────────────────────────────────────
    std::thread cli([&]() { cliLoop(node, blockchain, chainMu); });
    cli.detach();

    node.start(); // blocks on io_context

    running = false;
    if (miner.joinable()) miner.join();
    return 0;
}
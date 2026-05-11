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

static const std::string MINER_ADDR   = "VRSfc58620a3ea01ec3b9e33b2c91a3bcb62ea4c890";
static const std::string CHAIN_FILE   = "veris_chain.dat";
static const std::string WALLET_FILE  = "veris_wallet.dat";

// ── Initial peer list to boostrap the Veris Network ───────────
static const std::vector<std::pair<std::string,uint16_t>> SEED_NODES = {
    // { "127.0.0.1", 8344 }, // Local testing example
};

// ── CLI ───────────────────────────────────────────────────────────────────
void cliLoop(Node& node, Blockchain& chain, std::mutex& chainMu) {
    std::string line;

    VLOG("┌────────────────────────────────────────────────────────┐");
    VLOG("│  VERIS CLI — Phase 11 Mainnet                         │");
    VLOG("│                                                        │");
    VLOG("│  COMMANDS: connect <ip> <port>, peers, ping, chain,    │");
    VLOG("│            wallet show, wallet new, quit               │");
    VLOG("└────────────────────────────────────────────────────────┘\n");

    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "connect") {
            std::string host; uint16_t p = Node::DEFAULT_PORT;
            if (!(iss >> host)) {
                VLOG("Usage: connect <ip> [port]");
                continue;
            }
            if (iss >> p) {} // Optional custom port
            node.connectTo(host, p);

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
                        VLOG("[Wallet] ✅ Saved to " + WALLET_FILE);
                } catch (const std::exception& e) { VLOG(std::string("[Wallet] ❌ ") + e.what()); }
            } else if (sub == "show") {
                if (veris::Wallet::exists(WALLET_FILE)) {
                    auto kp = veris::Wallet::load(WALLET_FILE);
                    veris::Wallet::print(kp);
                } else { VLOG("[Wallet] No wallet found. Type: wallet new"); }
            }

        } else if (cmd == "chain") {
            std::lock_guard<std::mutex> lock(chainMu);
            veris::Explorer::printChainStats(chain);

        } else if (cmd == "quit" || cmd == "exit") {
            node.stop();
            break;
        }
    }
}

int main(int argc, char* argv[]) {
    // FIXED: Safe port parsing to prevent std::invalid_argument crash
    uint16_t port = Node::DEFAULT_PORT;
    if (argc > 1) {
        try {
            port = static_cast<uint16_t>(std::stoi(argv[1]));
        } catch (...) {
            VLOG("[Main] ⚠ Invalid port argument. Defaulting to 8344.");
            port = Node::DEFAULT_PORT;
        }
    }

    VLOG("╔══════════════════════════════════════════════════════════╗");
    VLOG("║        VERIS NETWORK (VRS) — MAINNET NODE               ║");
    VLOG("║        Phase 11: Persistent Chain + Seed Peers          ║");
    VLOG("╚══════════════════════════════════════════════════════════╝\n");

    Blockchain blockchain(MINER_ADDR);
    Node       node(port);
    std::mutex chainMu;

    // Load chain
    {
        std::lock_guard<std::mutex> lock(chainMu);
        if (blockchain.loadChain(CHAIN_FILE)) {
            node.setChainHeight(blockchain.height());
            VLOG("[Chain] ▶ Resuming from block " + std::to_string(blockchain.height()));
        }
    }

    // Wire Network
    node.setOnNetworkBlock([&blockchain, &chainMu](const std::string& data) {
        try {
            MinedBlock block = BlockSerialiser::deserialise(data);
            std::lock_guard<std::mutex> lock(chainMu);
            if (blockchain.addBlockFromNetwork(block)) blockchain.saveChain(CHAIN_FILE);
        } catch (...) {}
    });

    std::atomic<bool> running{ true };
    std::thread miner([&]() {
        while (running) {
            std::this_thread::sleep_for(std::chrono::seconds(10)); // Slow mining for test
            std::lock_guard<std::mutex> lock(chainMu);
            blockchain.addBlock(MINER_ADDR);
            blockchain.saveChain(CHAIN_FILE);
            node.onBlockMined(BlockSerialiser::serialise(blockchain.blockAt(blockchain.height()-1)));
        }
    });

    if (!SEED_NODES.empty()) {
        std::thread seeder([&node]() {
            std::this_thread::sleep_for(std::chrono::seconds(2));
            for (const auto& [ip, p] : SEED_NODES) node.connectTo(ip, p);
        });
        seeder.detach();
    }

    std::thread cli([&]() { cliLoop(node, blockchain, chainMu); });
    cli.detach();

    node.start();
    running = false;
    if (miner.joinable()) miner.join();
    return 0;
}

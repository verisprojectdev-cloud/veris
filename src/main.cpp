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

void cliLoop(Node& node, const Blockchain& chain) {
    std::string line;
    std::cout << "VERIS CLI Ready\n";
    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string cmd; iss >> cmd;

        if (cmd == "connect") {
            std::string host; uint16_t port = Node::DEFAULT_PORT;
            iss >> host >> port;
            node.connectTo(host, port);
        } else if (cmd == "height") {
            std::cout << "Height: " << chain.height() << "\n";
        } else if (cmd == "quit") {
            node.stop(); break;
        }
    }
}

int main(int argc, char* argv[]) {
    uint16_t port = (argc > 1) ? static_cast<uint16_t>(std::stoi(argv[1])) : Node::DEFAULT_PORT;

    Blockchain blockchain(MINER_ADDR);
    Node node(port);
    std::mutex chainMu;

    node.setOnNetworkBlock([&blockchain, &chainMu](const std::string& data) {
        try {
            MinedBlock block = BlockSerialiser::deserialise(data);
            if (!BlockSerialiser::verifyPoW(block)) return;

            std::lock_guard<std::mutex> lock(chainMu);
            blockchain.addBlockFromNetwork(block); // Matches blockchain.h name
        } catch (...) {}
    });

    std::atomic<bool> running{ true };
    std::thread miner([&]() {
        while (running) {
            std::string serialisedBlock;
            size_t newHeight = 0;
            {
                std::lock_guard<std::mutex> lock(chainMu);
                blockchain.addBlock(MINER_ADDR);
                newHeight = blockchain.height();
                serialisedBlock = BlockSerialiser::serialise(blockchain.blockAt(newHeight - 1));
            }
            node.setChainHeight(newHeight);
            node.onBlockMined(serialisedBlock);
        }
    });

    std::thread cli([&]() { cliLoop(node, blockchain); });
    cli.detach();

    node.start();
    running = false;
    if (miner.joinable()) miner.join();

    return 0;
}
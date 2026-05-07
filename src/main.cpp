#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#include "network/node.h"

// Phase 9 will add:
//   #include "core/blockchain.h"
//   #include "core/miner.h"
// Only include them once we wire the mining loop.

using namespace veris::net;

void cliLoop(Node& node) {
    std::string line;
    std::cout
        << "┌────────────────────────────────────────────┐\n"
        << "│  VERIS CLI  — Phase 8 Complete             │\n"
        << "│  connect <ip> <port>  dial a peer          │\n"
        << "│  peers                list connections     │\n"
        << "│  ping                 ping all peers       │\n"
        << "│  height               show chain height    │\n"
        << "│  quit                 shutdown node        │\n"
        << "└────────────────────────────────────────────┘\n\n";

    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "connect") {
            std::string host;
            uint16_t port = Node::DEFAULT_PORT;
            iss >> host >> port;
            if (host.empty()) std::cout << "Usage: connect <ip> <port>\n";
            else              node.connectTo(host, port);

        } else if (cmd == "peers") {
            node.printPeers();

        } else if (cmd == "ping") {
            std::cout << "[CLI] Pinging " << node.peerCount() << " peer(s)\n";
            node.broadcast(Message::makePing());

        } else if (cmd == "height") {
            std::cout << "[CLI] Chain height: " << node.chainHeight() << "\n";

        } else if (cmd == "quit" || cmd == "exit") {
            node.stop();
            break;

        } else {
            std::cout << "Unknown command: " << cmd << "\n";
        }
    }
}

int main(int argc, char* argv[]) {
    // Run two nodes on same machine:
    // Terminal 1: ./build/veris
    // Terminal 2: ./build/veris 8345
    uint16_t port = (argc > 1)
                  ? static_cast<uint16_t>(std::stoi(argv[1]))
                  : Node::DEFAULT_PORT;

    std::cout << "VERIS NETWORK (VRS) — Phase 8 Complete\n"
              << "=======================================\n\n";

    Node node(port);

    // CLI runs on background thread — node.start() blocks main thread
    std::thread cli([&node]() { cliLoop(node); });
    cli.detach();

    node.start(); // ← blocks here until stop()
    return 0;
}
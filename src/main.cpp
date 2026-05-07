#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#include "network/node.h"

using namespace veris::net;

// ── CLI — runs on a background thread ────────────────────────────────────
// Posts all network commands to io_context via Node::connectTo/broadcast
// so sockets are always touched on one thread (no data races)
void cliLoop(Node& node) {
    std::string line;

    std::cout << "┌─────────────────────────────────────────────┐\n";
    std::cout << "│  VERIS CLI                                  │\n";
    std::cout << "│  connect <ip> <port>  — dial a peer         │\n";
    std::cout << "│  peers                — list connections     │\n";
    std::cout << "│  ping                 — ping all peers       │\n";
    std::cout << "│  quit                 — shutdown node        │\n";
    std::cout << "└─────────────────────────────────────────────┘\n\n";

    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "connect") {
            std::string host;
            uint16_t    port = Node::DEFAULT_PORT;
            iss >> host >> port;
            if (host.empty()) {
                std::cout << "Usage: connect <ip> <port>\n";
            } else {
                node.connectTo(host, port);
            }

        } else if (cmd == "peers") {
            node.printPeers();

        } else if (cmd == "ping") {
            std::cout << "[CLI] Pinging " << node.peerCount() << " peer(s)...\n";
            node.broadcast(Message::makePing());

        } else if (cmd == "quit" || cmd == "exit") {
            node.stop();
            break;

        } else {
            std::cout << "Unknown command: '" << cmd << "'\n";
        }
    }
}

int main(int argc, char* argv[]) {
    // ./build/veris          → port 8344 (default)
    // ./build/veris 8345     → port 8345 (for second node on same machine)
    uint16_t port = (argc > 1)
                  ? static_cast<uint16_t>(std::stoi(argv[1]))
                  : Node::DEFAULT_PORT;

    std::cout << "VERIS NETWORK (VRS) — Phase 8: P2P Complete\n";
    std::cout << "=============================================\n";

    Node node(port);

    // CLI on background thread — node.start() blocks main thread on io_.run()
    std::thread cli([&node]() { cliLoop(node); });
    cli.detach();

    node.start(); // <-- blocks here until stop() is called
    return 0;
}
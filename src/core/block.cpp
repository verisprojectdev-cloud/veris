// Veris Network (VRS)
// block.cpp — Block header hashing and display

#include "block.h"
#include <iostream>
#include <iomanip>
#include <ctime>

Hash256 hashBlockHeader(const BlockHeader& header) {
    const uint8_t* data = reinterpret_cast<const uint8_t*>(&header);
    return sha256d(data, sizeof(BlockHeader));
}

void printBlockHeader(const BlockHeader& header) {
    Hash256 block_hash = hashBlockHeader(header);

    std::cout << "\n";
    std::cout << "┌─────────────────────────────────────────┐\n";
    std::cout << "│       VERIS BLOCK HEADER                │\n";
    std::cout << "└─────────────────────────────────────────┘\n";
    std::cout << std::dec;
    std::cout << "Version   : " << header.version   << "\n";
    std::cout << "Timestamp : " << header.timestamp << "\n";
    std::cout << "Bits      : 0x" << std::hex
              << header.bits << std::dec << "\n";
    std::cout << "Nonce     : " << header.nonce     << "\n";

    std::cout << "Prev Hash : ";
    for (int i = 0; i < 32; i++)
        std::cout << std::hex << std::setw(2)
                  << std::setfill('0') << (int)header.prev_hash[i];
    std::cout << std::dec << "\n";

    std::cout << "Block Hash: " << toHex(block_hash) << "\n";
    std::cout << "Size      : " << sizeof(BlockHeader) << " bytes\n\n";
}
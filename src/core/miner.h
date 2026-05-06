// Veris Network (VRS)
// miner.h — Proof of Work mining engine

#pragma once
#include "block.h"

// Expand compact 'bits' field into a 32-byte target array
void bitsToTarget(uint32_t bits, uint8_t target[32]);

// Returns true if hash is less than target (valid PoW)
bool meetsTarget(const Hash256& hash, const uint8_t target[32]);

// Grind nonces until a valid hash is found. Returns winning nonce.
uint32_t mineBlock(BlockHeader& header);
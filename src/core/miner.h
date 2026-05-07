// Veris Network (VRS)
// miner.h — Proof of Work + Difficulty Adjustment Algorithm

#pragma once
#include "block.h"

// ── PoW constants ─────────────────────────────────────────────
static constexpr uint32_t DAA_WINDOW      = 480;
static constexpr int64_t  TARGET_SECONDS  = 60;
static constexpr int64_t  EXPECTED_WINDOW = DAA_WINDOW * TARGET_SECONDS;
static constexpr double   CLAMP_MIN       = 0.25;
static constexpr double   CLAMP_MAX       = 4.0;

// ── PoW functions ─────────────────────────────────────────────
void     bitsToTarget   (uint32_t bits, uint8_t target[32]);
bool     meetsTarget    (const Hash256& hash, const uint8_t target[32]);
uint32_t mineBlock      (BlockHeader& header);

// ── DAA functions ─────────────────────────────────────────────

// Core formula: new_bits = f(old_bits, actual_time)
// Clamp ratio to [0.25, 4.0] — Nigerian Grid Shock Absorber
uint32_t recalibrateBits(uint32_t old_bits,
                          int64_t actual_window_seconds);

// Human-readable difficulty relative to genesis
double   getDifficulty  (uint32_t bits);

// Print a full DAA report for one window
void     printDAA       (const std::string& scenario,
                          uint32_t old_bits,
                          int64_t  actual_seconds,
                          uint32_t new_bits);
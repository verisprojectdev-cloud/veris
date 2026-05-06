// Veris Network (VRS)
// main.cpp — Phase 4: UTXO Transaction Model

#include <iostream>
#include "crypto/hash.h"
#include "core/transaction.h"
#include "core/utxo.h"

int main() {
    std::cout << "==========================================\n";
    std::cout << "  VERIS NETWORK (VRS) — Phase 4: UTXO    \n";
    std::cout << "==========================================\n";

    UTXOSet utxos;
    const std::string MINER = "VERIS_FOUNDER";
    const std::string ALICE = "ALICE_ADDRESS";

    // ── Block 0: Genesis coinbase ─────────────────────────
    std::cout << "\n======= BLOCK 0: GENESIS =======\n";
    Transaction cb0 = makeCoinbase(0, MINER);
    printTx(cb0, "Coinbase — 20 VRS born");
    utxos.add(cb0);
    utxos.print();

    // ── Block 1: Mine + send 5 VRS to Alice ──────────────
    std::cout << "======= BLOCK 1 =======\n";

    // Block 1 coinbase
    Transaction cb1 = makeCoinbase(1, MINER);
    printTx(cb1, "Coinbase — another 20 VRS");

    // Spend Block 0's coinbase: send 5 VRS to Alice
    OutPoint spend_op;
    spend_op.tx_hash = cb0.txid();
    spend_op.index   = 0;

    std::cout << "\n── Spending Block 0 coinbase ────────────\n";
    std::cout << "UTXO exists : "
              << (utxos.exists(spend_op) ? "YES ✓" : "NO ✗") << "\n";
    std::cout << "Balance     : "
              << utxos.getValue(spend_op) << " μVRS  ("
              << (utxos.getValue(spend_op) / 100000000.0)
              << " VRS)\n";

    // Build send transaction
    Transaction send_tx;
    send_tx.version  = 1;
    send_tx.locktime = 0;

    TxInput in;
    in.prev_out  = spend_op;
    in.script_sig = "SIG:VERIS_FOUNDER[ecdsa_phase6]";
    in.sequence  = 0xFFFFFFFF;
    send_tx.inputs.push_back(in);

    // Output 0: 5 VRS → Alice
    TxOutput to_alice;
    to_alice.value         = 5LL * COIN;
    to_alice.script_pubkey = "PAY:" + ALICE;
    send_tx.outputs.push_back(to_alice);

    // Output 1: change (15 VRS - fee) → back to founder
    TxOutput change;
    change.value         = 15LL * COIN - MIN_RELAY_FEE;
    change.script_pubkey = "PAY:" + MINER;
    send_tx.outputs.push_back(change);

    printTx(send_tx, "Send 5 VRS to Alice");

    // Apply to UTXO set
    utxos.spend(spend_op);   // Block 0 coinbase → SPENT
    utxos.add(send_tx);      // Two new UTXOs created
    utxos.add(cb1);          // Block 1 coinbase → UNSPENT

    utxos.print();

    // ── Block 2: Alice spends her 5 VRS ──────────────────
    std::cout << "======= BLOCK 2 =======\n";

    Transaction cb2 = makeCoinbase(2, MINER);
    printTx(cb2, "Coinbase — another 20 VRS");

    // Alice spends her 5 VRS
    OutPoint alice_utxo;
    alice_utxo.tx_hash = send_tx.txid();
    alice_utxo.index   = 0;

    std::cout << "\n── Alice spends her 5 VRS ───────────────\n";
    std::cout << "Alice UTXO  : "
              << (utxos.exists(alice_utxo) ? "EXISTS ✓" : "MISSING ✗")
              << "\n";

    Transaction alice_tx;
    alice_tx.version  = 1;
    alice_tx.locktime = 0;

    TxInput alice_in;
    alice_in.prev_out  = alice_utxo;
    alice_in.script_sig = "SIG:ALICE[ecdsa_phase6]";
    alice_in.sequence  = 0xFFFFFFFF;
    alice_tx.inputs.push_back(alice_in);

    TxOutput alice_out;
    alice_out.value         = 5LL * COIN - MIN_RELAY_FEE;
    alice_out.script_pubkey = "PAY:BOB_ADDRESS";
    alice_tx.outputs.push_back(alice_out);

    printTx(alice_tx, "Alice sends ~5 VRS to Bob");

    utxos.spend(alice_utxo);
    utxos.add(alice_tx);
    utxos.add(cb2);

    utxos.print();

    // ── Final summary ─────────────────────────────────────
    std::cout << "==========================================\n";
    std::cout << "Blocks simulated : 3\n";
    std::cout << "UTXOs remaining  : " << utxos.size() << "\n";
    std::cout << "Total VRS supply : "
              << (utxos.totalSupply() / 100000000.0)
              << " VRS\n\n";
    std::cout << "UTXO model: operational\n";
    std::cout << "Coins flow. Dust enforced. Fees calculated.\n";
    std::cout << "Phase 4 complete.\n\n";

    return 0;
}
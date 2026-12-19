#pragma once
#include "types.h"
#include <cstdio>
#include <cstdint>
#include <random>

SC_MODULE(Sequencer){
    sc_core::sc_port<sc_core::sc_fifo_out_if<FifoTxn>>txn_out;

    int total_sent = 0;
    bool done = false;

    SC_HAS_PROCESS(Sequencer);

    explicit Sequencer(sc_core::sc_module_name name, uint32_t seed = 1u)
        : sc_core::sc_module(name)
        , seed_(seed)
        , rng_(seed) {
        SC_THREAD(main_seq);
    }

    void set_seed(uint32_t seed) {
        seed_ = seed;
        rng_.seed(seed);
    }

    uint32_t seed() const { return seed_; }

private:
    uint32_t seed_ = 1u;
    std::mt19937 rng_;

    void send(bool wr, bool rd, uint8_t data){
        FifoTxn ff;
        ff.rd = rd;
        ff.wr = wr;
        ff.data = data;
        txn_out->write(ff);
        ++total_sent;        
    }

    void main_seq(){
        // 1. Sanity: single write, then single read
        send(true, false, 0x5A);
        send(false, true, 0x00);

        // 2. Boundary: fill past depth 16 (full + 1 overflow attempt)
        for (uint8_t i = 0; i < 4; ++i) {
            send(true, false, static_cast<uint8_t>(0x10u + i));
        }

        // 3. Boundary: drain past empty (empty + 1 underflow attempt)
        for (int i = 0; i < 4; ++i) {
            send(false, true, 0x00);
        }

        std::uniform_int_distribution<uint32_t> data_dist(0u, 255u);
        std::bernoulli_distribution wr_dist(0.55);
        std::bernoulli_distribution rd_dist(0.45);

        constexpr int kRandomTxns = 128;
        for (int i = 0; i < kRandomTxns; ++i) {
            const bool wr = wr_dist(rng_);
            const bool rd = rd_dist(rng_);
            const uint8_t data = static_cast<uint8_t>(data_dist(rng_));
            send(wr, rd, data);
        }

        // 5. Trailing idles so the pipeline can drain cleanly
        for (int i = 0; i < 32; ++i) {
            send(false, false, 0x00);
        }

        done = true;
    }

};
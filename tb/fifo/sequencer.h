#pragma once
#include "types.h"
#include <cstdio>
#include <cstdint>
#include <random>

SC_MODULE(Sequencer){
    sc_core::sc_port<sc_core::sc_fifo_out_if<FifoTxn>>txn_out;

    int total_sent = 0;
    bool done = false;

    SC_CTOR(Sequencer){
            SC_THREAD(run);
    }


    void send(bool wr, bool rd, uint8_t data){
        FifoTxn ff;
        ff.rd = rd;
        ff.wr = wr;
        ff.data = data;
        txn_out->write(ff);
        ++total_sent;        
    }

    void run(){
        // 1. Sanity: single write, then single read
        send(true, false, 0x5A);
        send(false, true, 0x00);

        // 2. Boundary: fill past depth 16 (full + 1 overflow attempt)
        for (int i = 0; i < 17; ++i) {
            send(true, false, static_cast<uint8_t>(0x10 + i));
        }

        // 3. Boundary: drain past empty (empty + 1 underflow attempt)
        for (int i = 0; i < 17; ++i) {
            send(false, true, 0x00);
        }

        // 4. Stress: seeded pseudo-random mix of wr, rd, simultaneous r/w, and idle
        std::mt19937 rng(42);
        for (int i = 0; i < 200; ++i) {
            const uint32_t r = rng();
            const bool wr = (r & 0x1) != 0;
            const bool rd = ((r >> 1) & 0x1) != 0;
            const uint8_t data = static_cast<uint8_t>((r >> 8) & 0xFF);
            send(wr, rd, data);
        }

        // 5. Trailing idles so the pipeline can drain cleanly
        for (int i = 0; i < 4; ++i) {
            send(false, false, 0x00);
        }

        done = true;
    }

};
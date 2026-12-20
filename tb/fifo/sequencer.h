#pragma once
#include "types.h"
#include "../common/randgen.h"
#include <cstdio>
#include <cstdint>

SC_MODULE(Sequencer) {
    sc_core::sc_port<sc_core::sc_fifo_out_if<FifoTxn>> txn_out;

    int total_sent = 0;
    bool done = false;

    SC_HAS_PROCESS(Sequencer);

    explicit Sequencer(sc_core::sc_module_name name,
                       uint32_t seed = 1u,
                       ScenarioId scenario = ScenarioId::Balanced,
                       uint32_t random_cycles = 128u)
        : sc_core::sc_module(name)
        , seed_(seed)
        , scenario_(scenario)
        , random_cycles_(random_cycles)
        , gen_(seed) {
        SC_THREAD(main_seq);
    }

    void set_seed(uint32_t seed) {
        seed_ = seed;
        gen_ = randgen(seed);
    }

    void set_scenario(ScenarioId scenario) { scenario_ = scenario; }
    uint32_t seed() const { return seed_; }

private:
    uint32_t seed_ = 1u;
    ScenarioId scenario_ = ScenarioId::Balanced;
    uint32_t random_cycles_ = 128u;
    randgen gen_;

    void send(bool wr, bool rd, uint8_t data) {
        FifoTxn ff;
        ff.rd = rd;
        ff.wr = wr;
        ff.data = data;
        txn_out->write(ff);
        ++total_sent;
    }

    void main_seq() {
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

        // 4. Weighted scenario stimulus
        gen_.reset_history();
        for (uint32_t i = 0; i < random_cycles_; ++i) {
            const ScenarioWeights w = weights_for(scenario_, i, random_cycles_);
            gen_.set_weights(w.wr_pct, w.rd_pct, w.gate_rd_on_wr);
            if (w.trigger_reset) {
                gen_.reset_history();
            }
            const auto step = gen_.next();
            send(step.wr, step.rd, step.data);
        }

        // 5. Trailing idles so the pipeline can drain cleanly
        for (int i = 0; i < 32; ++i) {
            send(false, false, 0x00);
        }

        done = true;
    }
};

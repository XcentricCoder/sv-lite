#pragma once

#include <cstdint>
#include <random>
#include <string>

enum class ScenarioId {
    Balanced,
    FillThenDrain,
    BurstWrite,
    PingPong,
    ResetStorm
};

struct ScenarioWeights{
    int wr_pct = 50;
    int rd_pct = 50;
    bool gate_rd_on_wr = false;
    bool trigger_reset = false;

};


struct Step{
    bool wr = false;
    bool rd = false;
    uint8_t data = 0;
    bool reset_pulse = false;
};


class randgen{
    public:
    explicit randgen(uint32_t seed) : rng_(seed) {}

    void set_weights(int wr_pct, int rd_pct, bool gate_rd_on_wr = false){
        wr_pct_ =wr_pct;
        rd_pct_ = rd_pct;
        gate_rd_on_wr_ = gate_rd_on_wr;
    }

    struct Step {
        bool wr = false;
        bool rd = false;
        uint8_t data = 0;
    };

    Step next(){
        Step s{};
        const bool wr_hit = (wr_pct_ > 0) &&(pct() <wr_pct_);
        bool rd_hit = (rd_pct_ > 0) &&(pct() < rd_pct_);
        if(gate_rd_on_wr_ && !has_written_before_){
            rd_hit = false;
        }

        s.wr = wr_hit;
        s.rd = rd_hit;
        s.data = static_cast<uint8_t>(rng_() & 0xFFu);
        if(s.wr) has_written_before_ = true;
        return s;

    }

    void reset_history() { has_written_before_ = false; }

    private:
    int pct(){
        return  static_cast<int>(rng_() % 100);
    }

    std::mt19937 rng_;
    int wr_pct_ = 50;
    int rd_pct_ = 50;
    bool gate_rd_on_wr_ = false;
    bool has_written_before_ = false;

};

inline ScenarioId parse_scenario(const std::string& name){
    if(name == "fill_then_drain") return ScenarioId::FillThenDrain;
    if(name == "burst_write") return ScenarioId::BurstWrite;
    if(name == "ping_pong") return ScenarioId::PingPong;
    if(name == "reset_storm") return ScenarioId::ResetStorm;
    return ScenarioId::Balanced;
}

inline ScenarioWeights weights_for(ScenarioId id, uint32_t cycles, uint32_t total_cycles){
    switch(id){
        case ScenarioId::FillThenDrain:
            if(cycles < total_cycles/2) return {90, 10, false, false};
            return {10, 90, false, false};  

        case ScenarioId::BurstWrite:{
            const uint32_t  phase = cycles % 40;
            if(phase < 20) return {100, 0, false, false};
            return {0, 100, false, false};
        }
        case ScenarioId::PingPong:
            return {50, 50, true, false};

        case ScenarioId::ResetStorm:{
            const bool pulse = (cycles > 0 && (cycles % 60 == 0));
            return {70, 30, false, pulse};
        }

        case ScenarioId::Balanced:
        default:
            return {50, 50, false, false};
    }
}


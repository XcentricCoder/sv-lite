#include "dut/fifo.h"
#include "tb/common/randgen.h"
#include "tb/fifo/driver.h"
#include "tb/fifo/monitor.h"
#include "tb/fifo/scoreboard.h"
#include "tb/fifo/sequencer.h"
#include "tb/fifo/types.h"


#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <string_view>
#include <systemc>

namespace {

bool parse_u32(std::string_view text, uint32_t& out) {
    if (text.empty()) return false;
    for (unsigned char ch : text) {
        if (!std::isdigit(ch)) return false;
    }
    char* end = nullptr;
    std::string buf(text);
    const unsigned long val = std::strtoul(buf.c_str(), &end, 10);
    if (end == buf.c_str() || *end != '\0' || val > 0xFFFFFFFFul) return false;
    out = static_cast<uint32_t>(val);
    return true;
}

uint32_t random_seed_u32() {
    std::random_device rd;
    uint32_t s = rd();
    if (s == 0u) s = 0x9E3779B9u;
    return s;
}

bool parse_seed_token(std::string_view token, uint32_t& out) {
    if (token == "random") {
        out = random_seed_u32();
        return true;
    }
    return parse_u32(token, out);
}

struct CliConfig {
    uint32_t seed = 1u;
    std::string test_name = "balanced";
    uint32_t cycles = 128u;
};

CliConfig parse_cli(int argc, char* argv[]) {
    CliConfig cfg{};
    bool seed_set = false;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        constexpr std::string_view kSeedEq = "--seed=";
        constexpr std::string_view kTestEq = "--test=";
        constexpr std::string_view kCyclesEq = "--cycles=";

        if (arg.rfind(kSeedEq, 0) == 0) {
            seed_set = parse_seed_token(arg.substr(kSeedEq.size()), cfg.seed) || seed_set;
        } else if (arg == "--seed" && (i + 1) < argc) {
            seed_set = parse_seed_token(argv[++i], cfg.seed) || seed_set;
        } else if (arg.rfind(kTestEq, 0) == 0) {
            cfg.test_name = std::string(arg.substr(kTestEq.size()));
        } else if (arg == "--test" && (i + 1) < argc) {
            cfg.test_name = argv[++i];
        } else if (arg.rfind(kCyclesEq, 0) == 0) {
            uint32_t parsed = 0;
            if (parse_u32(arg.substr(kCyclesEq.size()), parsed) && parsed > 0u) {
                cfg.cycles = parsed;
            }
        } else if (arg == "--cycles" && (i + 1) < argc) {
            uint32_t parsed = 0;
            if (parse_u32(argv[++i], parsed) && parsed > 0u) {
                cfg.cycles = parsed;
            }
        }
    }

    if (!seed_set) {
        if (const char* env_seed = std::getenv("SV_LITE_SEED"); env_seed && *env_seed) {
            uint32_t parsed = 0;
            if (parse_seed_token(env_seed, parsed)) {
                cfg.seed = parsed;
            }
        }
    }

    return cfg;
}

}

int sc_main(int argc, char* argv[]){
 const CliConfig cfg = parse_cli(argc, argv);
    const ScenarioId scenario = parse_scenario(cfg.test_name);

    sc_core::sc_clock clk("clk", 10, sc_core::SC_NS);
    sc_core::sc_signal<bool> rst_n("rst_n");
    sc_core::sc_signal<bool> wr_en("wr_en");
    sc_core::sc_signal<bool> rd_en("rd_en");
    sc_core::sc_signal<bool> full("full");
    sc_core::sc_signal<bool> empty("empty");
    sc_core::sc_signal<sc_dt::sc_uint<8>> wr_data("wr_data");
    sc_core::sc_signal<sc_dt::sc_uint<8>> rd_data("rd_data");

    FifoIf vif{clk, rst_n, wr_en, rd_en, full, empty, wr_data, rd_data};

    // Keep FIFO depth comfortably above (42 + cycles) if Sequencer can outrun Driver
    const int txn_depth = static_cast<int>(cfg.cycles) + 128;
    sc_core::sc_fifo<FifoTxn> txn_fifo("txn_fifo", txn_depth);
    sc_core::sc_fifo<Sample> mon_fifo("mon_fifo", txn_depth);

    Fifo dut("dut");
    Sequencer seq("seq", cfg.seed, scenario, cfg.cycles);
    Driver drv("drv", vif);
    Monitor mon("mon", vif);
    Scoreboard sb("sb");

    seq.txn_out(txn_fifo);
    drv.txn_in(txn_fifo);
    mon.sample_out(mon_fifo);
    sb.sample_in(mon_fifo);

    dut.clk(clk);
    dut.rst_n(rst_n);
    dut.wr_en(wr_en);
    dut.rd_en(rd_en);
    dut.wr_data(wr_data);
    dut.rd_data(rd_data);
    dut.full(full);
    dut.empty(empty);

    // Reset
    rst_n.write(false);
    sc_core::sc_start(25, sc_core::SC_NS);
    rst_n.write(true);

    // Run until Sequencer finishes (with timeout guard)
    const sc_core::sc_time step(10, sc_core::SC_NS);
    const sc_core::sc_time computed_max =
        sc_core::sc_time(static_cast<double>(cfg.cycles + 256u) * 20.0, sc_core::SC_NS);
    const sc_core::sc_time floor_max(20, sc_core::SC_US);
    const sc_core::sc_time max_step = (computed_max > floor_max) ? computed_max : floor_max;

    while ((!seq.done || txn_fifo.num_available() > 0 || drv.total_driven < seq.total_sent) && sc_core::sc_time_stamp() < max_step) {
        sc_core::sc_start(step);
    }

    // Flush Monitor -> Scoreboard pipeline (registered rd_data takes +1 cycle)
    for (int i = 0; i < 32; ++i) {
        sc_core::sc_start(step);
    }

    const bool timed_out =
        !seq.done || txn_fifo.num_available() > 0 || drv.total_driven < seq.total_sent;
    if (sc_core::sc_get_status() != sc_core::SC_STOPPED) {
        sc_core::sc_stop();
    }

    std::printf("[TB_LAYERED] seed=%u test=%s cycles=%u time=%s sent=%d driven=%d pending_txn=%d " "samples=%d reads_checked=%d errors=%d timed_out=%s\n",
        cfg.seed, cfg.test_name.c_str(), cfg.cycles,
        sc_core::sc_time_stamp().to_string().c_str(),
        seq.total_sent, drv.total_driven, txn_fifo.num_available(),
        sb.samples, sb.reads_checked, sb.errors, timed_out ? "true" : "false");

    if (timed_out || sb.errors != 0 || sb.samples == 0 || sb.reads_checked == 0) {
        std::fprintf(stderr, "[TB_LAYERED] FAIL\n");
        return 1;
    }

    std::printf("[TB_LAYERED] PASS\n");
    return 0;

}
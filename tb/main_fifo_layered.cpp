#include "dut/fifo.h"
#include "tb/fifo/driver.h"
#include "tb/fifo/monitor.h"
#include "tb/fifo/scoreboard.h"
#include "tb/fifo/sequencer.h"
#include "tb/fifo/types.h"

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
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

uint32_t resolve_seed(int argc, char* argv[], uint32_t fallback = 1u) {
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        constexpr std::string_view kPrefix = "--seed=";
        if (arg.rfind(kPrefix, 0) == 0) {
            uint32_t parsed = 0;
            if (parse_u32(arg.substr(kPrefix.size()), parsed)) return parsed;
        } else if (arg == "--seed" && (i + 1) < argc) {
            uint32_t parsed = 0;
            if (parse_u32(argv[++i], parsed)) return parsed;
        }
    }
    if (const char* env_seed = std::getenv("SV_LITE_SEED"); env_seed && *env_seed) {
        uint32_t parsed = 0;
        if (parse_u32(env_seed, parsed)) return parsed;
    }
    return fallback;
}

}

int sc_main(int argc, char* argv[]){
    const uint32_t seed = resolve_seed(argc, argv, 1u);

    sc_core::sc_clock clk("clk", 10, sc_core::SC_NS);
    sc_core::sc_signal<bool> rst_n("rst_n");
    sc_core::sc_signal<bool>wr_en("wr_en");
    sc_core::sc_signal<bool>rd_en("rd_en");
    sc_core::sc_signal<bool>full("full");
    sc_core::sc_signal<bool>empty("empty");
    sc_core::sc_signal<sc_dt::sc_uint<8>>wr_data("wr_data");
    sc_core::sc_signal<sc_dt::sc_uint<8>>rd_data("rd_data");


    FifoIf vif{clk, rst_n, wr_en, rd_en, full, empty, wr_data, rd_data};

    sc_core::sc_fifo<FifoTxn> txn_fifo("txn_fifo", 64);
    sc_core::sc_fifo<Sample> mon_fifo("mon_fifo", 64);


    Fifo dut("dut");
    Sequencer seq("seq", seed);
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
    const sc_core::sc_time max_step(20, sc_core::SC_US);
    while(!seq.done && sc_core::sc_time_stamp()<max_step){
        sc_core::sc_start(step);
    }

    sc_core::sc_start(200, sc_core::SC_NS);

    const bool timed_out = !seq.done;
    if(sc_core::sc_get_status() != sc_core::SC_STOPPED){
        sc_core::sc_stop();
    }


    std::printf("[TB_LAYERED] seed=%u sent=%d samples=%d reads_checked=%d errors=%d timed_out=%s\n",seed,seq.total_sent,sb.samples,sb.reads_checked,sb.errors,timed_out ?
     "true" : "false");

    if(timed_out || sb.errors != 0 || sb.samples == 0 || sb.reads_checked == 0){
        std::fprintf(stderr, "[TB_LAYERED] FAIL\n");
        return 1;
    }


    std::printf("[TB_LAYERED] PASS\n");
    return 0;

}
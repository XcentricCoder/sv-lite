#include "../dut/fifo.h"
#include <cstdio>

#define CHECK(c,msg) do {  \
    if(!c) { \
        std::printf("FAIL @ %s: %s\n", sc_time_stamp().to_string().c_str(), msg);\
        ++errors;   \
    } \
}while(0);  \


int sc_main(int, char *[]){
    int errors = 0;
    using namespace sc_core;
    sc_clock clk("clk", 10, sc_core::SC_NS);
    sc_signal<bool> rst_n,wr_en,rd_en,full,empty;
    sc_signal<sc_dt::sc_uint<8>> wr_data, rd_data;  

    Fifo dut("dut");
    dut.clk(clk);
    dut.rst_n(rst_n);
    dut.wr_en(wr_en);
    dut.rd_en(rd_en);
    dut.full(full);
    dut.empty(empty);
    dut.wr_data(wr_data);
    dut.rd_data(rd_data);

    sc_trace_file* tf = sc_create_vcd_trace_file("fifo_directed");
    sc_trace(tf,clk,"clk");
    sc_trace(tf,rst_n,"rst_n");
    sc_trace(tf,wr_en,"wr_en");
    sc_trace(tf,rd_en,"rd_en");
    sc_trace(tf,full,"full");
    sc_trace(tf,empty,"empty");
    sc_trace(tf,wr_data,"wr_data");
    sc_trace(tf,rd_data,"rd_data");

    wr_en = false; rd_en = false; wr_data = 0;

    rst_n = false;
    sc_start(22,SC_NS);
    rst_n = true;
    sc_start(8,SC_NS);
    CHECK(empty.read() && !full.read(), "expected empty=1, full=0 after reset");
    wr_en = true; 
    wr_data = 0x5A;   
    sc_start(10,SC_NS);
    rd_en = true; wr_en = false;
    sc_start(10,SC_NS);
    sc_close_vcd_trace_file(tf);

    std::printf(errors ? "TEST FAILED (%d errors)\n" : "TEST PASSED\n", errors);
    return errors? 1:0;
}
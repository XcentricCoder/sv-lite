#pragma once
#include "types.h"

SC_MODULE(Monitor){
    sc_core::sc_port<sc_core::sc_fifo_out_if<Sample>> sample_out;
    FifoIf vif;

    SC_HAS_PROCESS(Monitor);

    Monitor(sc_core::sc_module_name name, FifoIf vif_in):sc_module(name), vif(vif_in)
    {
        SC_THREAD(run);
        sensitive << vif.clk.posedge_event();
        dont_initialize();
    }

    void run(){
        while(true){
            sc_core::wait();
            Sample s;
            s.empty         = vif.empty.read();
            s.full          = vif.full.read();
            s.rd_en         = vif.rd_en.read();
            s.wr_en         = vif.wr_en.read();
            s.rst_n         = vif.rst_n.read();
            s.rd_data       = static_cast<uint8_t>(vif.rd_data.read());
            s.wr_data       = static_cast<uint8_t>(vif.wr_data.read());  
            sample_out->write(s);
        }
    }   

};
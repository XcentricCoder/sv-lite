#pragma once
#include "types.h"

SC_MODULE(Driver){
    sc_core::sc_port<sc_core::sc_fifo_in_if<FifoTxn>> txn_in;
    FifoIf vif;

    int total_driven = 0;

    SC_HAS_PROCESS(Driver);

    Driver(sc_core::sc_module_name name, FifoIf vif_in):sc_module(name), vif(vif_in)
    {
        SC_THREAD(run);
        sensitive << vif.clk.posedge_event();
        dont_initialize();
    }

    void run(){
        while(true){
            sc_core::wait();

            if (!vif.rst_n.read()) {
                vif.wr_en.write(false);
                vif.rd_en.write(false);
                vif.wr_data.write(0);
                continue;
            }

            FifoTxn t;
            if (txn_in->nb_read(t)) {
                vif.wr_en.write(t.wr);
                vif.rd_en.write(t.rd);
                vif.wr_data.write(t.data);
                ++ total_driven;
            } else {
                vif.wr_en.write(false);
                vif.rd_en.write(false);
            }
        }

    }

};


#pragma once
#include <systemc>


SC_MODULE(Fifo){
    static constexpr unsigned DEPTH = 16;
    sc_core::sc_in<bool> clk,rst_n,wr_en, rd_en;
    sc_core::sc_in<sc_dt::sc_uint<8>> wr_data;
    sc_core::sc_out<sc_dt::sc_uint<8>> rd_data; 
    sc_core::sc_out<bool> full,empty;  


    SC_CTOR(Fifo){
        SC_METHOD(on_clk);
        sensitive << clk.pos();
        dont_initialize();

    }

    private:
    sc_dt:: sc_uint<8> mem_[DEPTH];
    unsigned wp_ = 0, rp_ = 0, count_ = 0;


    void on_clk(){
        if(!rst_n.read()){
            wp_=0;
            rp_=0;
            count_=0;
            rd_data.write(0);
            full.write(false);
            empty.write(true);

            return;
        }

        const bool do_write = (wr_en.read()) && (count_< DEPTH);
        const bool do_read  = (rd_en.read()) && (count_ > 0);

        if(do_read){
            rd_data.write(mem_[rp_]);
            rp_ = (rp_ + 1) % DEPTH;
        }

        if(do_write){
            mem_[wp_] = wr_data.read();
            wp_ = (wp_ + 1) % DEPTH;
        }


        if(do_read && !do_write){
            count_ = count_ - 1;
        }

        if(do_write && !do_read){
            count_ = count_ + 1;
        }

        full.write(count_ == DEPTH);
        empty.write(count_==0);
    }

};
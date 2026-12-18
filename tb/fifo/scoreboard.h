#pragma once
#include "types.h"
#include <cstdio>
#include <cstdint>
#include <deque>


SC_MODULE(Scoreboard){
    static constexpr std::size_t DEPTH = 16;
    sc_core::sc_port<sc_core::sc_fifo_in_if<Sample>> sample_in;
    std::deque<uint8_t> model_q_;
    bool exp_rd_valid = false;
    uint8_t exp_rd_data = 0;

    int errors = 0;
    int samples = 0 ;
    int reads_checked =0;



    SC_CTOR(Scoreboard){
        SC_THREAD(run);
    }

    void check(bool cond, const char* msg){
        if(!cond){
            std::printf("SB FAIL @ %s (sample #%d): %s\n",sc_core::sc_time_stamp().to_string().c_str(),samples, msg);
            ++errors;
        }
    }


    void run(){
        while(true){
            Sample s = sample_in->read();
            ++samples;      

            if(!s.rst_n){
                model_q_.clear();
                exp_rd_valid = false;
                exp_rd_data = 0;
                check(s.empty && !s.full, "reset flags mismatch empty=1, full =0");
                check(s.rd_data == 0, "reset rd_data mismatch (expected 0)");
                continue;
            }

            if(exp_rd_valid){
                check(s.rd_data == exp_rd_data, "registered rd_data mismatch");
                ++reads_checked;
                exp_rd_valid = false;
            }

            const bool do_wr = s.wr_en && !s.full;
            const bool do_rd = s.rd_en && !s.empty;

            if(do_rd) {
                exp_rd_data = model_q_.front();
                model_q_.pop_front();
                exp_rd_valid = true;
            }  

            if(do_wr) {
                model_q_.push_back(s.wr_data);
            }

            check(s.empty == model_q_.empty(), "empty flag mismatch");
            check(s.full  == (model_q_.size() == DEPTH), "full flag mismatch");

                

        }
    }



};
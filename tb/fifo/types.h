#pragma once
#include <cstdio>
#include <ostream>
#include <systemc>
#include <cstdint>

//input Stimulus
struct FifoTxn{
    bool wr = false;
    bool rd = false;
    uint8_t data = 0;

    bool operator==(const FifoTxn& rhs) const {
        return wr==rhs.wr && rd==rhs.rd && data==rhs.data;
    }
};

inline std::ostream& operator<<(std::ostream& os, const FifoTxn& t) {
    return os << "FifoTxn(wr=" << t.wr << ",rd=" << t.rd << ", data=0x" << std::hex << static_cast<unsigned>(t.data) << std:: dec << ")";

};

struct FifoIf {
    sc_core::sc_clock& clk;
    sc_core::sc_signal<bool>& rst_n;
    sc_core::sc_signal<bool>& wr_en;
    sc_core::sc_signal<bool>& rd_en;
    sc_core::sc_signal<bool>& full;
    sc_core::sc_signal<bool>& empty;
    sc_core::sc_signal<sc_dt::sc_uint<8>>& wr_data;
    sc_core::sc_signal<sc_dt::sc_uint<8>>& rd_data;

    
};

struct Sample {
    bool rst_n = false;
    bool wr_en = false;
    bool rd_en = false;
    bool full = false;
    bool empty = true;
    uint8_t wr_data = 0;
    uint8_t rd_data = 0;
};


inline std::ostream& operator<<(std::ostream& os, const Sample& s) {
    return os << "Sample(rst_n=" << s.rst_n
              << ", wr_en=" << s.wr_en
              << ", rd_en=" << s.rd_en
              << ", full=" << s.full
              << ", empty=" << s.empty
              << ", wr_data=0x" << std::hex << static_cast<unsigned>(s.wr_data)
              << ", rd_data=0x" << static_cast<unsigned>(s.rd_data)
              << std::dec << ")";
}




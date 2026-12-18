cmake_minimum_required(VERSION 3.16)
project(sv_lite CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SystemCLanguage CONFIG REQUIRED)

add_executable(tb_fifo_directed tb/main_fifo_directed.cpp)
target_include_directories(tb_fifo_directed PRIVATE dut tb)
target_link_libraries(tb_fifo_directed PRIVATE SystemC::systemc)
target_compile_options(tb_fifo_directed PRIVATE -Wall -Wextra)
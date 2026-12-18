cmake_minimum_required(VERSION 3.16)
project(sv_lite LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SYSTEMC_HOME "$ENV{HOME}/tools/systemc-install" CACHE PATH "SystemC installation prefix")

find_package(SystemC CONFIG QUIET HINTS "${SYSTEMC_HOME}")

if(NOT TARGET SystemC::systemc)
    find_path(SYSTEMC_INCLUDE_DIR
        NAMES systemc.h
        HINTS "${SYSTEMC_HOME}/include"
        REQUIRED
    )

    if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND EXISTS "${SYSTEMC_HOME}/lib-linux64/libsystemc.so")
        set(_sc_lib_dir "${SYSTEMC_HOME}/lib-linux64")
    elseif(EXISTS "${SYSTEMC_HOME}/lib-linux64/libsystemc.a")
        set(_sc_lib_dir "${SYSTEMC_HOME}/lib-linux64")
    else()
        set(_sc_lib_dir "${SYSTEMC_HOME}/lib")
    endif()

    find_library(SYSTEMC_LIBRARY
        NAMES systemc
        HINTS "${_sc_lib_dir}" "${SYSTEMC_HOME}/lib"
        REQUIRED
    )

    add_library(SystemC::systemc UNKNOWN IMPORTED)
    set_target_properties(SystemC::systemc PROPERTIES
        IMPORTED_LOCATION "${SYSTEMC_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${SYSTEMC_INCLUDE_DIR}"
    )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tb/main_fifo_directed.cpp")
    add_executable(tb_fifo_directed
        tb/main_fifo_directed.cpp
    )
    target_include_directories(tb_fifo_directed PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/dut"
        "${CMAKE_CURRENT_SOURCE_DIR}/tb/fifo"
    )
    target_link_libraries(tb_fifo_directed PRIVATE
        SystemC::systemc
        pthread
    )
endif()

add_executable(tb_fifo_layered
    tb/main_fifo_layered.cpp
)

target_include_directories(tb_fifo_layered PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/dut"
    "${CMAKE_CURRENT_SOURCE_DIR}/tb/fifo"
)

target_compile_options(tb_fifo_layered PRIVATE
    -Wall -Wextra -Wpedantic
)

target_link_libraries(tb_fifo_layered PRIVATE
    SystemC::systemc
    pthread
)

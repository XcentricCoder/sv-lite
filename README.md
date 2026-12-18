# SV-Lite

A miniature UVM-inspired hardware verification framework built in **C++17**, **SystemC**, and **Python 3** (planned), demonstrated on a synchronous FIFO.

## Overview

SV-Lite separates stimulus generation, pin/channel driving, observation, and checking into decoupled verification components connected to a SystemC hardware model:

- **DUT:** Synchronous FIFO (`8-bit` width, depth `16`, registered outputs and registered `full`/`empty` flags) in `dut/fifo.h`.
- **Layered Testbench (`tb/fifo/` & `tb/main_fifo_layered.cpp`):**
  - `types.h` — Transaction `Sample` struct, `operator<<` formatting, and `FifoIf` interface bundle.
  - `sequencer.h` — Phased stimulus generator with aligned `wr`/`rd`/`data` ordering.
  - `driver.h` — Reset-gated pin/channel driver with `nb_read` handling.
  - `monitor.h` — Observes FIFO activity and publishes samples.
  - `scoreboard.h` — Reference checker aligned with the FIFO's 1-cycle registered `empty`/`full` latency.

## Project Layout

```text
sv-lite/
├── CMakeLists.txt
├── README.md
├── dut/
│   └── fifo.h
└── tb/
    ├── main_fifo_layered.cpp
    └── fifo/
        ├── types.h
        ├── sequencer.h
        ├── driver.h
        ├── monitor.h
        └── scoreboard.h
```

## Prerequisites

- **OS:** Ubuntu 22.04 (tested)
- **Compiler:** C++17-capable toolchain (`g++` / `cmake`)
- **SystemC:** SystemC 2.3.4 installed at `~/tools/systemc-install`
- **Python:** Python 3 (for upcoming Phase 3 automation)

## Build & Run

Configure and build from the repository root:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=~/tools/systemc-install
cmake --build build --target tb_fifo_layered -j
```

Run the layered FIFO testbench:

```bash
./build/tb_fifo_layered
```

Expected result: clean completion with `errors=0` and exit status `0`.

## Roadmap

- [x] **Phase 1:** Project setup, CMake/SystemC toolchain, synchronous FIFO DUT (`dut/fifo.h`), and directed test.
- [x] **Phase 2:** Layered UVM-Lite FIFO testbench (`tb_fifo_layered`) with registered-latency scoreboard alignment.
- [ ] **Phase 3:** Python 3 regression runner (CLI sweeps, multi-seed runs, JSON/JUnit reports, artifact archiving).
- [ ] **Expansion:** Shared/parameterized harness and a second DUT.

## Repository

Remote target: `https://github.com/XcentricCoder/sv-lite.git`

# ECE 401 Final Project - Perceptron Branch Predictor using gem5 RISC-V O3CPU

Authors: Xavier Beasley, Griffin O'Connor, Kasey White

In this repository, we implement Jimemez and Lin's Perceptron Branch Predictor from their 2001 paper "Dynamic Branch Prediction with Perceptrons" using the gem5 RISC-V O3CPU (Out-of-Order execution CPU). Custom C++ header and source files implement the behavior detailed in the paper, utilizing simple neural networks as an alternative to traditional branch prediction methods. We compare our implementation against 2 architectures referenced in the paper, the Gshare and Bi-Mode predictors, and compare results against a custom test suite in an attempt to recreate Figure 3 of the original paper.

## Installation Steps

Note: This implementation was tested using Ubuntu 24.04 LTS running on WSL2

1. Install build dependencies (gem5 build packages, python packages) and 64-bit RISC-V C Cross-Compiler 

```bash
sudo apt update
sudo apt install -y build-essential git m4 scons zlib1g zlib1g-dev \
    libprotobuf-dev protobuf-compiler libprotoc-dev libgoogle-perftools-dev \
    python3-dev python3-venv python3-pip python3-matplotlib \
    libboost-all-dev pkg-config libcapstone-dev libpng-dev libhdf5-dev \
    cmake ninja-build gcc-riscv64-linux-gnu
```

2. Clone and install gem5 V26.0.0.0, build RISC-V simulator, and confirm RISC-V installation

```bash
git clone https://github.com/gem5/gem5.git ~/gem5
cd ~/gem5
git checkout v26.0.0.0

scons build/RISCV/gem5.opt -j$(nproc)
```

```bash
./build/RISCV/gem5.opt --version
```

3. Integrate this repository with existing gem5 installation

```bash
git clone https://github.com/griffinoconnor1/ece401finalproject.git ~/perceptron-bp-gem5

# Copy PerceptronBP implementation, registration in SimObject folder, and updated Gshare predictor
cp ~/perceptron-bp-gem5/src/cpu/pred/* ~/gem5/src/cpu/pred/

# Copy necessary scripts into root gem5 directory
cp ~/perceptron-bp-gem5/scripts/* ~/gem5/

# Recompile gem5.opt with PerceptronBP linked in
cd ~/gem5
scons build/RISCV/gem5.opt -j$(nproc)
```
4. Build the RISC-V Benchmark Binaries (gcc_sim, crafty_sim, parser_sim, vortex_sim, bzip_sim)

```bash
cd ~/gem5
python3 build_paper_suite.py
```

## Simulation Commands

Note: The following commands must be run from the root '~\gem5' directory following the completion of section 1

1. Test Run for Individual Predictors

    * Perceptron (Memory Allocation = 4KB, #Perceptrons = 141, History Length = 28, Threshold = 68)

        ```bash
        ./build/RISCV/gem5.opt --remote-gdb-port=0 -d m5out_perc \
            run.py --bp=perceptron --n-perc=141 --h-len=28 --thresh=68 --cmd=./gcc_sim
        ```

    * Gshare (Memory Allocation = 4KB, Global Predictor Size = 16384, Counter Bits = 2)

        ```bash
        ./build/RISCV/gem5.opt --remote-gdb-port=0 -d m5out_gshare \
            run.py --bp=gshare --global-size=16384 --cmd=./gcc_sim
        ```
    * Bi-Mode (Memory Allocation = 4KB, Global Predictor Size = 4096, Choice Predictor Size = 4096, Counter Bits = 2)

        ```bash
        ./build/RISCV/gem5.opt --remote-gdb-port=0 -d m5out_bimode \
            run.py --bp=bimode --global-size=4096 --choice-size=4096 --cmd=./gcc_sim
        ```
    
    * Output Simulation Stats for Perceptron, Bi-mode, and Gshare at 4KB Memory Budget

        ```bash
        grep -E "system\.cpu\.ipc|branchPred\.condPredicted|branchPred\.condIncorrect" m5out_*/stats.txt
        ```

2. Complete Test Suite (3 Predictors * 5 Benchmarks in Suite * 7 Memory Allocation Sizes = 105 Tests Total)

```bash
cd ~/gem5
python3 paper_sweep.py
```

3. Formatted Plot (generated from data stored to paper_mispredect_table.csv by test suite)

```bash
python3 formatted_plot.py
```

## New/Modified gem5 Files

1. New predictor implementation

    * src/cpu/pred/perceptron.hh - Header file declaring class functions for perceptron.cc
    * src/cpu/pred/perceptron.cc - Perceptron branch predictor implementation in C++. Includes numPerceptrons weight vectors of (historyLength + 1) signed 8-bit weights and functions necessary to perform branch prediction in the gem5 environment

2. Modified gem5 source files

    * src/cpu/pred/BranchPredictor.py - Registered PerceptronBP(ConditionalPredictor) as a configurale SimObject
    * src/cpu/pred/SConscript - Added Source('perceptron.cc') to allow SCons to compile and link the predicor to the gem5 Simulatpr
    * src/cpu/pred/gshare.hh & src/cpu/pred/gshare.cc - Updated GshareBP to conform to ConditonalPredictor gem5 V26 standards matching PerceptronBP and BiModeBP, allowing a fair benchmark between the three predictors

## Automation Scripts

The following python scripts are used to run the benchmark test suite, compile the results of each test, and output compile the data to figures mimicking Figure 3 of Jimenez and Lin's paper.

1. scripts/build_paper_suite.py

    * Run a single time prior to simulation
    * Generates the 5 C benchmarks (gcc_sim.c, crafty_sim.c, parser_sim.c, vortex_sim.c, bzip_sim.c) and compiles into RISC-V binaries

2. scripts/run.py

    * Executed within gem5 binary
    * Instantiates a single RiscV03CPU core, L1I/L1D caches, L2 cache, and selected branch predictor (either PerceptronBP, GshareBP, or BiModeBP)

3. scripts/paper_sweep.py

    * Executes externally to the gem5 environment to circumvent gem5's single instantiation limit
    * Computes the table dimensions for the 7 Memory Allocation budgets according to Jimenez and Lin's specifications (theta = floor(1.93 * h + 14) and N = floor(budget_bits / ((h + 1) * 8))).
    * Writes results to paper_sweep_raw.csv and paper_mispred_table.csv in results/ directory

4. scripts/formatted_plot.py

    * Standalone script to generate plot similar to that showcased in Figure 3 of the original paper for comparison purposes

5. scripts/formatted_plot_bestfit.py

    * Standalone script that based on scripts/formatted_plot.py sed to generate a best fit line over simulated data in an effort to better mimick Jimenez and Lin's original results

## Notes, References

1. Benchmark Test Suite Selection

Because Jimenez and Lin made use of a proprietary benchmark suite (SPEC 2000) that is not commercially available for use, we opted to create our own test suite based on publically available C programs containing ample opportunities for prediction. Specifically, we chose programs (gcc_sim, crafty_sim, parser_sim, vortex_sim, and bzip_sim) that both have counterparts in the original CINT2000 suite (176.gcc, 186.crafty, 197.parser, 255.vortex, and 256.bzip2) and demonstrate the strength of the Perceptron predictor in specific use cases. In basic programs such as matrix multiplication or elementray sorting algorithms, even the Gshare predictor could achieve incredibly accurate prediction rates. In comparison, the five selected tests contain complex conditional paths (like crafty's chess-tree move search or) that expose the shortcomings of these traditional predictors, specifically at higher memory budgets where linear scaling of Perceptron storage beats out the exponential storage requirements of Page History Tables.

2. Flat Misprediction Rate Discrepency 

One can immediately observe that, while Jimenez and Lin's Perceptron misprediction rate trends towards 5% as memory allocation increases, our figure levels out at just under 10% mispredicted. While the general trend follows (Bimode beating Perceptron in lower memory budgets followed by a later intersection and a consistend worse performance by Gshare), this finding does stand out. We believe this to be a consequence primarily of our custom benchmark, specifically, a lack of diversity in the tests chosen. While the original test suite contains some tests composed of mostly easy-to-predict conditions (like a Computer Visualiztion simulation relying on vector/matrix multiplication), our chosen suite focuses on unpredictable conditionals that result in greater misprediction rates.

3. Misprediction Rate Increases at Higher Memory Allocations for Gshare and Bimode

Another notable aspect of our figure is the uptick in misprediction rate for both the Gshare and Bimode predictors occuring around the 32 KB mark. This is likely a consequence of the destructive aliasing discussed in our original paper review, in which 2 unrelated branches disrupt one another's prediction schemas due to shared memory resources. The Bimode and Gshare counters allocate thousands of 2-bit counters indexed by long branch histories. Any given branch may be scattered accross these counters due to the indexing method used as unrelated branches execute. Because each gem5 simulation run occurs in an isolated environment, the predictors likely index to unused counters for the first time, negatively impacting prediction accuracy.

4. References

D. A. Jimenez and C. Lin, “Dynamic Branch Prediction With Perceptrons,” Proceedings HPCA Seventh International Symposium on High-Performance Computer Architecture, 2001, doi: 10.1109/hpca.2001.903263.

https://www.spec.org/cpu2000/CINT2000/
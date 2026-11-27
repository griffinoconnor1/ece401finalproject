# Perceptron Branch Predictor in gem5 (RISC-V O3CPU)

Hardware implementation and evaluation of Jimenez & Lin's Single-Layer Perceptron Branch Predictor (HPCA 2001) against GshareBP and BiModeBP across 1 KB - 64 KB hardware budgets on RiscvO3CPU in gem5 v26.0.0.0.

## Layout
- src/cpu/pred/: PerceptronBP (perceptron.hh, perceptron.cc), BranchPredictor.py, SConscript, and patched GshareBP.
- patches/: Unified git diff against upstream gem5 v26.0.0.0.
- scripts/: run.py, build_paper_suite.py, and paper_sweep.py.
- benchmarks/: Standalone C benchmark sources.
- results/: paper_sweep_raw.csv, paper_mispred_table.csv, and figure3_reproduction.png.

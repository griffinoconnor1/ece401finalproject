import csv
import os
import re
import subprocess
from concurrent.futures import ProcessPoolExecutor, as_completed
from pathlib import Path

GEM5 = "./build/RISCV/gem5.opt"
BENCHMARKS = ["gcc_sim", "crafty_sim", "parser_sim", "vortex_sim", "bzip_sim"]
BUDGETS_KB = [1, 2, 4, 8, 16, 32, 64]

BUDGET_CONFIGS = {
    1: {
        "perceptron": ["--bp=perceptron", "--n-perc=78",   "--h-len=12", "--thresh=37"],
        "gshare":     ["--bp=gshare",     "--global-size=4096"],
        "bimode":     ["--bp=bimode",     "--global-size=1024",  "--choice-size=1024"],
    },
    2: {
        "perceptron": ["--bp=perceptron", "--n-perc=89",   "--h-len=22", "--thresh=56"],
        "gshare":     ["--bp=gshare",     "--global-size=8192"],
        "bimode":     ["--bp=bimode",     "--global-size=2048",  "--choice-size=2048"],
    },
    4: {
        "perceptron": ["--bp=perceptron", "--n-perc=141",  "--h-len=28", "--thresh=68"],
        "gshare":     ["--bp=gshare",     "--global-size=16384"],
        "bimode":     ["--bp=bimode",     "--global-size=4096",  "--choice-size=4096"],
    },
    8: {
        "perceptron": ["--bp=perceptron", "--n-perc=234",  "--h-len=34", "--thresh=79"],
        "gshare":     ["--bp=gshare",     "--global-size=32768"],
        "bimode":     ["--bp=bimode",     "--global-size=8192",  "--choice-size=8192"],
    },
    16: {
        "perceptron": ["--bp=perceptron", "--n-perc=442",  "--h-len=36", "--thresh=83"],
        "gshare":     ["--bp=gshare",     "--global-size=65536"],
        "bimode":     ["--bp=bimode",     "--global-size=16384", "--choice-size=16384"],
    },
    32: {
        "perceptron": ["--bp=perceptron", "--n-perc=546",  "--h-len=59", "--thresh=127"],
        "gshare":     ["--bp=gshare",     "--global-size=131072"],
        "bimode":     ["--bp=bimode",     "--global-size=32768", "--choice-size=32768"],
    },
    64: {
        "perceptron": ["--bp=perceptron", "--n-perc=1040", "--h-len=62", "--thresh=133"],
        "gshare":     ["--bp=gshare",     "--global-size=262144"],
        "bimode":     ["--bp=bimode",     "--global-size=65536", "--choice-size=65536"],
    },
}

STATS_KEYS = {
    "simInsts",
    "system.cpu.numCycles",
    "system.cpu.ipc",
    "system.cpu.cpi",
    "system.cpu.branchPred.condPredicted",
    "system.cpu.branchPred.condIncorrect",
    "system.cpu.branchPred.condWrongBasePred",
    "system.cpu.branchPred.condCorrectBasePred",
}

STAT_REGEX = re.compile(r"^(\S+)\s+([0-9.eE+-]+)")


def parse_stats(stats_file: Path) -> dict:
    vals = {}
    for line in stats_file.read_text().splitlines():
        m = STAT_REGEX.match(line)
        if m and m.group(1) in STATS_KEYS:
            vals[m.group(1)] = float(m.group(2))
    return vals


def run_single_job(budget_kb: int, bench: str, bp_name: str, bp_args: list[str]) -> dict:
    outdir = Path("paper_sweep_out") / f"{budget_kb}KB_{bench}_{bp_name}"
    outdir.mkdir(parents=True, exist_ok=True)
    stats_path = outdir / "stats.txt"

    if not (stats_path.exists() and stats_path.stat().st_size > 0):
        cmd = [
            GEM5, "--remote-gdb-port=0", "-d", str(outdir),
            "run.py", *bp_args, f"--cmd=./{bench}",
        ]
        with open(outdir / "sim.log", "w") as log_f:
            res = subprocess.run(cmd, stdout=log_f, stderr=subprocess.STDOUT)
        if res.returncode != 0:
            raise RuntimeError(f"Failed: {budget_kb}KB {bench} {bp_name} (check {outdir}/sim.log)")

    s = parse_stats(stats_path)
    insts = int(s["simInsts"])
    cycles = int(s["system.cpu.numCycles"])
    ipc = s["system.cpu.ipc"]
    wrong_base = int(s["system.cpu.branchPred.condWrongBasePred"])
    corr_base = int(s["system.cpu.branchPred.condCorrectBasePred"])
    committed_br = wrong_base + corr_base
    mispred_pct = (100.0 * wrong_base / committed_br) if committed_br else 0.0
    mpki = (1000.0 * wrong_base / insts) if insts else 0.0

    return {
        "budget_kb": budget_kb,
        "benchmark": bench,
        "predictor": bp_name,
        "simInsts": insts,
        "numCycles": cycles,
        "IPC": round(ipc, 4),
        "committedBranches": committed_br,
        "committedMispreds": wrong_base,
        "mispredRatePct": round(mispred_pct, 4),
        "MPKI": round(mpki, 4),
    }


def harmonic_mean(vals: list[float]) -> float:
    valid = [v for v in vals if v > 0]
    return len(valid) / sum(1.0 / v for v in valid) if valid else 0.0


def main():
    jobs = [
        (b_kb, bench, bp_name, BUDGET_CONFIGS[b_kb][bp_name])
        for b_kb in BUDGETS_KB
        for bench in BENCHMARKS
        for bp_name in ("gshare", "bimode", "perceptron")
    ]

    max_workers = max(1, (os.cpu_count() or 4) - 2)
    print(f"Running {len(jobs)} simulations across {max_workers} workers...")

    results = []
    with ProcessPoolExecutor(max_workers=max_workers) as pool:
        futs = {pool.submit(run_single_job, *job): job for job in jobs}
        for idx, fut in enumerate(as_completed(futs), 1):
            r = fut.result()
            results.append(r)
            print(
                f"[{idx:>3}/{len(jobs)}] {r['budget_kb']:>2}KB | {r['benchmark']:<11} | "
                f"{r['predictor']:<10} -> Mispred: {r['mispredRatePct']:>6.3f}% | IPC: {r['IPC']:.4f}",
                flush=True,
            )

    lookup = {(r["budget_kb"], r["benchmark"], r["predictor"]): r for r in results}

    summary = []
    print("\n=== HARDWARE BUDGET VS. HARMONIC MEAN MISPREDICTION RATE (%) ===")
    print(f"{'Budget':<8} {'Gshare (%)':>12} {'BiMode (%)':>12} {'Perceptron (%)':>16} {'Perc HMean IPC':>16}")
    print("-" * 68)

    for b_kb in BUDGETS_KB:
        g_m = harmonic_mean([lookup[(b_kb, bm, "gshare")]["mispredRatePct"] for bm in BENCHMARKS])
        bi_m = harmonic_mean([lookup[(b_kb, bm, "bimode")]["mispredRatePct"] for bm in BENCHMARKS])
        p_m = harmonic_mean([lookup[(b_kb, bm, "perceptron")]["mispredRatePct"] for bm in BENCHMARKS])
        p_ipc = harmonic_mean([lookup[(b_kb, bm, "perceptron")]["IPC"] for bm in BENCHMARKS])

        print(f"{f'{b_kb} KB':<8} {g_m:>11.3f}% {bi_m:>11.3f}% {p_m:>15.3f}% {p_ipc:>16.4f}")
        summary.append({
            "Budget_KB": b_kb,
            "Gshare_Mispred_Pct": round(g_m, 4),
            "BiMode_Mispred_Pct": round(bi_m, 4),
            "Perceptron_Mispred_Pct": round(p_m, 4),
        })

    with open("paper_sweep_raw.csv", "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(results[0].keys()))
        w.writeheader()
        w.writerows(results)

    with open("paper_mispred_table.csv", "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(summary[0].keys()))
        w.writeheader()
        w.writerows(summary)

    try:
        import matplotlib.pyplot as plt
        x_labels = [str(b) for b in BUDGETS_KB]
        x_pos = range(len(BUDGETS_KB))
        plt.figure(figsize=(7.5, 4.8), dpi=160)
        plt.plot(x_pos, [s["Gshare_Mispred_Pct"] for s in summary], "s--", label="gshare", linewidth=1.8)
        plt.plot(x_pos, [s["BiMode_Mispred_Pct"] for s in summary], "^-.", label="bi-mode", linewidth=1.8)
        plt.plot(x_pos, [s["Perceptron_Mispred_Pct"] for s in summary], "o-", label="perceptron", linewidth=2.2)
        plt.xticks(list(x_pos), x_labels)
        plt.xlabel("Hardware Budget (KB) [log2 scale]")
        plt.ylabel("Misprediction Rate (%)")
        plt.title("Branch Misprediction Rate vs. Hardware Budget (1 KB - 64 KB)")
        plt.grid(True, linestyle=":", alpha=0.6)
        plt.legend()
        plt.tight_layout()
        plt.savefig("figure3_reproduction.png")
        print("Saved plot: figure3_reproduction.png")
    except ImportError:
        print("matplotlib not installed; skipped PNG generation (CSVs saved).")


if __name__ == "__main__":
    main()

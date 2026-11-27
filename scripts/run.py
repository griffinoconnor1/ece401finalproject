import argparse
import m5
from m5.objects import *

parser = argparse.ArgumentParser()
parser.add_argument("--cmd", required=True, help="Path to RISC-V binary")
parser.add_argument("--options", default="", help="Arguments for binary")
parser.add_argument("--bp", choices=["perceptron", "bimode", "gshare"], default="perceptron")
# Perceptron params
parser.add_argument("--n-perc", type=int, default=141)
parser.add_argument("--h-len", type=int, default=28)
parser.add_argument("--thresh", type=int, default=68)
# BiMode / Gshare table sizes
parser.add_argument("--global-size", type=int, default=8192)
parser.add_argument("--choice-size", type=int, default=8192)
args = parser.parse_args()

system = System()
system.clk_domain = SrcClockDomain(clock="2GHz", voltage_domain=VoltageDomain())
system.mem_mode = "timing"
system.mem_ranges = [AddrRange("2GB")]

system.cpu = RiscvO3CPU()
system.membus = SystemXBar()

# Simple L1 I/D caches connected directly to memory bus
class L1Cache(Cache):
    assoc = 4
    tag_latency = 2
    data_latency = 2
    response_latency = 2
    mshrs = 4
    tgts_per_mshr = 20
    size = "32kB"

system.cpu.icache = L1Cache()
system.cpu.dcache = L1Cache()
system.cpu.icache_port = system.cpu.icache.cpu_side
system.cpu.dcache_port = system.cpu.dcache.cpu_side
system.cpu.icache.mem_side = system.membus.cpu_side_ports
system.cpu.dcache.mem_side = system.membus.cpu_side_ports

# Wire the exact Branch Predictor requested
if args.bp == "perceptron":
    system.cpu.branchPred = BranchPredictor(
        instShiftAmt=2,
        conditionalBranchPred=PerceptronBP(
            numPerceptrons=args.n_perc,
            historyLength=args.h_len,
            threshold=args.thresh,
            weightBits=8,
        ),
    )
elif args.bp == "bimode":
    system.cpu.branchPred = BranchPredictor(
        instShiftAmt=2,
        conditionalBranchPred=BiModeBP(
            globalPredictorSize=args.global_size,
            choicePredictorSize=args.choice_size,
        ),
    )
elif args.bp == "gshare":
    system.cpu.branchPred = BranchPredictor(
        instShiftAmt=2,
        conditionalBranchPred=GshareBP(
            global_predictor_size=args.global_size,
        ),
    )

system.cpu.createInterruptController()
system.mem_ctrl = MemCtrl()
system.mem_ctrl.dram = DDR3_1600_8x8(range=system.mem_ranges[0])
system.mem_ctrl.port = system.membus.mem_side_ports
system.system_port = system.membus.cpu_side_ports

system.workload = SEWorkload.init_compatible(args.cmd)
process = Process(cmd=[args.cmd] + (args.options.split() if args.options else []))
system.cpu.workload = process
system.cpu.createThreads()

root = Root(full_system=False, system=system)
m5.instantiate()
exit_event = m5.simulate()
print(f"Finished: {exit_event.getCause()} @ tick {m5.curTick()}")

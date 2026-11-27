//Perceptron Branch Predictor Source File
//Roughly based on gem5 bimode branch predictor source file
//Based on "Dynamic Branch Prediction with Perceptrons" by Jimenez and Lin
//Xavier Beasley, Griffin O'Connor, Kasey White

#include "cpu/pred/perceptron.hh"

#include <algorithm>
#include <cmath>

#include "base/bitfield.hh"
#include "base/intmath.hh"

namespace gem5
{

namespace branch_prediction

{

/*
* Constructor to initialize hardware parameters
* Initials 1 global history reg (GHR) per thread
* Allocates (numperceptron) rows of (historylength + 1) weights
*/
PerceptronBP::PerceptronBP(const PerceptronBPParams &params)
    : ConditionalPredictor(params),
      numPerceptrons(params.numPerceptrons),
      historyLength(params.historyLength),
      threshold(static_cast<int>(params.threshold)),
      weightBits(params.weightBits),
      maxWeight((1 << (params.weightBits - 1)) - 1),
      minWeight(-(1 << (params.weightBits - 1))),
      historyMask(mask(params.historyLength)),
      weights(params.numPerceptrons,
              std::vector<int16_t>(params.historyLength + 1, 0)),
      globalHistoryReg(params.numThreads, 0ULL)
{
}

/*
* Hash branch PC into perceptron table row [0, numPerceptrons - 1] and right shift by instShiftAmt to discard zero bits
*/
inline unsigned
PerceptronBP::getIndex(Addr branchAddr) const
{
    return (branchAddr >> instShiftAmt) % numPerceptrons;
}

/*
* Speculatively shift 1 branch direction into thread's GHR
* LSB holds most recent outcome (1 = taken, 0 = not taken) masked to (historyLength) bits
*/
void
PerceptronBP::updateGlobalHistReg(ThreadID tid, bool taken)
{
    globalHistoryReg[tid] = ((globalHistoryReg[tid] << 1) | (taken ? 1ULL : 0ULL)) & historyMask;
}

/*
* Records the state for unconditional branhces
*/
void
PerceptronBP::uncondBranch(ThreadID tid, Addr pc, void * &bp_history)
{
    BPHistory *history = new BPHistory;
    history->globalHistoryReg = globalHistoryReg[tid];
    history->perceptronOutput = threshold + 1;
    history->predTaken = true;
    history->uncond = true;
    bp_history = static_cast<void*>(history);
}

/*
* Called during fetch stage for all branches (conditional and unconditional) immediately following prediciton
* If unconditional, allocate (bp_history) and shift by predicted direction into GHR so that younger branches see speculative history
*/
void
PerceptronBP::updateHistories(ThreadID tid, Addr pc, bool uncond, bool taken,
                              Addr target, const StaticInstPtr &inst,
                              void * &bp_history)
{
    assert(uncond || bp_history);
    if (uncond) {
        uncondBranch(tid, pc, bp_history);
    }
    updateGlobalHistReg(tid, taken);
}

/*
* Called when older instruction mispredeicts branch outcome, flushing younger speculative branchfrom reorder buffer
* Restores GHR to exact state prior to the younger branch, freeing memory
*/
void
PerceptronBP::squash(ThreadID tid, void * &bp_history)
{
    BPHistory *history = static_cast<BPHistory*>(bp_history);
    globalHistoryReg[tid] = history->globalHistoryReg;

    delete history;
    bp_history = nullptr;
}

/*
* Computes conditional branch prediciton at Fetch based on Jimenez and Lin logic (3.2)
* y = w_0 + sum_{i=1}^{h} (x_i * w_i), where x_i in {-1, +1}
* Predict taken if y >= 0, not taken if < 0
* Save current GHR and dot product (y) inside BPHistory 
*/
Prediction
PerceptronBP::lookup(ThreadID tid, Addr branchAddr, void *&bp_history)
{
    const unsigned idx = getIndex(branchAddr);
    const uint64_t ghr = globalHistoryReg[tid];

    // Bias weight w_0 (input x_0 is always +1)
    int y = weights[idx][0];

    // Bipolar dot product: +w_i if history bit is 1 (Taken), -w_i if 0 (Not Taken)
    for (unsigned i = 0; i < historyLength; ++i) {
        const bool bit = (ghr >> i) & 1ULL;
        y += bit ? weights[idx][i + 1] : -weights[idx][i + 1];
    }

    const bool finalPrediction = (y >= 0);

    BPHistory *history = new BPHistory;
    history->globalHistoryReg = ghr;
    history->perceptronOutput = y;
    history->predTaken = finalPrediction;
    history->uncond = false;
    bp_history = static_cast<void*>(history);

    return predictWithDefaultLatency(finalPrediction);
}

/*
* Called if:
* 1. (squashed == true): current branch mispredicted and squash younger instr's. Repair speculative GHR
* 2. (squashed == false): branch retires in order. If conditional apply Jimenez and Lin training rule (train iff the branch mispredicted OR |y| <= threshold).
*                         Increment weights that agree with taken, decerement weights that disagreed. Free BPHistory.
*/
void
PerceptronBP::update(ThreadID tid, Addr branchAddr, bool taken,
                     void * &bp_history, bool squashed,
                     const StaticInstPtr & inst, Addr target)
{
    assert(bp_history);
    BPHistory *history = static_cast<BPHistory*>(bp_history);

    // Do not train weights speculatively on a mid-pipeline squash; just fix GHR
    if (squashed) {
        globalHistoryReg[tid] =
            ((history->globalHistoryReg << 1) | (taken ? 1ULL : 0ULL)) &
            historyMask;
        return;
    }

    // Train weights only on retired conditional branches
    if (!history->uncond) {
        const bool mispredicted = (taken != history->predTaken);
        const bool withinThreshold =
            (std::abs(history->perceptronOutput) <= threshold);

        // Jimenez & Lin training rule: train if mispredicted OR |y| <= theta
        if (mispredicted || withinThreshold) {
            const unsigned idx = getIndex(branchAddr);
            const uint64_t ghr = history->globalHistoryReg;

            // Update bias weight w_0 clamped to [minWeight, maxWeight]
            int w0 = weights[idx][0] + (taken ? 1 : -1);
            weights[idx][0] = static_cast<int16_t>(
                std::clamp(w0, minWeight, maxWeight));

            // Update correlation weights w_1 ... w_h
            for (unsigned i = 0; i < historyLength; ++i) {
                const bool bitTaken = (ghr >> i) & 1ULL;
                const int delta = (taken == bitTaken) ? 1 : -1;
                int wi = weights[idx][i + 1] + delta;
                weights[idx][i + 1] = static_cast<int16_t>(
                    std::clamp(wi, minWeight, maxWeight));
            }
        }
    }

    delete history;
    bp_history = nullptr;
}

} // namespace branch_prediction
} // namespace gem5
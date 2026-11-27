//Perceptron Branch Predictor Header File
//Based on gem5 bimode branch predictor header file
//Based on "Dynamic Branch Prediction with Perceptrons" by Jimenez and Lin
//Xavier Beasley, Griffin O'Connor, Kasey White

#ifndef __CPU_PRED_PERCEPTRON_HH__
#define __CPU_PRED_PERCEPTRON_HH__

#include <cstdint>
#include <vector>

#include "base/types.hh"
#include "cpu/pred/branch_type.hh"
#include "cpu/pred/conditional.hh"
#include "params/PerceptronBP.hh"

namespace gem5
{

namespace branch_prediction
{

class PerceptronBP : public ConditionalPredictor
{
  public:
    PerceptronBP(const PerceptronBPParams &params);
    Prediction lookup(ThreadID tid, Addr pc, void *&bp_history) override;
    void updateHistories(ThreadID tid, Addr pc, bool uncond, bool taken,
                         Addr target, const StaticInstPtr &inst,
                         void * &bp_history) override;
    void squash(ThreadID tid, void * &bp_history) override;
    void update(ThreadID tid, Addr pc, bool taken,
                void * &bp_history, bool squashed,
                const StaticInstPtr & inst, Addr target) override;

  private:
    void updateGlobalHistReg(ThreadID tid, bool taken);
    void uncondBranch(ThreadID tid, Addr pc, void * &bp_history);
    inline unsigned getIndex(Addr pc) const;

    struct BPHistory
    {
        uint64_t globalHistoryReg;
        int perceptronOutput;
        bool predTaken;
        bool uncond;
    };

    const unsigned numPerceptrons;
    const unsigned historyLength;
    const int threshold;
    const unsigned weightBits;
    const int maxWeight;
    const int minWeight;
    const uint64_t historyMask;

    std::vector<std::vector<int16_t>> weights;
    std::vector<uint64_t> globalHistoryReg;
};

} // namespace branch_prediction
} // namespace gem5

#endif // __CPU_PRED_PERCEPTRON_HH__
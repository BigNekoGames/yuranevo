#pragma once
#include "dsp.hpp"

namespace lac {
// All storage belongs to one part. Allocate the delay line only for
// modulation effects that need history. No maps in the sample loop.
class InsertProcessor {
    Effect type;
    double mix, rate, cutoff = 0, q = 0, gain = 1, drive = 1, threshold = 0, exponent = 0, attack = 0,
                      release = 0;
    double envelope = 0, increment = 0, depth = 0, feedback = 0, delay = 0, quantum = 0;
    int frame = 0, period, write = 0;
    Frame previous, held, stages[4]{};
    FilterState left, right;
    Coeff coefficient;
    std::vector<Frame> line;

    Frame equalize(Frame input);
    Frame compress(Frame input);
    Frame saturate(Frame input);
    Frame sweep(Frame input, double lfo);
    Frame delayed(Frame input, double lfo, double shifted);
    Frame wet(Frame input);

  public:
    InsertProcessor(const Insert& insert, const Score& score);
    Frame process(Frame input);
};
} // namespace lac

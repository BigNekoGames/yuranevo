#pragma once
#include "dsp.hpp"

namespace lac {
// Breakpoints are in absolute score beats. Cutoff interpolates in octaves,
// gain in dB. A loop interpolates across the seam if no endpoint is given.
Values controls_at(const Part& part, const Score& score, int frame);

class Bus {
    struct State;
    std::unique_ptr<State> state;

  public:
    Bus(const Part& part, const Score& score);
    ~Bus();
    void process(Frame* samples, int count, Values begin, Values end);
};
} // namespace lac

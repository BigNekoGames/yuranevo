#pragma once
#include "score.hpp"
namespace lac {
// One channel per simultaneously bent note. Ordinary parts still share one
// channel per track. Channel 10 remains reserved for unpitched percussion.
struct BendEvent {
    enum Kind { Off, Center, Wheel, On };
    int tick, channel;
    Kind kind;
    int key, value;
};
struct BendTrack {
    int channels = 0;
    std::vector<BendEvent> events;
};
bool needs_bends(const Score& score, const Part& part);
BendTrack pitch_events(const Score& score, const Part& part, int ppq, int available);
constexpr int bend_range = 24; // semitones, sent with RPN 0
} // namespace lac

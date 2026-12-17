#pragma once
#include "dsp.hpp"

namespace lac {
// One player per rendered part. A stroke belongs to one note; the resonating
// body belongs to the instrument and keeps moving after a note ends.
class Player {
    struct Key {
        int frame = -1;
        unsigned hits = 0;
        double repeat = 0.;
    };
    struct Mode {
        double previous = 0., older = 0., drive = 0., a = 0., b = 0.;
        void tune(int rate, double hz, double seconds, double mix);
        double tick(double input);
    };
    std::array<Key, 129> keys{};
    std::array<Mode, 3> modes{};
    double last = 0., older = 0.;
    double contrast, recovery;
    bool sustained;

  public:
    Player(const Instrument& sound, int rate);
    static bool supports(const Instrument& sound);
    void begin_cycle(const Score& score, const Part& part);
    Stroke strike(const Score& score, const Part& part, size_t index, uint32_t seed);
    void resonate(Frame* block, int frames);
};

std::unique_ptr<Voice> played_voice(const Trigger& t);
} // namespace lac

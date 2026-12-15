#pragma once
#include "dsp.hpp"

namespace lac {
// A resonant mode has an independently tunable frequency, stereo position
// and decay. Inharmonic spectra and non-uniform decays give struck notes
// their brief attacks and a simpler, longer ringing body.
class Modes {
    struct ModeState {
        uint32_t phase, step;
        double base, level, decay, side;
    };
    std::array<ModeState, 96> state{};
    int count = 0;
    int rate;

  public:
    explicit Modes(int r) : rate(r) {}
    void add(double frequency, double amplitude, double seconds, double phase = 0., double pan = 0.) {
        if (frequency < 10 || frequency >= .462 * rate || count >= int(state.size()))
            return;
        double step = frequency * (4294967296. / rate);
        double fade = 1. - smooth((frequency / rate - .38) / .082);
        state[count++] = {phase32(phase),
                          uint32_t(step),
                          step,
                          amplitude * fade,
                          seconds > 0 ? exp_decay(seconds, rate) : 1.,
                          pan};
    }
    // Reserve spectral space before a large upward gesture. Never turn
    // partials on or off abruptly as the pitch crosses a band boundary.
    void reserve_pitch(double ratio) {
        constexpr double cycle = 4294967296.;
        for (int i = 0; i < count; ++i) {
            auto& mode = state[i];
            double high = mode.base * ratio / cycle;
            mode.level *= 1. - smooth((high - .38) / .081);
        }
    }
    void bend_pitch(double ratio) {
        for (int i = 0; i < count; ++i)
            state[i].step = uint32_t(std::min(2147483647., state[i].base * ratio));
    }
    Frame next() {
        double mid = 0, side = 0;
        for (int i = 0; i < count; ++i) {
            auto& m = state[i];
            double v = sine.sample(m.phase) * m.level;
            m.phase += m.step;
            m.level *= m.decay;
            mid += v;
            side += v * m.side;
        }
        return {mid - side, mid + side};
    }
};

struct Air {
    FilterState filter;
    Coeff c;
    double smooth_noise = 0;
    void tune(double center, double bandwidth, int rate) {
        c = Coeff::make(std::min(.42 * rate, center), bandwidth, rate);
    }
    double sample(double noise) {
        double y = filter.process(noise, c, Mode::Band);
        smooth_noise += .012 * (y - smooth_noise);
        return y - smooth_noise;
    }
};
} // namespace lac

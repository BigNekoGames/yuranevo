#pragma once
#include "score.hpp"
#include <array>
#include <cmath>
#include <memory>

namespace lac {
struct Frame {
    double l = 0, r = 0;
    Frame& operator+=(Frame b) {
        l += b.l;
        r += b.r;
        return *this;
    }
    Frame operator+(Frame b) const { return {l + b.l, r + b.r}; }
    Frame operator-(Frame b) const { return {l - b.l, r - b.r}; }
    Frame operator*(double x) const { return {l * x, r * x}; }
};
inline double unit(double x) {
    return std::clamp(x, 0., 1.);
}
inline double smooth(double x) {
    x = unit(x);
    return x * x * (3. - 2. * x);
}
inline double fract(double x) {
    double y = x - std::floor(x);
    return y >= 1. ? 0. : y;
}
inline double hz(double midi) {
    return 440. * std::exp2((midi - 69.) / 12.);
}
inline double db_gain(double db) {
    return std::pow(10., db / 20.);
}
inline double pole(double freq, double rate) {
    return 1. - std::exp(-2 * pi * freq / rate);
}
inline double bend(double x) {
    x = std::clamp(x, -3., 3.);
    return x * (27. + x * x) / (27. + 9. * x * x);
}
inline Frame balance(double pan) {
    double angle = (pan + 1.) * (pi * .25);
    return {std::cos(angle), std::sin(angle)};
}

struct SinTable {
    static constexpr unsigned bits = 14, size = 1 << bits;
    std::array<double, size + 1> y{};
    SinTable() {
        for (unsigned i = 0; i < size; ++i)
            y[i] = std::sin(i * (2 * pi / size));
    }
    double sample(uint32_t phase) const {
        constexpr unsigned frac = 32 - bits;
        unsigned i = phase >> frac;
        double t = double(phase & ((1u << frac) - 1)) / (1u << frac);
        return y[i] + t * (y[i + 1] - y[i]);
    }
};
inline const SinTable sine;
inline uint32_t phase32(double cycles) {
    return uint32_t(fract(cycles) * 4294967296.);
}
inline double sin_cycles(double cycles) {
    return sine.sample(phase32(cycles));
}
inline double exp_decay(double seconds, double rate) {
    return std::exp(-1. / (seconds * rate));
}

// Stable state-variable filter in trapezoidal form. Coefficients are shared
// by left/right and by the two cascaded stages of a 24 dB/oct low pass.
struct Coeff {
    double a1 = 1, a2 = 0, a3 = 0, k = 1;
    static Coeff make(double freq, double q_inverse, double rate) {
        double g = std::tan(pi * std::clamp(freq / rate, .00001, .46));
        double a = 1. / (1. + g * (g + q_inverse));
        return {a, g * a, g * g * a, q_inverse};
    }
};
struct FilterState {
    double v1 = 0, v2 = 0;
    double process(double in, const Coeff& c, Mode mode) {
        double a = in - v2;
        double band = c.a1 * v1 + c.a2 * a;
        double low = v2 + c.a2 * v1 + c.a3 * a;
        v1 = 2. * band - v1;
        v2 = 2. * low - v2;
        switch (mode) {
        case Mode::Band:
            return band;
        case Mode::High:
            return in - c.k * band - low;
        case Mode::Notch:
            return in - c.k * band;
        default:
            return low;
        }
    }
};

struct Values {
    double gain, pan, room, delay, cutoff, resonance, macro1, macro2;
};
// Neutral defaults leave the three earlier performance modes unchanged.
struct Stroke {
    bool active = false;
    double repeat = 0., join = 0., tone = 0., gain = 1.;
    double seconds = 0., cutoff = 0., contact = 0., edge = 0., release = 1.;
};
struct Trigger {
    const Score& score;
    const Part& part;
    const Note& note;
    uint32_t seed;
    int previous;
    Stroke stroke{};
};

class Voice {
  protected:
    const int rate, gate, life;
    const double level, freq, velocity, tone;
    Rng rng;
    int age = 0;
    const Expression* gesture;
    double pressure_level = 1, breath_level = 0;

    double progress() const { return std::min(1., double(age) / gate); }
    bool moving_pitch() const { return gesture && gesture->pitch_motion(); }
    double pitch_ratio() const {
        if (!moving_pitch())
            return 1.;
        return std::exp2(gesture->pitch_cents(progress(), double(age) / rate) / 1200.);
    }
    // A short smoothing filter bounds the edge even if two control points
    // are closer together than a sample. Silent and unshaped paths stay exact.
    double pressure() {
        if (!gesture || gesture->pressure.empty())
            return 1.;
        double target = curve_value(gesture->pressure, progress(), 1.);
        if (age == 0)
            return pressure_level = target;
        return pressure_level += (target - pressure_level) * (960. / rate);
    }
    double breath() {
        if (!gesture || gesture->breath.empty())
            return 0.;
        double target = curve_value(gesture->breath, progress(), 0.);
        if (age == 0)
            return breath_level = target;
        return breath_level += (target - breath_level) * (670. / rate);
    }
    explicit Voice(const Trigger& t)
        : rate(t.score.rate), gate(gate_frames(t.score, t.note)),
          life(gate + tail_frames(t.score, t.part, t.note)),
          level(t.part.sound->trim * .39 * std::pow(t.note.velocity, 1.19) *
                (t.note.art == Art::Accent ? 1.23
                 : t.note.art == Art::Mute ? .72
                                           : 1.) * t.stroke.gain),
          freq(t.note.midi < 0
                   ? 0.
                   : hz(t.note.midi + t.score.tuning[t.note.midi % 12] * .01) * t.score.a4 / 440.),
          velocity(t.note.velocity), tone(unit(t.part.tone + (t.note.velocity - .7) * .37 +
                                               (t.note.art == Art::Accent ? .16
                                                : t.note.art == Art::Mute ? -.39
                                                                          : 0.) + t.stroke.tone)),
          rng{t.seed}, gesture(t.note.expression.get()) {}

  public:
    virtual ~Voice() = default;
    virtual void restrike(int, double) {}
    int remaining() const { return life - age; }
    virtual void mix(Frame* dst, int frames, const Values& values) = 0;
};
std::unique_ptr<Voice> instrument_voice(const Trigger& t);
std::unique_ptr<Voice> synth_voice(const Trigger& t);
std::unique_ptr<Voice> vocal_voice(const Trigger& t);
std::unique_ptr<Voice> drum_voice(const Trigger& t);
} // namespace lac

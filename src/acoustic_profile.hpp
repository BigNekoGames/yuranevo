#pragma once
#include "dsp.hpp"

namespace lac {
// Corrections for sustained notes in acoustic mode. Two dynamics per
// instrument. Each row contains broad, half-octave bands in dB, followed
// by offsets for harmonic order and for even partials. There is no PCM,
// phase data, note-specific spectrum or recorded envelope in a profile.
struct AcousticCurve {
    double band[15]; // 62.5 Hz through 8 kHz
    double order[7]; // 1 to 6, then 7 and above
    double even;
};
struct AcousticProfile {
    std::string_view id;
    double soft_ms, loud_ms, soft_depth, loud_depth;
    double air, motion, low_hz, high_hz;
    AcousticCurve soft, loud;
};

inline const AcousticProfile* acoustic_profile(std::string_view id) {
    // clang-format off
    static constexpr AcousticProfile profiles[] = {
        {"violin", 420, 59, 6, 12, 1.1, 0.205, 196, 1047,
         {{-0.5, -1, -2, -5, 3, 2, 2, 3, 5, -0.5, 1.5, -5, 0.5, 0, -2}, {-6, -1.5, -1, 1, 1.5, 3, 3}, -0.5},
         {{-0.5, -1, -2, -4.5, 2, 1.5, 1.5, 2.5, 5, -1, 2, -5, 1, 0.5, -2}, {-5.5, -1.5, -0.5, 0, 1.5, 2, 3.5}, -0.5}},
        {"strings", 389, 275, 6, 11, 1.2, 0.045, 196, 990,
         {{-3, -5, -10, -21, 3, 5.5, 11, 8, 5, 3.5, 3.5, -9, 1.5, 5, 1.5}, {-6.5, -5.5, -0.5, 0, 5, 3, 5}, 2.5},
         {{-3, -5, -10.5, -21, 2, 4, 10.5, 6.5, 6, 5, 3, -6, 2, 5, 4.5}, {-6, -4, 1.5, 0, 4, 1, 3}, 1.5}},
        {"viola", 454, 103, 5, 9, 1.16, 0.156, 131, 660,
         {{-6, -10, -20, 0, 13.5, 7.5, 12.5, 6.5, 1, 6, -4.5, -5.5, 2.5, -0.5, -3}, {-10, -2.5, 2, 3, 3, 0.5, 4}, 2.5},
         {{-6, -10, -20.5, 1.5, 13.5, 6.5, 12, 7, 0, 4, -4.5, -5.5, 3, 1.5, -1.5}, {-10.5, -3, 3, 1.5, 1.5, 3, 4}, 2}},
        {"cello", 355, 105, 5, 8, 1.22, 0.15, 65, 330,
         {{-21, 13, 11.5, 4.5, 0.5, 10, 1, 4.5, 3, -13.5, -10, 1.5, 0.5, 2.5, 2}, {-7.5, -2.5, 0.5, 3, 4, 0.5, 2}, 0},
         {{-18.5, 8, 7, 2.5, -3, 8, -0.5, 2.5, 0.5, -11, -7.5, 4.5, 2, 3, 2.5}, {-5.5, -0.5, 0, 0.5, 2.5, 1.5, 2}, -0.5}},
        {"contrabass", 233, 199, 2, 3, 1.6, 0.083, 41, 165,
         {{-1, 5, 3, 2, 1.5, -1, 0.5, -3, -6, -2, 0, 1, 0.5, 0, 0}, {-1, -2, -1, 0.5, 0.5, 0, 2.5}, 1},
         {{1, 6, 4, 2, 0.5, -0.5, 0, -3, -6.5, -3, 0, 0, 0, 0, 0}, {-3, -2, -1, 1, 1, 1.5, 2}, 1}},
        {"horn", 93, 170, 6, 8, 2.6, 0.054, 65, 220,
         {{-21, -21, -9.5, 8.5, 17, 15.5, 11.5, 9.5, -4, -6, 0.5, 4, 3.5, 1.5, 1}, {-9, -1.5, 0.5, 2, 2.5, 2, 5}, 2},
         {{-15, -17, -5, 9.5, 16.5, 12, 8, 5, -8.5, -2, -3, -0.5, 0.5, 0, 0}, {-12.5, 1, -3, 0.5, 2.5, 5, 6.5}, 1.5}},
        {"trumpet", 25, 24, 5, 4, 3.7, 0.042, 175, 880,
         {{0, -0.5, -0.5, -0.5, 2.5, 7.5, 4, 1, -6, 5.5, -2, -13, -2, 2, 2}, {-3, 1.5, 1, 3.5, -1.5, 1, -3.5}, -3.5},
         {{0.5, 1, 2, 3, 5, 8, 5.5, 2.5, -6, 4, -5, -15.5, -0.5, -2, -1.5}, {-6, 2.5, -4, -0.5, 1.5, 5, 1}, -3.5}},
        {"muted_trumpet", 17, 17, 4, 3, 3.2, 0.042, 233, 698,
         {{-0.5, -0.5, -2, -3.5, 3, 13, 5, 5, 5, -11.5, -11, -9, -5, 12, 0.5}, {-15, -3.5, -2.5, 4.5, 4.5, 7, 5}, -0.5},
         {{0, 0, 0, 0, 5.5, 8.5, 4, 2.5, 4, -17, -14, -15, -8, 15, 15}, {-13, -1.5, -5, 2, 3.5, 6, 8}, 0.5}},
        {"trombone", 76, 169, 2, 2, 3.5, 0.048, 117, 349,
         {{-2, -2.5, -3, 4.5, 7, 11.5, -6, 8.5, 0.5, -15.5, -16.5, 0.5, 4, 5, 3}, {-0.5, -1.5, 1, 1.5, 0.5, -1.5, 0.5}, 0},
         {{0.5, 0, 0.5, 2, 6.5, 7, -11.5, 7, 3.5, -7.5, -7.5, 3, 0, -1, -1.5}, {-4.5, -3, -1, 2.5, 2.5, 1.5, 2.5}, 0}},
        {"tuba", 43, 152, 4, 5, 4, 0.041, 58, 175,
         {{-16, -1.5, 0.5, 4.5, 14.5, 15, 1, -12.5, -6.5, -3.5, -1.5, 2.5, 2, 1, 0}, {-2, -3, -2.5, 0, 0.5, 3, 3.5}, 2.5},
         {{-7.5, -0.5, -6, -5, 5.5, 7, -1, -13, -0.5, 1.5, 1, 7.5, 5.5, 3, 1.5}, {-7.5, 1, -2.5, 1, 1, 3, 4}, 3}},
        {"flute", 196, 51, 1, 1.7, 1.37, 0.052, 262, 1047,
         {{0, 0, 0, 0, -0.5, -0.5, 0, -1, 0, 2, 1, -1.5, -0.5, 0.5, 0}, {0.5, -1, 0.5, 0.5, -0.5, 0, 0}, 0},
         {{0, 0, -0.5, -1, -2, -1, 0.5, 0, 1.5, 1.5, 1, -1, 0.5, 1, 0}, {-1, 0.5, 0, 0, 1, -0.5, 0}, 0.5}},
        {"oboe", 80, 111, 1.4, 2, 1.78, 0.059, 233, 1397,
         {{0, -0.5, -1, -2, -1, 13, 10.5, 5.5, -1, -6.5, -11.5, -13.5, 6, 5.5, -3}, {-7.5, 2.5, 0, 2, 2.5, -0.5, 0.5}, 3},
         {{0, -0.5, -1, -2.5, -1.5, 11.5, 8, 3, 1, -3.5, -11.5, -8, 7, 0, -1.5}, {-7, 2, 4.5, 2.5, 2, -3, -0.5}, 3}},
        {"bassoon", 70, 52, 1, 1, 1.2, 0.051, 58, 523,
         {{-19, -1.5, 9.5, 6.5, 3.5, 6, -2.5, 12, 2, -9.5, -0.5, 5, 2.5, -3, -10}, {-9.5, 1.5, 1.5, 3, 3, 0.5, 0.5}, 3},
         {{-16, -1, 10, 4, 3, 0.5, -3.5, 11.5, 4.5, -8.5, -3, 2.5, 3, 0, -6.5}, {-11.5, 0.5, 5, 2.5, 1.5, -0.5, 2}, 2}},
        {"clarinet", 125, 113, 1.5, 2, 1.08, 0.07, 147, 932,
         {{-1.5, -2.5, -5.5, -3, 5, 10, -2.5, -5, -3.5, 0.5, -6, 2, 4.5, 7, 1.5}, {1, -1.5, -3.5, 6, -3, 5.5, -4}, 4.5},
         {{-2, -3.5, -7.5, -6.5, 0.5, 9, -4.5, -6.5, -7, 5, 0, 7, 10, 6, 0.5}, {-1.5, -5, -2, 1.5, 1, 6.5, -1}, 0}},
    };
    // clang-format on
    for (const auto& profile : profiles)
        if (profile.id == id)
            return &profile;
    return nullptr;
}

// Evaluate at note-on only. Avoid sudden changes between registers and
// gently return to the base model outside the calibrated range.
class AcousticColour {
    const AcousticProfile* model;
    double amount = 0., dynamics = 0.;

    double blend(double a, double b) const {
        return a + (b - a) * dynamics;
    }

  public:
    AcousticColour(const Instrument& sound, double hz, double velocity, bool enabled)
        : model(enabled ? acoustic_profile(sound.name) : nullptr) {
        if (model) {
            double range = std::min(hz / model->low_hz, model->high_hz / hz);
            amount = smooth(2. * range - 1.);
            dynamics = smooth((velocity - .32) / .66);
        }
    }
    bool active() const { return amount > 0.; }
    double mix() const { return amount; }
    void adjust(double& onset, double& depth, double& air) const {
        if (!active())
            return;
        onset += amount * (blend(model->soft_ms, model->loud_ms) - onset);
        depth += amount * (blend(model->soft_depth, model->loud_depth) - depth);
        air *= 1. + (model->air - 1.) * amount;
    }
    double motion() const { return active() ? model->motion * amount : 0.; }

    double gain(double fundamental, int h) const {
        double position = std::clamp(2. * std::log2(fundamental * h / 62.5), 0., 14.);
        int k = std::min(13, int(position));
        // The clarinet's even partials grow in its upper register.
        double even = model->id == "clarinet" ? std::clamp((fundamental - 510.) / 115., -1., 1.) : 1.;
        auto correction = [&](const AcousticCurve& curve) {
            double band = curve.band[k] + (position - k) * (curve.band[k + 1] - curve.band[k]);
            return band + curve.order[std::min(h, 7) - 1] + (h % 2 ? 0. : even * curve.even);
        };
        double db = blend(correction(model->soft), correction(model->loud));
        return db_gain(amount * std::clamp(db, -30., 19.));
    }
};
} // namespace lac

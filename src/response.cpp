#include "library.hpp"

namespace lac {
namespace {
// Coarse, instrument-wide response curves. Eight possible centres a
// doubling apart (90 Hz through 11.52 kHz). Only populated bands cost
// anything per frame. The six gain points describe impact and decay.
struct Response {
    std::string_view id;
    double band_db[8];
    double envelope_db[6];
    double velocity_db[8];
    double trim_db[2]; // mean power compensation and its velocity slope
};

// clang-format off
constexpr Response profiles[] = {
    {"piano", {0, 0, 4, 5.5, 1, 1, 1, 0}, {0, 0, 0, -0.5, -1.5, -2}, {0, 0, -1.5, 0.5, 2.5, 2.5, 2.5, 0}, {-3, 0}},
    {"bright_grand", {6, 0, 0, 0, -6, -6, -6, -6}, {0, 0, 0, -1.5, -3.5, -3.5}, {-2, 0, 0, 0, 2.5, 2.5, 2.5, 1.5}, {1, -0.5}},
    {"saloon_piano", {0, 6, 6, 0, 0, -6, -6, -6}, {-1.5, 0.5, 0.5, -0.5, -3, -2}, {0, -1.5, -2.5, 0, 0, 2, -0.5, -1}, {-3.5, 1}},
    {"harp", {0, 6, 6, 6, 6, 6, 0, 0}, {-0.5, 0.5, 0, -1, -3.5, -5}, {0, 0, -1, -0.5, 0, 0.5, 0, 0}, {-6, 0}},
    {"harpsichord", {1, 0, 0, -1, -3, 0, 3, 3}, {-1, 0.5, 0.5, -1, -2, -2}, {}, {0, 0}},
    {"kalimba", {-6, 0, 3.5, 0, -3, 0, 3.5, 4}, {1.5, 0.5, -2.5, -7, -11, -11}, {0, 0, 0, 0, -0.5, 0, 0.5, 0.5}, {-0.5, 0}},
    {"glockenspiel", {6, 0, 0, -6, -6, 0, 6, 1}, {0, 0.5, -1, -2, -1.5, -0.5}, {-2, 0, 0, -2.5, -1.5, 0, 0.5, 2.5}, {3, 0.5}},
    {"balafon", {0, -6, -3.5, 6, 6, 3.5, 0, 0}, {1.5, 0.5, -2, -6.5, -3, 1.5}, {0, -2.5, -2, -1.5, -0.5, 2.5, 0, 0}, {-4, 1.5}},
    {"marimba", {0, 0, -2.5, 0, 4, 2, -6, -6}, {-1, 0.5, 0.5, 1, 2.5, 3}, {0, 0, -2.5, 0, 2.5, 2.5, 2.5, 0}, {0, 0}},
    {"vibes", {0, -6, 4.5, 6, 6, 5, 0, 0}, {-0.5, 0.5, 0, 1, 0.5, 0.5}, {0, -2, -2.5, -1.5, 2.5, 2.5, 0, 0}, {-5, 1}},
    {"xylophone", {0, 0, -6, 0, 5, 6, 4, -0.5}, {0.5, 0.5, -1, -1.5, -1.5, 1}, {0, 0, -2.5, 0, -2.5, -1, 2.5, 2.5}, {-4, 1.5}},
    {"tubular_bell", {0, 0, -5, -5, 0.5, 0, -6, 5}, {-1, 0, 0.5, 0, -2, -2.5}, {0, 0, -1.5, -1.5, -2, 0, 2, 2}, {2.5, 1.5}},
    {"recorder", {0, 0, -2, -2.5, -6, 5.5, 6, 0}, {-0.5, 0.5, 0, 0.5, 0.5, 1}, {}, {3.5, 0}},
    {"ocarina", {0, 0, 1.5, 0, -3.5, -1, 1, 1}, {1, 0, -1, -0.5, -1, -0.5}, {}, {0.5, 0}},
    {"harmonica", {0, 0, 0, -6, -6, -6, 6, 6}, {-1.5, 0, 1.5, 1.5, 1.5, 2.5}, {}, {5, 0}},
    {"tenor_sax", {0, -5.5, 0, -2.5, 0, 6, 4, 3.5}, {1.5, 0, -1.5, -1.5, -2, -2}, {0, -1, 0, 0, 0, 0.5, 0.5, 1}, {1.5, 0}},
    {"pipe_organ", {-6, -6, 0, 0, 4, 6, 6, 0}, {1, -1, 0, 1.5, 2.5, 2.5}, {}, {-1, 0}},
    {"flute_stop", {-4.5, -4, 0, 6, 4, 3.5, 0, 0}, {1.5, 0.5, -2, 0, 1, 1}, {}, {-2.5, 0}},
    {"portative", {0, 0, 0, 0.5, -2.5, -3, 2.5, 2.5}, {-3, 0.5, 2.5, 3, 3, 3}, {}, {0, 0}},
    {"glass_harp", {0, 0, 0, 6, 3.5, -6, -6, -3.5}, {1, 0.5, -1.5, -2, -1.5, -1}, {}, {-4.5, 0}},
    {"piccolo", {0, 0, -0.5, -1.5, -1.5, -1.5, 0, 2.5}, {-1.5, 1, 0.5, 1, 1.5, 1.5}, {}, {2, 0}},
    {"upright", {6, -1.5, 0, -3, 0, -2.5, -2, 0}, {-4, 1.5, 3, 2, 0.5, 0.5}, {-1, 0.5, 0, 1, 0, 0, 0, 0}, {-2.5, 0.5}},
    {"pizzicato", {-6, 6, 6, 3.5, 0, 0, 0, -6}, {-1.5, 0, 1, 1.5, 4.5, 4.5}, {-0.5, 1, -0.5, 2, 0, 0, 0, -1.5}, {-5, -1}},
    {"concert_kick", {1.5, -3, -4, 0, 0, -2, -2, 0}, {0, 2, -2, -3, -1, -1}, {}, {0, 0}},
    {"high_bongo", {-4, 6, 4, 0, 4, -4.5, 0, 0}, {1.5, 1, -2, -1.5, -1.5, -1.5}, {}, {-4.5, 0}},
    {"low_bongo", {-6, 6, 2.5, 1.5, 0, 0.5, 0, 0}, {1, 0, -1.5, -0.5, -0.5, -0.5}, {}, {-3.5, 0}},
    {"cabasa", {0, 0, -1, -3, -1, -4, -6, 0}, {0.5, 4.5, -1.5, 4.5, 6, 6}, {}, {2.5, 0}},
    {"cajon", {0, 0, 3, 6, -6, -6, -4.5, 0}, {2, 0.5, -2.5, 0.5, 0.5, 0.5}, {}, {0, 0}},
    {"clap", {5.5, 6, 0, 0, 0, -4, -6, -6}, {2, 1, -2.5, 0, 0, 0}, {}, {3, 0}},
    {"crash", {6, 0, 6, 0, 0, -6, -6, -6}, {-2.5, 3, -0.5, -1.5, -1.5, 2}, {}, {5.5, 0}},
    {"claves", {0, 0, 0, 1.5, 5, 1.5, -2, -6}, {-2, -1, 3, 3, 3, 3}, {}, {-2.5, 0}},
    {"mute_conga", {6, -6, 0, 0, 0, -6, -5, -4}, {-2.5, 0, 2, 5, 5, 5}, {}, {3, 0}},
    {"open_conga", {6, 1.5, -3.5, 0, -6, -3, 0, 0}, {0, 1, -1, -1, 2.5, 2.5}, {}, {-1.5, 0}},
    {"low_conga", {6, -6, -3.5, -5, -6, 0, 0, 0}, {0, 0.5, -0.5, -2, 2, 2}, {}, {2, 0}},
    {"cowbell", {0, -6, 0, -6, -3, 0, 6, 5.5}, {1.5, -0.5, -1, 0.5, 0.5, 0.5}, {}, {4, 0}},
    {"darbuka", {6, -6, 0, 6, 6, 0, 0, -6}, {4, 1, -5, -8, -2, 1}, {}, {0.5, 0}},
    {"frame_drum", {0, -4.5, 0, 6, 6, 0, -3, -4}, {-0.5, 0, 0.5, 0, 2.5, 2.5}, {}, {1, 0}},
    {"hat", {0, 0, 6, 6, 0, -6, -6, -6}, {-1.5, 0.5, 1, 1, 1, 1}, {}, {5, 0}},
    {"open_hat", {0, 0, 6, 6, 6, -6, 0, -5}, {-1, 0, 1.5, 4, 7, 7}, {}, {2.5, 0}},
    {"shaker", {0.5, 0, 0, -1, 0, 5, 4.5, -2}, {-8, -2, 4, 3, 3, 3}, {}, {-2.5, 0}},
    {"snare", {6, -1, 0, 6, 6, 0, 0, -3}, {1.5, 0, -1.5, -1, -1, -1}, {}, {-1, 0}},
    {"tambourine", {1, 0, 0, -3, -4.5, -6, 0, 1.5}, {-10, -4, 2, 7, 2.5, 2.5}, {}, {1.5, 0}},
    {"rack_tom", {-6, 0, 6, 6, 6, 0, 0, -2.5}, {2, 0, -2, 2.5, 6.5, 6.5}, {}, {2, 0}},
    {"floor_tom", {-6, 0, 5, 6, 4.5, 2.5, 0, 0}, {1, -1, -0.5, 0, 3, 3}, {}, {3, 0}},
    {"triangle_open", {0, 0, 0, 3, 6, -4.5, -6, -0.5}, {2.5, 0, -2.5, -3.5, -3, -2}, {}, {3.5, 0}},
    {"triangle_mute", {0, 0, 0, 3, 6, -6, -6, 2}, {3.5, -1, -2.5, -2, -2, -2}, {}, {4, 0}},
    {"vibraslap", {0, 0, -3, -1, -4, 0, 6, 4}, {0.5, -2, 1.5, 2.5, 7, 7}, {}, {-0.5, 0}},
    {"wood_low", {0, 2, 2, 0, 6, 0, -5, -3.5}, {0.5, -1, 0.5, 2, 2, 2}, {}, {-4, 0}},
    {"wood_high", {0, 0, 3.5, 6, 0, 2, -1.5, -3.5}, {-1, -0.5, 1.5, 1.5, 1.5, 1.5}, {}, {-1, 0}},
    {"agogo_high", {0, 0, 2.5, 6, 0, -6, -2.5, 2}, {2, -1, -1, 0.5, 0.5, 0.5}, {}, {3, 0}},
    {"agogo_low", {0, 0, -2, -3, -5.5, -4.5, 0, 6}, {-1, 0, 1, 4, 7, 7}, {}, {5, 0}},
    {"guiro_long", {0, 2.5, 6, 0, 0, -2.5, -3.5, -4}, {-0.5, -2, 2.5, 5, 7, 7}, {}, {2, 0}},
    {"log_drum", {-6, 6, 0, 6, 4, 2, 0, 0}, {2, 0.5, -2.5, -3, -4.5, 1.5}, {}, {-1.5, 0}},
    {"agogo", {0, 0, 0, -6, -6, -6, 6, 6}, {0, 0, 0, -1, -1, -1}, {}, {6, 0}},
    {"timpani", {0.5, 0.5, -3.5, 0, 0.5, 4.5, 0, 0}, {2, 0, -2, -4.5, -5.5, -4.5}, {-2.5, -2.5, -1.5, 0, 2.5, 2.5, 0, 0}, {0, 2.5}},
    {"nylon", {3, 4, 0, -4, 0, 1, 4, 0}, {0, 0, 0, 0.5, 1, -0.5}, {-2, -2, 0, 1, 0, 2, 2, 0}, {-2.5, 1}},
    {"steel_guitar", {1.5, 0, -5, -4, -4, 0, 1, 0}, {1, 0.5, -1.5, -3, -4, -4.5}, {-2, 0, -1, 1, 2, 0, 1, 0}, {1.5, 1.5}},
    {"shakuhachi", {0, 0, 0, 1.5, 1.5, -1, -1, -0.5}, {1.5, -1, -0.5, -0.5, -0.5, -0.5}, {}, {-1, 0}},
};
// clang-format on

// Stereo peaking biquad. Coefficients never move during a note, so a
// pitch gesture sweeps the source across the resonances of a fixed body.
struct Peak {
    double b0, b1, b2, a2;
    Frame first, second;

    void tune(double centre, double rate, double db) {
        double w = 2. * pi * centre / rate;
        double a = db_gain(.5 * db);
        double alpha = std::sin(w) / (2. * 1.1);
        double scale = 1. / (1. + alpha / a);
        b0 = (1. + alpha * a) * scale;
        b1 = -2. * std::cos(w) * scale;
        b2 = (1. - alpha * a) * scale;
        a2 = (1. - alpha / a) * scale;
    }

    Frame tick(Frame x) {
        Frame y = x * b0 + first;
        first = (x - y) * b1 + second;
        second = x * b2 - y * a2;
        return y;
    }
};

class AcousticResponse final : public Voice {
    std::unique_ptr<Voice> source;
    Peak filters[8]{};
    int count = 0;
    int at[6]{};
    double gain[6]{};
    int segment = 0;

    double amplitude() {
        if (age < at[0])
            return gain[0];
        while (segment < 5 && age >= at[segment + 1])
            ++segment;
        if (segment == 5)
            return gain[5];
        double u = double(age - at[segment]) / (at[segment + 1] - at[segment]);
        return gain[segment] + smooth(u) * (gain[segment + 1] - gain[segment]);
    }

  public:
    AcousticResponse(const Trigger& t, std::unique_ptr<Voice> input, const Response& profile)
        : Voice(t), source(std::move(input)) {
        // Interpolate around the two measured dynamics. Avoid extrapolating
        // the timbre beyond them, even when velocity goes to its extremes.
        double force = std::clamp((velocity - .655) / .205, -1., 1.);
        for (int k = 0; k < 8; ++k) {
            double db = profile.band_db[k] + force * profile.velocity_db[k];
            if (std::abs(db) > .001)
                filters[count++].tune(90. * (1 << k), rate, db);
        }
        constexpr double seconds[] = {.010, .045, .115, .26, .525, .945};
        double trim = profile.trim_db[0] + force * profile.trim_db[1];
        for (int k = 0; k < 6; ++k) {
            at[k] = int(seconds[k] * rate);
            gain[k] = db_gain(trim + profile.envelope_db[k]);
        }
    }

    void mix(Frame* dst, int frames, const Values& values) override {
        // Process only this note. Other voices may already be in dst.
        while (frames > 0) {
            Frame block[64]{};
            int n = std::min(frames, 64);
            source->mix(block, n, values);
            for (int k = 0; k < count; ++k)
                for (int i = 0; i < n; ++i)
                    block[i] = filters[k].tick(block[i]);
            for (int i = 0; i < n; ++i, ++age) {
                // Taper residual filter memory before the voice expires.
                double tail = smooth((life - 1 - age) / (.005 * rate));
                dst[i] += block[i] * (amplitude() * tail);
            }
            dst += n;
            frames -= n;
        }
    }
};
} // namespace

std::unique_ptr<Voice> instrument_voice(const Trigger& t) {
    auto input = source_voice(t);
    if (t.score.performance == "acoustic")
        for (const auto& profile : profiles)
            if (profile.id == t.part.sound->name)
                return std::make_unique<AcousticResponse>(t, std::move(input), profile);
    return input;
}
} // namespace lac

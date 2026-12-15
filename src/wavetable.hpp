#pragma once
#include "dsp.hpp"

namespace lac {
// A small harmonic mipmap. At each pitch the oscillator crossfades two
// adjacent spectra, both below Nyquist. Pulse uses two phase-offset saws.
class WaveBank {
    static constexpr int length = 2048, levels = 9;
    using Table = std::array<float, length + 1>;
    std::array<std::array<Table, levels>, size_t(Wave::Count)> data{};

    static double coefficient(Wave wave, int h) {
        double n = h;
        switch (wave) {
        case Wave::Sine:
            return h == 1 ? 1. : 0.;
        case Wave::Triangle:
            return h % 2 ? (h % 4 == 1 ? .81 : -.81) / (n * n) : 0.;
        case Wave::Saw:
            return -.637 / n;
        case Wave::Pulse:
            return 0.;
        case Wave::Bell:
            return h == 1 ? .77 : h == 3 ? .29 : h == 7 ? .18 : h == 12 ? .075 : 0.;
        case Wave::Reed:
            return (h % 2 ? .84 : -.24) * std::exp(-.043 * n) / std::sqrt(n);
        case Wave::Hollow:
            return h % 2 ? .84 / (n * std::sqrt(n)) : 0.;
        case Wave::Formant:
            return .43 / n + .32 * std::exp(-1.2 * (n - 3) * (n - 3)) +
                   .18 * std::exp(-.45 * (n - 6) * (n - 6));
        case Wave::Drawbar: {
            constexpr double stops[] = {0, .67, .48, .36, .12, .06, .18, 0, .12};
            return h <= 8 ? stops[h] : 0.;
        }
        case Wave::Arc:
            return h == 1 ? .88 : h % 2 ? 0. : -.77 / (n * n - 1.);
        case Wave::Chime:
            return h == 1 ? .59 : h == 4 ? -.26 : h == 9 ? .32 : h == 15 ? .19 : h == 22 ? -.1 : 0.;
        case Wave::Nasal:
            return .32 / n + .49 * std::exp(-1.9 * (n - 2.) * (n - 2.)) -
                   .22 * std::exp(-.45 * (n - 5.) * (n - 5.));
        case Wave::Fifth:
            return h == 1 ? .72 : (h % 3 == 0 ? 1.4 : .29) / n * std::exp(-.062 * n);
        case Wave::Spike:
            return -.37 * std::exp(-.095 * (n - 1.)) - .12 / n;
        case Wave::Comb:
            return h % 5 == 1 ? .85 / std::sqrt(n) * std::exp(-.03 * n) : h % 5 == 4 ? -.34 / n : 0.;
        case Wave::Octaves:
            return (h & (h - 1)) == 0 ? .75 / std::sqrt(n) : 0.;
        case Wave::Count:
            break;
        }
        return 0.;
    }

  public:
    WaveBank() {
        for (size_t w = 0; w < data.size(); ++w) {
            int h = 1;
            for (int band = 0; band < levels; ++band) {
                auto& table = data[w][band];
                if (band)
                    table = data[w][band - 1];
                for (; h <= (1 << band); ++h) {
                    double c = coefficient(Wave(w), h);
                    if (c == 0)
                        continue;
                    for (int i = 0; i < length; ++i)
                        table[i] +=
                            float(c * sine.y[(i * h * (SinTable::size / length)) % SinTable::size]);
                }
                table[length] = table[0];
            }
        }
    }
    struct Lookup {
        const float* a = nullptr;
        const float* b = nullptr;
        double t = 0;
        double sample(double phase) const {
            double x = phase * length;
            int i = std::min(length - 1, int(x));
            double y0 = a[i] + t * (b[i] - a[i]);
            double y1 = a[i + 1] + t * (b[i + 1] - a[i + 1]);
            return y0 + (x - i) * (y1 - y0);
        }
    };
    Lookup select(Wave wave, double harmonics) const {
        auto& tables = data[size_t(wave == Wave::Pulse ? Wave::Saw : wave)];
        int b = std::clamp(std::ilogb(std::max(1., harmonics)), 0, levels - 1);
        return {tables[std::max(0, b - 1)].data(), tables[b].data(), unit(harmonics / (1 << b) - 1.)};
    }
};
inline const WaveBank& bank() {
    static const WaveBank tables;
    return tables;
}
} // namespace lac

#include "revision.hpp"

namespace lac::edit {
const Chord& sounding(const Changes& changes, double beat) {
    auto it = std::upper_bound(changes.begin(), changes.end(), beat,
                               [](double t, const Chord& c) { return t < c.at; });
    return *std::prev(it);
}

namespace {
int closest(int center, int pc) {
    return center + (pc - center + 126) % 12 - 6;
}
int voice(int center, const Chord& c, int aim, int last) {
    int result = center;
    double best = 1.e9;
    for (int interval : c.intervals) {
        int n = closest(aim, c.root + interval);
        if (n < 21 || n > 108)
            continue;
        double cost = std::abs(n - aim) + .24 * std::abs(n - center) +
                      .33 * std::abs(n - last) + (last == n ? 3.5 : 0);
        if (cost < best) {
            best = cost;
            result = n;
        }
    }
    return result;
}
} // namespace

// Seed each bar separately so changing one part never re-rolls another.
// Anchor the new phrase to the register and last attack of its surroundings.
Arr regenerate(const Part& part, const Changes& changes, const std::vector<Bar>& bars,
               const Range& span, uint32_t seed, double density, const std::string& role, double swing) {
    const bool drum = part.sound->drum(), bass = role == "bass", comp = role == "chords";
    std::vector<int> keys;
    int last = -1, landing = -1;
    for (auto& n : part.notes) {
        keys.push_back(n.midi);
        if (n.at < span.start)
            last = n.midi;
        if (n.at >= span.end && landing < 0)
            landing = n.midi;
    }
    std::sort(keys.begin(), keys.end());
    int center = std::clamp(keys[keys.size() / 2], 30, 96);
    if (last < 0)
        last = center;
    Arr notes;
    for (int b = span.first - 1; b < span.last; ++b) {
        auto bar = bars[b];
        Rng rng{mix32(seed ^ part.seed ^ mix32(uint32_t(b)))};
        auto chance = [&](double p) { return rng.bipolar() < 2. * p - 1.; };
        auto add = [&](double at, int midi, double dur, double vel) {
            if (notes.size() == event_limit)
                throw Error("limit", "/bars", "Too many attacks in this range");
            double phase = at - std::floor(at);
            double offset = swing / 3 * std::min(phase, 1. - phase);
            if (at + offset < bar.end)
                at += offset;
            notes.emplace_back(Arr{at, drum ? Json("x") : Json(std::clamp(midi, 21, 108)),
                                   std::min(dur, bar.end - at), vel});
        };
        double grid = density < .32 ? 1. : .5;
        if (drum && density > .8)
            grid = .25;
        if (comp)
            grid = density < .45 ? 2 : 1;
        const int direction = chance(.5) ? 1 : -1;
        for (int i = 0; bar.start + i * grid < bar.end; ++i) {
            double t = bar.start + i * grid;
            bool down = !i, strong = std::fmod(t - bar.start, 1.) == 0;
            double vel = (down ? .84 : strong ? .72 : .59) + .063 * rng.bipolar();
            if (drum) {
                bool kick = part.sound->key == 35 || part.sound->key == 36;
                bool snare = part.sound->key == 38 || part.sound->key == 40;
                bool accent = snare ? std::fmod(t - bar.start, 2.) == 1. :
                              kick ? std::fmod(t - bar.start, 2.) == 0. : strong;
                if (accent || (down && (!snare || bar.end - bar.start <= 1)) || chance(density * (kick || snare ? .32 : .92)))
                    add(t, 0, std::min(.19, grid), accent ? .87 : vel * .79);
                continue;
            }
            if (!down && !chance(density * (strong ? 1.25 : .82) + (strong ? .18 : 0)))
                continue;
            const auto& c = sounding(changes, t);
            double duration = grid * (.72 + .22 * density);
            if (comp) {
                for (int d : c.intervals)
                    add(t, closest(center, c.root + d), duration, vel * .8);
            } else if (bass) {
                int pc = c.bass;
                if (!down && t + grid >= bar.end && density > .55) {
                    int next = sounding(changes, bar.end).bass;
                    pc = next + (chance(.5) ? 1 : -1);
                } else if (!down) {
                    pc = c.root + c.intervals[size_t(i + (chance(.5) ? 1 : 0)) % c.intervals.size()];
                }
                last = closest(center, pc);
                add(t, last, duration, vel);
            } else {
                double phase = (t - bar.start) / (bar.end - bar.start);
                int aim = int(std::round(center + direction * 5 * std::sin(pi * phase) + 3 * rng.bipolar()));
                if (landing >= 0 && span.end - t <= 1)
                    aim = (aim + landing) / 2;
                last = voice(center, c, aim, last);
                add(t, last, duration, vel);
            }
        }
    }
    return notes;
}
} // namespace lac

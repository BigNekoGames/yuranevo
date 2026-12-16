#include "music.hpp"
#include <limits>

namespace lac {
namespace {
int letter(std::string_view& s, const std::string& path) {
    constexpr std::string_view names = "CDEFGAB";
    constexpr int keys[] = {0, 2, 4, 5, 7, 9, 11};
    auto i = s.empty() ? names.npos : names.find(s.front());
    if (i == names.npos)
        throw Error("pitch", path, "Use A..G with optional # or b");
    s.remove_prefix(1);
    int n = keys[i];
    if (!s.empty() && (s.front() == 'b' || s.front() == '#')) {
        n += s.front() == 'b' ? -1 : 1;
        s.remove_prefix(1);
    }
    return n;
}
int pc(int n) {
    return (n % 12 + 12) % 12;
}
int close_to(int n, int center) {
    return center + pc(n - center + 6) - 6;
}
using Keys = std::vector<int>;

// Search rotations and registers. Keep common tones close, but charge for
// moving too far from the requested register to prevent a gradual drift.
Keys lead(const Chord& c, int base, const Keys& last) {
    Keys tones;
    for (int interval : c.intervals)
        tones.push_back(pc(c.root + interval));
    std::sort(tones.begin(), tones.end());
    double best = std::numeric_limits<double>::max();
    Keys result;
    for (size_t rot = 0; rot < tones.size(); ++rot) {
        for (int shift : {-12, 0, 12}) {
            Keys candidate;
            for (int key : tones)
                candidate.push_back(base + key + shift);
            double center = .5 * (candidate.front() + candidate.back());
            double cost = .31 * std::pow(center - (base + 6), 2);
            for (int key : candidate) {
                int jump = 12;
                for (int previous : last)
                    jump = std::min(jump, std::abs(key - previous));
                if (!last.empty())
                    cost += jump * jump;
            }
            if (cost < best) {
                best = cost;
                result = candidate;
            }
        }
        tones.push_back(tones.front() + 12);
        tones.erase(tones.begin());
    }
    return result;
}

struct Hit {
    double at, vel;
};
struct Rhythm {
    int length;
    std::vector<Hit> hits;
};
const std::map<std::string_view, Rhythm> drums = {
    {"four", {4, {{0, .95}, {1, .82}, {2, .91}, {3, .84}}}},
    {"backbeat", {4, {{1, .83}, {3, .89}}}},
    {"offbeat", {2, {{.5, .69}, {1.5, .61}}}},
    {"eighths", {2, {{0, .67}, {.5, .43}, {1, .6}, {1.5, .46}}}},
    {"sixteenths",
     {2,
      {{0, .69}, {.25, .31}, {.5, .53}, {.75, .35}, {1, .62}, {1.25, .37}, {1.5, .55}, {1.75, .41}}}},
    {"skip", {4, {{0, .95}, {1.5, .67}, {2.75, .84}, {3.5, .56}}}},
    {"clave", {8, {{0, .81}, {1.5, .72}, {3, .68}, {5, .77}, {6, .68}}}},
    {"swing_ride", {4, {{0, .57}, {1, .78}, {1.5, .41}, {2, .58}, {3, .73}, {3.5, .48}}}},
    {"brushes", {4, {{.5, .28}, {1, .72}, {1.75, .39}, {2.5, .3}, {3, .65}, {3.5, .31}}}}};
} // namespace

int pitch_class(const std::string& name, const std::string& path) {
    std::string_view remaining(name);
    int result = letter(remaining, path);
    if (!remaining.empty())
        throw Error("pitch", path, "Use a pitch class without octave, e.g. F# or Bb");
    return pc(result);
}

int pitch(const Json& j, const std::string& path, bool drum) {
    auto name = j.as<std::string>();
    if (drum) {
        if (name && *name == "x")
            return -1;
        throw Error("pitch", path, "Drums use the string x");
    }
    int n;
    if (auto v = j.as<double>()) {
        if (*v < 21 || *v > 108 || *v != std::floor(*v))
            throw Error("pitch", path, "Use an integer MIDI pitch 21..108");
        return int(*v);
    } else if (name) {
        std::string_view rest(*name);
        n = letter(rest, path);
        if (rest.size() != 1 || rest[0] < '0' || rest[0] > '8')
            throw Error("pitch", path, "Expected a note such as C4 or Bb3");
        n += (rest[0] - '0' + 1) * 12;
    } else
        throw Error("type", path, "Expected a note name or MIDI integer");
    if (n < 21 || n > 108)
        throw Error("pitch", path, "Pitch outside A0..C8");
    return n;
}

Chord chord(double at, const std::string& name, const std::string& path) {
    static const std::map<std::string_view, Keys> shapes = {
        {"", {0, 4, 7}},           {"maj", {0, 4, 7}},
        {"m", {0, 3, 7}},          {"5", {0, 7}},
        {"dim", {0, 3, 6}},        {"aug", {0, 4, 8}},
        {"sus2", {0, 2, 7}},       {"sus4", {0, 5, 7}},
        {"6", {0, 4, 7, 9}},       {"m6", {0, 3, 7, 9}},
        {"7", {0, 4, 7, 10}},      {"maj7", {0, 4, 7, 11}},
        {"m7", {0, 3, 7, 10}},     {"dim7", {0, 3, 6, 9}},
        {"m7b5", {0, 3, 6, 10}},   {"7sus4", {0, 5, 7, 10}},
        {"add9", {0, 4, 7, 14}},   {"madd9", {0, 3, 7, 14}},
        {"9", {0, 4, 7, 10, 14}},  {"maj9", {0, 4, 7, 11, 14}},
        {"m9", {0, 3, 7, 10, 14}}, {"7b9", {0, 4, 7, 10, 13}},
        {"13", {0, 4, 7, 10, 21}}};
    std::string_view rest(name);
    int root = pc(letter(rest, path)), bass = root;
    auto slash = rest.find('/');
    auto shape = shapes.find(rest.substr(0, slash));
    if (shape == shapes.end())
        throw Error("chord", path, "Unknown chord quality");
    if (slash != rest.npos) {
        rest.remove_prefix(slash + 1);
        bass = pc(letter(rest, path));
        if (!rest.empty())
            throw Error("chord", path, "Expected a single slash bass such as G/B");
    }
    return {at, root, bass, shape->second};
}

std::vector<Note> generate(const Changes& changes, const Pattern& pattern, int octave, double start,
                           double end, const std::string& path) {
    std::string_view name = pattern.name;
    std::vector<Note> out;
    auto add = [&](double at, int midi, double dur, double vel, Art art = Art::Normal) {
        if (at >= end || dur <= 0)
            return;
        if (out.size() >= event_limit)
            throw Error("limit", path, "Too many generated notes");
        out.push_back({at, std::min(end - at, dur), vel, midi, art});
    };
    if (auto r = drums.find(name); r != drums.end()) {
        for (double t = start; t < end; t += r->second.length)
            for (auto hit : r->second.hits)
                add(t + hit.at, -1, .16, hit.vel);
        return out;
    }
    int base = 12 * (octave + 1);
    Keys last;
    for (size_t i = 0; i < changes.size(); ++i) {
        const auto& c = changes[i];
        const auto& next = changes[(i + 1) % changes.size()];
        double a = std::max(start, c.at);
        double b = i + 1 < changes.size() ? std::min(end, next.at) : end;
        if (b <= a)
            continue;
        auto keys = lead(c, base, last);
        last = keys;
        int root = base + c.bass;
        int fifth =
            close_to(c.root + c.intervals[std::min<size_t>(2, c.intervals.size() - 1)], root + 2);
        auto block = [&](double t, double len, double v, double stroke = 0.) {
            for (size_t k = 0; k < keys.size(); ++k) {
                double offset = std::abs(stroke) * k;
                int key = stroke < 0 ? keys[keys.size() - 1 - k] : keys[k];
                add(t + offset, key, std::min(len, b - t) - offset, v * (1. - .027 * k));
            }
        };
        if (name == "hold")
            block(a, b - a, .69);
        else if (name == "root")
            add(a, root, b - a, .82);
        else if (name == "walk") {
            for (int k = 0; a + k < b; ++k) {
                int notes[] = {root, close_to(c.root + c.intervals[1], root + 3), fifth, root + 7};
                int n = notes[k % 4];
                if (k && b - (a + k) <= 1.) {
                    int target = close_to(next.bass, root + 2);
                    n = target > root ? target - 1 : target + 1;
                }
                add(a + k, n, std::min(.89, b - a - k), k % 2 ? .69 : .83);
            }
        } else if (name == "power" || name == "pedal") {
            // Keep the two parts locked while respecting inversions on bass.
            int key = base + c.root;
            int upper = key + c.intervals[std::min<size_t>(2, c.intervals.size() - 1)];
            for (double t = a; t < b; t += 4) {
                for (int tick : {0, 3, 4, 6, 10, 12, 14}) {
                    double pos = t + tick * .25;
                    if (pos >= b)
                        break;
                    bool mute = tick == 3 || tick == 4 || tick == 10 || tick == 14;
                    auto art = mute ? Art::Mute : Art::Normal;
                    auto len = std::min(b - pos, mute ? .22 : tick == 12 ? .44 : .65);
                    if (name == "pedal") {
                        add(pos, tick == 14 ? fifth : root, len, mute ? .63 : .84);
                    } else {
                        add(pos, key, len, mute ? .65 : .82, art);
                        if (!mute)
                            add(pos + .012, upper, len - .012, .69);
                    }
                }
            }
        } else if (name == "push") {
            for (double t = a; t < b; t += 4) {
                for (int tick : {0, 6, 11, 14}) {
                    double pos = t + tick * .25;
                    if (pos >= b)
                        break;
                    int key = tick == 6 ? fifth : tick == 11 ? root + 12 : root;
                    add(pos, key, std::min(b - pos, tick < 10 ? .95 : .38), tick ? .7 : .83);
                }
            }
        } else if (name == "stabs") {
            for (double t = a; t < b; t += 4) {
                block(t, .38, .76);
                block(t + 1.5, .31, .57);
                block(t + 3, .43, .65);
            }
        } else if (name == "bass" || name == "ostinato") {
            const bool pulse = name == "ostinato";
            for (double t = a; t < b; t += 4) {
                int line[] = {root, root + 12, fifth, root + 12, root, fifth, root + 12, fifth};
                for (int k = 0; k < 8 && t + k * .5 < b; ++k) {
                    if (!pulse && k != 0 && k != 3 && k != 4 && k != 7)
                        continue;
                    double pos = t + k * .5;
                    int n = pulse ? line[k] : k == 0 || k == 7 ? root : fifth;
                    add(pos, n,
                        std::min(b - pos, pulse   ? .38
                                          : k % 2 ? .32
                                                  : 1.20),
                        k % 4 == 0 ? .85
                        : k % 2    ? .54
                                   : .69);
                }
            }
        } else if (name == "arp" || name == "ripple") {
            double step = name == "arp" ? .5 : .25;
            int n = int(keys.size());
            for (int k = 0; a + k * step < b; ++k) {
                int pos = k % (2 * n);
                int key = pos == n ? keys[0] + 12 : keys[pos < n ? pos : 2 * n - pos];
                double t = a + k * step;
                add(t, key, std::min(b - t, step * 1.41), k % 4 == 0 ? .76 : k % 2 ? .53 : .62);
            }
        } else {
            // Place syncopations on the part's grid, independent of changes.
            static const std::map<std::string_view, Rhythm> rhythm = {
                {"shuffle", {4, {{0,.68}, {.5,.46}, {1,.77}, {1.5,.42}, {2,.68}, {2.5,.43}, {3,.77}, {3.5,.4}}}},
                {"chops", {4, {{0,.7}, {.75,.46}, {1.5,.64}, {1.75,.39}, {2.25,.58}, {2.75,.49}, {3.5,.69}}}},
                {"skank", {4, {{.5,.69}, {1.5,.77}, {2.5,.65}, {3.5,.77}}}},
                {"partido", {8, {{0,.7}, {.75,.45}, {1.5,.68}, {2.25,.5}, {3,.64}, {3.5,.42}, {4.5,.57}, {5,.61}, {5.75,.46}, {6.5,.68}, {7.25,.52}}}},
                {"montuno", {8, {{0,.63}, {.5,.48}, {1.5,.7}, {2.5,.55}, {3,.61}, {3.5,.45}, {4.5,.56}, {5,.61}, {6,.68}, {6.5,.47}, {7.5,.6}}}},
                {"tresillo", {4, {{0,.78}, {1.5,.69}, {3,.77}}}},
                {"jig_step", {3, {{0,.79}, {1,.43}, {1.5,.71}, {2.5,.45}}}},
                {"rasgueo", {4, {{0,.8}, {.75,.48}, {1,.62}, {1.5,.68}, {2,.78}, {2.75,.4}, {3,.71}, {3.25,.42}, {3.5,.53}, {3.75,.39}}}},
                {"interlock", {4, {{.25,.56}, {1,.65}, {1.75,.48}, {2.5,.61}, {3.25,.52}, {3.75,.4}}}},
                {"comp", {4, {{0, .72}, {1.5, .55}, {2.5, .65}, {3.75, .39}}}},
                {"bossa",
                 {8, {{0, .7}, {1.5, .56}, {2.5, .64}, {4, .65}, {5, .51}, {6.5, .64}, {7.5, .42}}}},
                {"waltz", {3, {{1, .64}, {2, .49}}}},
                {"strum", {4, {{0, .8}, {1, .56}, {1.5, .48}, {2.5, .61}, {3, .67}, {3.5, .41}}}}};
            const auto& r = rhythm.at(name);
            for (double t = start + std::floor((a - start) / r.length) * r.length; t < b;
                 t += r.length) {
                for (auto h : r.hits) {
                    double pos = t + h.at;
                    if (pos < a || pos >= b)
                        continue;
                    bool up = h.at != std::floor(h.at);
                    double stroke = name == "strum" ? (up ? -.021 : .032) : .006;
                    double len = name == "waltz" ? .68 : name == "strum" ? .48 : h.vel < .5 ? .2 : .72;
                    if (name == "skank" || name == "chops")
                        len = .15;
                    else if (name == "rasgueo") {
                        stroke = up ? -.032 : .054;
                        len = .22;
                    } else if (name == "montuno" || name == "partido" || name == "interlock" || name == "shuffle")
                        len = .33;
                    block(pos, len, h.vel, stroke);
                }
            }
        }
    }
    return out;
}
} // namespace lac

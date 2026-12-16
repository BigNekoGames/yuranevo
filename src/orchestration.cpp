#include "writing.hpp"

namespace lac::writer {
namespace {
// The lead, harmony and section boundaries already exist. A single plan
// coordinates the rhythm section and the two occasional supporting voices.
struct Bar {
    double energy;
    bool fill, close, answer, sustain;
    std::string chords, bass;
};

struct Colours {
    const char *answer, *sustain;
};
const std::map<std::string_view, Colours> colours = {{"chamber", {"clarinet", "chamber_strings"}},
                                                     {"waltz", {"flute", "strings"}},
                                                     {"silk", {"shamisen", "sho"}},
                                                     {"sand", {"qanun", "muted_strings"}},
                                                     {"river", {"kalimba", "harmonium"}},
                                                     {"folk", {"mandolin", "violin"}},
                                                     {"jazz", {"vibes", "jazz_guitar"}},
                                                     {"bossa", {"piano", "muted_strings"}},
                                                     {"odd", {"clarinet", "flute_stop"}},
                                                     {"rock", {"muted_guitar", "rock_organ"}},
                                                     {"lofi", {"music_box", "pad"}},
                                                     {"electro", {"pulse", "pad"}},
                                                     {"club", {"clavinet", "poly_cloud"}},
                                                     {"chip", {"celesta", "pulse"}},
                                                     {"ambient", {"glass_harp", "muted_strings"}},
                                                     {"vocal", {"flute", "strings"}}};

double level(const Brief& b, const Section& s, int local) {
    if (s.energy >= 0.)
        return s.energy;
    const double phase = double(local + 1) / s.bars;
    double e = .54;
    if (s.name == "intro")
        e = .06 + .32 * phase;
    else if (s.name == "outro")
        e = .56 - .46 * phase;
    else if (s.name == "verse")
        e = .34 + .16 * phase;
    else if (s.name == "chorus")
        e = .92;
    else if (s.name == "solo")
        e = .58 + .24 * phase;
    else if (s.name == "variation")
        e = .67;
    else if (s.name == "bridge")
        e = .22 + .38 * phase;
    else if (s.name == "reprise")
        e = .84 - .19 * phase;
    else if (s.name.size() == 1) {
        // Repeated two-bar letters still form a larger, eight-bar arc.
        constexpr double arc[] = {.35, .46, .55, .63, .43, .55, .79, .86};
        e = arc[(s.first + local) % 8] + .08 * std::min(2, s.first / 8);
        if (s.family == 2)
            e *= .67;
    }
    if (b.modern() && s.name.size() == 1 && std::string_view(b.style.id) == "rock")
        e += .15;
    if (b.arrangement == "full")
        e += .18;
    if (b.arrangement == "sparse")
        e *= .56;
    return std::clamp(e, 0., 1.);
}

std::string harmony_pattern(const Brief& b, const Section& s, double energy, int bar, bool close) {
    std::string_view base = b.style.pattern;
    if (close || energy < .22)
        return "hold";
    if (base == "waltz")
        return energy > .84 && bar % 2 ? "arp" : "base";
    if (base == "bossa")
        return energy < .41 ? "arp" : "base";
    if (base == "strum")
        return energy < .45 || s.name == "bridge" ? "arp" : "base";
    if (base == "arp" || base == "ripple") {
        if (energy < .36)
            return "hold";
        if (base == "ripple" && energy < .6)
            return "arp";
        if (energy > .8 && bar % 4 == 2)
            return "ripple";
        return "base";
    }
    if (base == "hold")
        return energy > .68 && bar % 4 < 2 ? "arp" : "base";
    if (s.name == "solo" && bar % 4 == 1)
        return "rest";
    if (energy < .38)
        return "hold";
    if (energy > .7 && bar % 4 == 2)
        return "arp";
    return "base";
}

std::string bass_pattern(const Brief& b, double energy, int bar, bool close) {
    if (energy < .21)
        return "rest";
    if (close)
        return "root";
    if (energy < .42)
        return "root";
    std::string_view base = b.style.line;
    if (base == "walk" && energy < .51)
        return "bass";
    if (base == "ostinato" && energy < .64)
        return "bass";
    if (base == "root" && energy > .7 && b.style.bar == 4. && bar % 2 == 1)
        return "bass";
    if (base == "bass" && bar % 4 == 3 && energy > .72)
        return "walk";
    return "base";
}

std::vector<Bar> make_plan(const Brief& b) {
    std::vector<Bar> bars;
    for (auto& s : b.sections) {
        for (int local = 0; local < s.bars; ++local) {
            int i = s.first + local;
            bool close = i + 1 == b.bars && !b.loop;
            bool boundary = local + 1 == s.bars && s.name.size() > 1;
            bool phrase = boundary || (i + 1) % 4 == 0;
            double energy = level(b, s, local);
            bool fill = !close && phrase && energy >= .43 && b.style.pulses > 0;
            bool reply = !close && energy > .33 && (local % 2 || boundary || s.name == "bridge") &&
                         s.name != "solo" && b.arrangement != "sparse";
            bool sustain = !close && energy >= .72 && s.name != "solo" && b.arrangement != "sparse";
            auto chords = harmony_pattern(b, s, energy, i, close);
            auto bass = bass_pattern(b, energy, i, close);
            if (b.modern() && !close)
                texture(b, i, energy, chords, bass);
            // Change a single chair at the end of a phrase. Avoid a
            // simultaneous break in the bass and the chordal instrument.
            if (!close && phrase && energy >= .43 && i > 0 && s.name != "solo") {
                auto choice = stream(b.arrangement_seed, 359, i);
                double turn = unit_random(choice);
                if (turn < .23 && energy < .78)
                    chords = "hold";
                else if (turn < .45)
                    bass = "root";
                else if (turn < .66 && std::string_view(b.style.pattern) != "waltz")
                    chords = std::string_view(b.style.pattern) == "arp" ? "hold" : "arp";
            }
            bars.push_back({energy, fill, close, reply, sustain, chords, bass});
        }
    }
    return bars;
}

// Merge equal cues. In particular, bossa keeps its two-bar syncopation
// and chord inversions can carry through contiguous accompaniment.
class Timeline {
    Arr points;
    std::string previous;
    double lastGain = 0;

  public:
    bool playing = false;
    void add(double beat, const std::string& pattern, double gain) {
        gain = pattern == "rest" ? 1. : std::round(gain * 20.) / 20.;
        if (previous == pattern && gain == lastGain)
            return;
        previous = pattern;
        lastGain = gain;
        playing |= pattern != "rest";
        points.emplace_back(Arr{beat, pattern, gain});
    }
    void apply(Obj& part) { part["phrases"] = std::move(points); }
};

Arr drums(const Brief& b, const std::vector<Bar>& bars, const Arr& original, const std::string& id) {
    const bool kick = id == "low", high = id == "high";
    std::map<double, double> hits;
    for (auto& entry : original) {
        auto& row = *entry.as<Arr>();
        double t = *row[0].as<double>();
        int bar = int(t / b.style.bar);
        auto& plan = bars[bar];
        double beat = t - bar * b.style.bar;
        if (plan.close && (!kick || beat > 0) && !(b.ending == "stop" && beat == .5))
            continue;
        if (plan.energy < (kick ? .28 : high ? .4 : .49))
            continue;
        if (plan.energy < .52 && beat != std::floor(beat) && !plan.close)
            continue;
        auto rng = stream(b.rhythm_seed, high ? 319 : kick ? 315 : 317, int(t * 4));
        if (high && beat != std::floor(beat) && unit_random(rng) > .58 + plan.energy * .42)
            continue;
        double v = *row[3].as<double>();
        hits[t] = v * (.63 + .43 * plan.energy + .05 * rng.bipolar());
    }
    for (size_t i = 0; i < bars.size(); ++i) {
        const auto& bar = bars[i];
        if (!bar.fill)
            continue;
        double end = (i + 1) * b.style.bar;
        auto rng = stream(b.rhythm_seed, 331, int(i));
        if (high)
            hits.erase(end - .25);
        else if (!kick) {
            hits[end - .5] = .53;
            if (bar.energy > .7)
                hits[end - .25] = .38 + .16 * unit_random(rng);
        } else if (bar.energy > .66 && std::string_view(b.style.id) != "club" && unit_random(rng) < .63)
            hits[end - .75] = .58;
    }
    Arr notes;
    for (auto [at, v] : hits)
        notes.emplace_back(Arr{at, "x", .17, std::round(v * 1000.) / 1000.});
    return notes;
}

// Find room for an answer after an actual release. A short response
// descends when the line rises and vice versa, anchored to the chord.
Arr answers(const Brief& b, const std::vector<Bar>& bars, const Changes& changes, const Arr& notes) {
    Arr response;
    double previous = -2 * b.style.bar;
    size_t chordIndex = 0;
    auto value = [&](size_t index, int field) {
        return *notes[index].as<Arr>()->at(field).as<double>();
    };
    for (size_t i = 0; i + 1 < notes.size(); ++i) {
        double onset = value(i, 0);
        int bar = int(onset / b.style.bar);
        if (!bars[bar].answer || onset - previous < b.style.bar * 1.5)
            continue;
        double start = std::ceil((onset + value(i, 2)) * 4.) * .25;
        double end = std::min(value(i + 1, 0), (bar + 1) * b.style.bar);
        if (end - start < .5)
            continue;
        previous = onset;
        int direction = i && value(i, 1) > value(i - 1, 1) ? -1 : 1;
        int target = std::clamp(int(value(i, 1)) - 4, 55, 71);
        for (int step = 0; step < 3 && start + .25 <= end; ++step, start += .5) {
            while (chordIndex + 1 < changes.size() && changes[chordIndex + 1].at <= start)
                ++chordIndex;
            const auto& c = changes[chordIndex];
            int best = 60, cost = 1000;
            for (int interval : c.intervals) {
                int pitch = c.root + interval;
                pitch += 12 * int(std::round((target - pitch) / 12.));
                int distance = std::abs(pitch - target);
                if (distance < cost) {
                    best = pitch;
                    cost = distance;
                }
            }
            response.emplace_back(
                Arr{start, best, std::min(.42, (end - start) * .84), .65 - .09 * step});
            target = best + direction * 3;
        }
    }
    return response;
}
} // namespace

void orchestrate(const Brief& b, const Changes& changes, Arr& parts, Obj& info) {
    auto bars = make_plan(b);
    const auto& colour = colours.at(b.style.id);
    Timeline comp, bass, sustain;
    Arr plan;
    for (int i = 0; i < b.bars; ++i) {
        const auto& bar = bars[i];
        double t = i * b.style.bar;
        comp.add(t, bar.chords, .76 + .30 * bar.energy);
        bass.add(t, bar.bass, .7 + .36 * bar.energy);
        sustain.add(t, bar.sustain ? "base" : "rest", .79);
        if (bar.close && b.ending == "stop") {
            comp.add(t + .31, "rest", 1);
            comp.add(t + .5, "hold", 1);
            comp.add(t + .81, "rest", 1);
            if (bar.bass != "rest") {
                bass.add(t + .31, "rest", 1);
                bass.add(t + .5, "root", 1);
                bass.add(t + .81, "rest", 1);
            }
        }
        plan.emplace_back(Obj{{"bar", i + 1},
                              {"energy", std::round(1000 * bar.energy) / 1000},
                              {"chords", bar.chords},
                              {"bass", bar.bass},
                              {"fill", bar.fill},
                              {"sustain", bar.sustain}});
    }
    info["bars"] = std::move(plan);
    const auto& melody = *parts.front().as<Obj>()->at("notes").as<Arr>();
    auto reply = answers(b, bars, changes, melody);
    Arr result;
    for (auto& entry : parts) {
        auto& part = std::get<Obj>(entry.value);
        auto id = *part.at("id").as<std::string>();
        if (id == "chords")
            comp.apply(part);
        else if (id == "bass") {
            if (!bass.playing)
                continue;
            bass.apply(part);
        } else if (id != "theme") {
            auto hits = drums(b, bars, *part.at("notes").as<Arr>(), id);
            if (hits.empty())
                continue;
            part["notes"] = std::move(hits);
        }
        result.push_back(std::move(entry));
    }
    if (!reply.empty()) {
        auto echo = track(find_sound(colour.answer, "/style"), "answer", -6.8, .36, .24);
        echo["notes"] = std::move(reply);
        result.emplace_back(std::move(echo));
    }
    if (sustain.playing) {
        auto layer = track(find_sound(colour.sustain, "/style"), "sustain", -14., .25, .32);
        layer["pattern"] = "hold";
        layer["octave"] = 3;
        sustain.apply(layer);
        result.emplace_back(std::move(layer));
    }
    Arr instruments;
    for (const auto& entry : result) {
        auto& part = *entry.as<Obj>();
        instruments.emplace_back(
            Obj{{"id", part.at("id")},
                {"sound", part.count("patch") ? part.at("patch") : part.at("instrument")}});
    }
    info["ensemble"] = std::move(instruments);
    parts = std::move(result);
}
} // namespace lac::writer

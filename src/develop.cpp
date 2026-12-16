#include "writing.hpp"
#include <limits>

namespace lac::writer {
namespace {
using Steps = std::vector<int>;

// Build the call once per family. Alternate short steps with a leap and
// recovery. The answer starts at the end of the call and turns back.
Steps subject(const Brief& b, int family) {
    if (!b.motif.empty())
        return b.motif;
    if (b.modern())
        return subject_shape(b, family);
    auto rng = stream(b.melody_seed, 211, family);
    int direction = unit_random(rng) < .68 ? 1 : -1;
    int start = int(unit_random(rng) * 4) + family % 2;
    int leap = unit_random(rng) < .6 ? 2 : 3;
    int neighbor = unit_random(rng) < .56 ? 1 : -1;
    return {start,
            start + direction,
            start + direction * (1 + leap),
            start + direction * leap,
            start + direction * leap + neighbor,
            start + direction,
            start + direction * 2,
            start};
}

double activity(const Section& s) {
    if (s.name == "intro" || s.name == "outro")
        return -.28;
    if (s.name == "solo")
        return .24;
    if (s.name == "chorus" || s.name == "variation")
        return .09;
    if (s.name == "bridge")
        return -.09;
    return 0.;
}

// Restate the opening call every eight bars. An explicit theme or reprise
// recalls both bars even when an intro has already used the same family.
bool recall_head(const Section& s, int local) {
    if (s.name == "A" && s.first % 8 == 0)
        return local == 0;
    return (s.name == "reprise" || s.name == "theme") && local < 2;
}

Steps attacks(const Brief& b, const Section& s, int local) {
    const auto& shape = phrases.at(b.style.id);
    auto grid = local % 2 ? shape.answer : shape.call;
    if (b.modern())
        grid = pulse_grid(b, s.family, local % 2 != 0);
    const int bar = s.first + local;
    if (bar == b.bars - 1 && !b.loop)
        return closing_grid(b);
    auto theme = stream(b.rhythm_seed, 135, 2 * s.family + local % 2);
    auto variation = stream(b.rhythm_seed, 157, bar);
    bool recall = recall_head(s, local);
    bool repeat = s.visit != 0 || local >= 2 || s.name == "variation";
    double change = !recall && repeat ? b.rhythm_heat.rate(b.variation) : 0.;
    const double density = std::clamp(b.density + activity(s), 0., 1.);
    Steps result;
    for (size_t i = 0; i < grid.size(); ++i) {
        bool anchor = i == 0 || i == grid.size() / 2;
        double base = unit_random(theme);
        // Preserve the opening gesture. Vary the remaining attacks in
        // sixteenth-note positions native to the style, never by micro-jitter.
        if (i >= 2 && unit_random(variation) < change)
            base = unit_random(variation);
        if (anchor || base < density)
            result.push_back(grid[i]);
    }
    if (change > 0 && result.size() > 2 && unit_random(variation) < change) {
        // A held note instead of the final pickup, or two shorter notes.
        int gap = int(b.style.bar * 4) - result.back();
        if (gap >= 4 && density > .3)
            result.push_back(result.back() + gap / 2);
        else if (result.back() != grid[grid.size() / 2])
            result.pop_back();
    }
    // Let the accompaniment answer. Keep enough attacks for the motif,
    // and keep the initial statement intact when the theme returns.
    if (s.name == "intro" && local == 0) {
        result.erase(result.begin(), result.begin() + result.size() / 2);
    } else if (!recall && change > 0 && result.size() > 2) {
        auto phrasing = stream(b.rhythm_seed, 257, bar);
        double rest = unit_random(phrasing);
        if (rest < change * (local % 2 ? .52 : .24))
            result.erase(result.begin());
        else if (rest > 1. - change * .28 && local % 2 && result.size() >= 4)
            result.resize(result.size() - 2);
    }
    return result;
}

Steps contour(const Brief& b, const Section& s, int local) {
    auto motif = subject(b, s.family);
    const int first = motif.front();
    const bool answer = local % 2 != 0;
    if (answer) {
        if (b.modern() && b.motif.empty() && s.family % 2) {
            // Answer an opening leap with a stepwise descent.
            std::rotate(motif.begin(), motif.begin() + motif.size() / 2, motif.end());
            motif.back() = first;
        } else
            std::reverse(motif.begin(), motif.end());
    }
    auto rng = stream(b.melody_seed, 181, s.first + local - local % 2);
    bool recall = recall_head(s, local);
    bool transform = !recall && (local >= 2 || s.visit || s.name == "variation" || s.name == "solo") &&
                     unit_random(rng) < b.melody_heat.rate(b.variation);
    int lift = 0;
    if (s.name == "chorus")
        lift = 3;
    if (s.name == "bridge")
        lift = -2;
    if (s.name == "solo")
        lift = 2;
    if (transform) {
        int technique = b.melody_heat.pick(rng, {2, 2, 1, 0});
        if (technique == 0) {
            for (auto& step : motif)
                step = 2 * first - step; // inversion
        } else if (technique == 1) {
            std::reverse(motif.begin(), motif.end());
        } else if (technique == 2) {
            lift += unit_random(rng) < .5 ? 2 : -2; // sequence
        } else if (motif.size() > 2) {
            motif[motif.size() - 2] += answer ? -1 : 1;
            motif.back() += answer ? -2 : 2;
        }
    }
    if (s.name == "intro" || s.name == "outro")
        motif.resize(std::min<size_t>(3, motif.size()));
    for (auto& step : motif)
        step += lift;
    return motif;
}

// Shape a melody in scale degrees, before voice leading fits the result
// to the actual chords. Fixed cells keep their rhythm across transpositions.
void develop_cell(const Brief& b, const Section& section, int local, Steps& motif, Steps& grid) {
    int bar = section.first + local;
    bool closing = !b.loop && bar == b.bars - 1;
    if (b.method == "sequence" || b.method == "ostinato" || b.method == "additive") {
        bool riff = b.method == "ostinato";
        motif = subject(b, riff ? 0 : section.family);
        if (!closing) {
            grid = attacks(b, b.sections.front(), 0); // shared attack positions
        }
        if (b.method == "additive" && !closing) {
            // Even a sparse opening can grow. Add at most one attack
            // per bar, keeping earlier positions during each build.
            const auto& source = phrases.at(b.style.id).call;
            size_t count = std::min(source.size(), size_t(2 + bar % 8));
            grid.assign(source.begin(), source.begin() + count);
        }
        if (riff) {
            motif.resize(std::min<size_t>(4, motif.size()));
            if (motif.size() > 2)
                motif[2] = motif.front();
            if (bar % 4 == 3)
                motif.back() += 2;
        } else if (b.method == "sequence") {
            for (auto& step : motif)
                step += (section.family % 2 ? 1 : -1) * (bar % 4);
        }
    } else if (b.method == "variations") {
        motif = subject(b, 0);
        int axis = motif.front();
        switch ((bar / 2) % 4) {
        case 1:
            for (auto& step : motif)
                step = 2 * axis - step;
            break;
        case 2:
            std::reverse(motif.begin(), motif.end());
            break;
        case 3:
            if (!closing && grid.size() > 2) {
                Steps slower;
                for (size_t i = 0; i < grid.size(); i += 2)
                    slower.push_back(grid[i]);
                grid = std::move(slower);
            }
            break;
        }
    } else if (b.method == "through") {
        // Each new bar has a fresh subject or develops another rotation
        // of the requested motif. Carry the previous pitch into connect().
        motif = subject(b, bar);
        if (!b.motif.empty())
            std::rotate(motif.begin(), motif.begin() + bar % motif.size(), motif.end());
        if (!closing) {
            auto changing = section;
            changing.family = bar;
            grid = attacks(b, changing, local);
        }
    } else if (b.method == "call_response") {
        motif = subject(b, section.family);
        if (bar % 2) {
            std::reverse(motif.begin(), motif.end());
            for (auto& step : motif)
                step -= 2;
        } else if (!closing && grid.size() > 2)
            grid.pop_back();
    }
    const auto custom = b.grid.find(bar % 2 ? "answer" : "call");
    if (!closing && custom != b.grid.end())
        grid = custom->second;
}

struct Target {
    int pitch;
    bool strong, final;
    const Chord* chord;
};

// Prefer the intended contour, but compare entire paths through each bar.
// Chord changes have their own anchors, including changes inside a bar.
bool contains(const std::vector<int>& steps, int pc) {
    for (auto step : steps)
        if (step % 12 == pc)
            return true;
    return false;
}
int transition(int from, int to, int direction) {
    if (from < 0)
        return 0;
    int step = to - from;
    int jump = std::abs(step);
    return (jump == 0 ? 10 : jump) + std::max(0, jump - 5) * 6 + std::max(0, jump - 8) * 35 +
           (step * direction < 0 ? 7 : 0);
}
Steps connect(const Brief& b, const Section& s, const std::vector<Target>& notes, int previous) {
    constexpr int low = 48, high = 86, count = high - low + 1;
    constexpr int inf = std::numeric_limits<int>::max() / 4;
    std::vector<Steps> links(notes.size(), Steps(count, -1));
    Steps last(count, inf);
    for (size_t i = 0; i < notes.size(); ++i) {
        auto& note = notes[i];
        auto& c = *note.chord;
        int direction = i ? note.pitch - notes[i - 1].pitch : 0;
        bool close_pair = notes.size() > 1 && i == 0 && notes.back().final && notes.back().chord == note.chord;
        Steps scores(count, inf);
        for (int pos = 0; pos < count; ++pos) {
            int pitch = low + pos;
            int offset = (pitch - c.root) % 12;
            bool consonant = contains(c.intervals, offset);
            if (close_pair && offset == 0)
                continue;
            if (note.final && offset != 0)
                continue;
            if (note.strong && !consonant)
                continue;
            if (!consonant && !contains(b.palette.steps, (pitch - s.root) % 12))
                continue;
            int difference = std::abs(pitch - note.pitch);
            int cost = difference * 4 + (difference > 4 ? difference - 4 : 0);
            // Avoid sustained minor ninths over a chord's third or root.
            if (!consonant && contains(c.intervals, (offset + 11) % 12))
                cost += 9;
            if (i == 0) {
                scores[pos] = cost + transition(previous, pitch, 0);
                continue;
            }
            for (int p = 0; p < count; ++p)
                if (last[p] != inf) {
                    int total = last[p] + cost + transition(low + p, pitch, direction);
                    if (total < scores[pos]) {
                        scores[pos] = total;
                        links[i][pos] = p;
                    }
                }
        }
        last = std::move(scores);
    }
    int best = int(std::min_element(last.begin(), last.end()) - last.begin());
    Steps result(notes.size());
    for (size_t k = notes.size(); k > 0; --k) {
        result[k - 1] = low + best;
        best = links[k - 1][best];
    }
    return result;
}

// Reserve the attack for instrument-specific gestures. The generated
// automation is ordinary score data, editable in any client.
bool play_technique(Arr& row, const Brief& b, int step, double length, bool first) {
    std::string_view play = b.style.technique;
    if (!b.modern() || play == "natural" || b.lead.family == "voice")
        return false;
    auto gesture = [&](const char* name) {
        row.emplace_back("tenuto");
        row.emplace_back(name);
    };
    if (play == "second")
        row.emplace_back(step >= 4 && step < 8 ? "accent" : "normal");
    else if (play == "dotted")
        row.emplace_back(step % 6 == 0 ? "tenuto" : "short");
    else if (play == "short" || play == "tenuto" || play == "mute")
        row.emplace_back(first && play == "mute" ? "accent" : b.style.technique);
    else if (play == "bend" && length >= .61)
        gesture("press");
    else if (play == "slide" && first)
        gesture("scoop");
    else if (play == "tap" || (play == "turn" && length >= .58)) {
        Arr pitch = play == "tap" ? Arr{Arr{0,-500}, Arr{.065,0}}
                                  : Arr{Arr{0,0}, Arr{.11,200}, Arr{.21,0}, Arr{.32,-100}, Arr{.43,0}};
        row.emplace_back(play == "tap" ? "short" : "tenuto");
        row.emplace_back(Obj{{"bend", std::move(pitch)}});
    } else if ((play == "scoop" && first) ||
               ((play == "swell" || play == "shake" || play == "fall" || play == "taper") && length >= .65))
        gesture(b.style.technique);
    else
        return false;
    return true;
}

void articulation(Arr& note, const Brief& b, double length, size_t number, bool accent) {
    if (b.lead.family == "voice") {
        constexpr const char* syllables[] = {"ma", "nei", "hu", "so", "ma", "sha", "nei", "hu"};
        note.emplace_back("normal");
        note.emplace_back(syllables[number % 8]);
    } else if (length >= .92 && b.lead.family == "wind") {
        note.emplace_back("tenuto");
        note.emplace_back(accent ? "scoop" : "taper");
    } else if (length >= 1.43 && b.lead.family == "bowed") {
        note.emplace_back("tenuto");
        note.emplace_back("swell");
    } else if (accent)
        note.emplace_back("accent");
}
} // namespace

Arr develop(const Brief& b, const Changes& changes) {
    Arr notes;
    int previous = -1;
    size_t harmony = 0;
    for (auto& section : b.sections) {
        for (int local = 0; local < section.bars; ++local) {
            const int bar = section.first + local;
            bool close = bar == b.bars - 1 && !b.loop;
            auto grid = attacks(b, section, local);
            auto motif = contour(b, section, local);
            if (b.modern())
                develop_cell(b, section, local, motif, grid);
            std::vector<Target> targets;
            double start = bar * b.style.bar;
            for (size_t k = 0; k < grid.size(); ++k) {
                double at = start + grid[k] * .25;
                while (harmony + 1 < changes.size() && changes[harmony + 1].at <= at)
                    ++harmony;
                bool strong =
                    k == 0 || k == grid.size() / 2 || targets.back().chord != &changes[harmony];
                bool final = close && k + 1 == grid.size();
                int degree = final ? 0 : motif[k % motif.size()];
                if (section.name == "chorus" && local == section.bars / 2 && k == 0 && !final)
                    degree = *std::max_element(motif.begin(), motif.end()) + 1;
                // A longer destination can sustain the answer without
                // requiring the entire short call to be repeated.
                if (b.method == "sectional" && !final && k + 1 == grid.size() && local % 2 && b.motif.empty())
                    degree -= 1;
                targets.push_back(
                    {degree_pitch(b, degree, section.root), strong, final, &changes[harmony]});
            }
            auto melody = connect(b, section, targets, previous);
            previous = melody.back();
            auto rng = stream(b.melody_seed, 233, bar);
            for (size_t k = 0; k < grid.size(); ++k) {
                bool last = k + 1 == grid.size();
                bool pause = last && !close && (local + 1 == section.bars || local % 2);
                double pos = grid[k] * .25;
                double next = last ? b.style.bar : grid[k + 1] * .25;
                double gate = close ? .93 : pause ? .73 : targets[k].strong ? .94 : .87;
                double duration = (next - pos) * gate;
                // A long gap at the end of an answer is a breath. Do not
                // stretch the last note to fill a deliberately dropped pickup.
                if (pause && !recall_head(section, local) && b.variation > 0.)
                    duration = std::min(duration, 1.5 - .75 * b.variation);
                if (close && b.ending == "stop")
                    duration = .31;
                double emphasis = targets[k].strong ? .80 : .66;
                double level = emphasis + .065 * rng.bipolar() + activity(section) * .36;
                if (pause)
                    level -= .06;
                if (section.name == "outro")
                    level -= .14 * (local + 1) / section.bars;
                Arr row{start + pos, melody[k], duration, std::round(level * 1000) / 1000};
                if (b.modern() && std::string_view(b.style.technique) == "tremolo" &&
                    b.lead.family != "voice" && !close && duration >= .44) {
                    int strikes = int(std::ceil(duration / .25));
                    double step = duration / strikes;
                    for (int j = 0; j < strikes; ++j)
                        notes.emplace_back(Arr{start + pos + j * step, melody[k], step * .9,
                                               level * (j % 2 ? .73 : .92), "short"});
                    continue;
                }
                if (!play_technique(row, b, grid[k], duration, k == 0))
                    articulation(row, b, duration, notes.size(), k == 0 && local % 2 == 0);
                notes.emplace_back(std::move(row));
            }
        }
    }
    return notes;
}
} // namespace lac::writer

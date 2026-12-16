#include "revision.hpp"
#include <array>

namespace lac::edit {
namespace {
using Histogram = std::array<double, 12>;
struct Option {
    std::string symbol;
    Chord chord;
    int degree;
    bool borrowed;
};

std::vector<Option> vocabulary(int tonic, bool minor, bool jazz, bool alternate) {
    static const char* names[] = {"C","Db","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
    std::vector<Option> options;
    auto add = [&](int degree, int offset, const char* quality, bool borrowed = false) {
        std::string symbol = std::string(names[(tonic + offset) % 12]) + quality;
        options.push_back({symbol, chord(0, symbol, "/key"), degree, borrowed});
    };
    add(1, 0, minor ? (jazz ? "m9" : "m") : (jazz ? "maj7" : ""));
    add(2, 2, minor ? "m7b5" : (jazz ? "m7" : "m"));
    add(3, minor ? 3 : 4, minor ? (jazz ? "maj7" : "") : (jazz ? "m7" : "m"));
    add(4, 5, minor ? (jazz ? "m7" : "m") : (jazz ? "maj7" : ""));
    add(5, 7, jazz ? "9" : "7");
    add(6, minor ? 8 : 9, minor ? (jazz ? "maj7" : "") : (jazz ? "m7" : "m"));
    add(7, minor ? 10 : 11, minor ? "7" : "m7b5");
    if (alternate || jazz) {
        add(5, 2, "7", true);
        add(4, 5, minor ? "6" : "m6", true);
        add(5, 1, "7", true);
        add(1, 0, minor ? "madd9" : "add9", true);
    }
    return options;
}

double affinity(const Option& choice, const Histogram& pitches) {
    Histogram value{};
    for (int i : choice.chord.intervals)
        value[(choice.chord.root + i) % 12] = i == 0 ? 1.05 : 1.;
    double result = 0;
    for (int i = 0; i < 12; ++i) {
        if (value[i] > 0)
            result += pitches[i] * value[i];
        else {
            bool rub = value[(i + 1) % 12] > 0 || value[(i + 11) % 12] > 0;
            result -= pitches[i] * (rub ? .95 : .32);
        }
    }
    return result;
}

double transition(const Option& a, const Option& b) {
    int movement = (b.chord.root + 12 - a.chord.root) % 12;
    if (!movement)
        return -2.6;
    if (a.degree == 5 && b.degree == 1)
        return 2.1;
    if ((a.degree == 4 || a.degree == 2) && b.degree == 5)
        return 1.65;
    return movement == 5 ? 1.3 : movement == 7 ? .9 : movement == 6 ? -.9 : .35;
}
} // namespace

// One chord per notated bar. A dynamic program balances melody coverage,
// harmonic motion and cadence over the whole phrase, including held tones.
Arr harmonize(const Part& lead, const std::vector<Bar>& bars, const Range& span,
              const Fields& f, const Arr& previous) {
    auto mode = f.has("mode") ? f.str("mode") : "major";
    if (mode != "major" && mode != "minor")
        throw Error("mode", "/mode", "Choose major or minor");
    auto color = f.has("color") ? f.str("color") : "plain";
    if (color != "plain" && color != "jazz")
        throw Error("color", "/color", "Choose plain or jazz");
    int tonic = f.has("key") ? pitch_class(f.str("key"), "/key") : 0;
    bool alternate = f.str("action") == "reharmonize";
    if (previous.empty() && (alternate || span.first > 1 || span.last != int(bars.size())))
        throw Error("required", "/score/chords", "Harmonize the entire melody before revising a passage");
    const auto options = vocabulary(tonic, mode == "minor", color == "jazz", alternate);
    int length = span.last - span.first + 1;
    if (length > 2048)
        throw Error("limit", "/bars", "At most 2048 chord changes");
    std::vector<Histogram> hist(length, Histogram{});
    double total = 0;
    for (auto& note : lead.notes) {
        auto stop = note.at + note.gate();
        auto it = std::lower_bound(bars.begin() + span.first - 1, bars.begin() + span.last, note.at,
                                   [](Bar b, double t) { return b.end <= t; });
        for (; it < bars.begin() + span.last && it->start < stop; ++it) {
            double overlap = std::min(stop, it->end) - std::max(note.at, it->start);
            double accent = std::abs(note.at - it->start) < .08 ? 1.8 : 1.;
            hist[size_t(it - bars.begin() - span.first + 1)][note.midi % 12] +=
                overlap * accent * (.5 + note.velocity);
            total += overlap;
        }
    }
    if (total <= 0)
        throw Error("empty", "/bars", "The melody has no sounding notes in this range");

    const size_t count = options.size();
    std::vector<std::vector<size_t>> from(length, std::vector<size_t>(count));
    std::vector<double> best(count), next(count);
    size_t cursor = 0;
    for (int i = 0; i < length; ++i) {
        double at = bars[span.first - 1 + i].start;
        while (cursor + 1 < previous.size() && *previous[cursor + 1].as<Arr>()->at(0).as<double>() <= at)
            ++cursor;
        for (size_t j = 0; j < count; ++j) {
            const auto& c = options[j];
            double local = affinity(c, hist[i]) - (c.borrowed ? 1.1 : 0.);
            if (alternate && c.symbol == *previous[cursor].as<Arr>()->at(1).as<std::string>())
                local -= 3.8;
            if (c.degree == 1)
                local += (i == 0 ? 1.6 : 0.) + (i == length - 1 ? 3.4 : 0.);
            if (i == length - 2 && c.degree == 5)
                local += 1.3;
            next[j] = local;
            if (!i)
                continue;
            next[j] = -1.e30;
            for (size_t k = 0; k < count; ++k) {
                double v = local + best[k] + transition(options[k], c);
                if (v > next[j]) {
                    next[j] = v;
                    from[i][j] = k;
                }
            }
        }
        best.swap(next);
    }
    size_t choice = size_t(std::max_element(best.begin(), best.end()) - best.begin());
    Arr chosen(length);
    for (int i = length - 1; i >= 0; --i) {
        chosen[i] = Arr{bars[span.first - 1 + i].start, options[choice].symbol};
        choice = from[i][choice];
    }
    Arr result;
    const Json* restore = nullptr;
    for (auto& item : previous) {
        auto at = *item.as<Arr>()->at(0).as<double>();
        if (at < span.start)
            result.push_back(item);
        if (at <= span.end)
            restore = &item;
    }
    result.insert(result.end(), chosen.begin(), chosen.end());
    if (span.last < int(bars.size()) && restore && *restore->as<Arr>()->at(0).as<double>() < span.end)
        result.emplace_back(Arr{span.end, restore->as<Arr>()->at(1)});
    for (auto& item : previous)
        if (*item.as<Arr>()->at(0).as<double>() >= span.end)
            result.push_back(item);
    return result;
}
} // namespace lac

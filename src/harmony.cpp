#include "writing.hpp"

namespace lac::writer {
namespace {
// Harmonic functions are independent of the melodic scale. Chords are
// planned backwards from a cadence so a detour still has a destination.
enum Degree { I, II, III, IV, V, VI, VII };
struct Sonority {
    int root;
    std::string quality;
    std::string name() const { return spell(root) + quality; }
};
bool jazz(const Brief& b) {
    std::string_view id = b.style.id;
    return id == "jazz" || id == "bossa" || id == "lofi" || id == "odd";
}
bool modal(const Brief& b) {
    std::string_view id = b.style.id;
    return id == "rock" || id == "folk" || id == "silk" || id == "club" || id == "river" ||
           id == "ambient";
}
Degree predecessor(const Brief& b, Degree destination, Rng& rng) {
    // Weights follow from repeated entries. A dominant usually follows a
    // predominant, especially ii in a jazz turnaround.
    static constexpr Degree tonal[][6] = {{V, V, V, IV, VI, III},   {VI, VI, IV, I, I, III},
                                          {I, VI, IV, I, V, VI},    {I, I, VI, III, V, VI},
                                          {II, IV, IV, I, II, VI},  {V, III, III, I, IV, I},
                                          {IV, VI, III, I, IV, III}};
    static constexpr Degree open[][6] = {{VII, IV, VII, VI, IV, V}, {IV, IV, VI, I, III, I},
                                         {VII, VI, I, IV, VI, I},   {I, VII, I, VI, III, I},
                                         {IV, IV, VII, VI, I, III}, {I, III, IV, VII, I, V},
                                         {I, IV, VI, III, IV, VI}};
    const std::string_view style = b.style.id;
    if (destination == V && jazz(b) && unit_random(rng) < .75)
        return II;
    // Give related styles different approaches to the same destination.
    if (style == "bossa" && destination == II && unit_random(rng) < .58)
        return VI;
    if (style == "waltz" && destination == I && unit_random(rng) < .65)
        return V;
    if (style == "rock" && destination == VII && unit_random(rng) < .60)
        return VI;
    if (style == "silk" && destination == VII && unit_random(rng) < .62)
        return IV;
    if (style == "ambient" && destination == I && unit_random(rng) < .6)
        return IV;
    const auto& choices = modal(b) ? open : tonal;
    // Favor common approaches to each target at low temperatures.
    // The table ordering differs by destination, so rank by frequency.
    const auto& row = choices[destination];
    int ranks[6];
    for (int i = 0; i < 6; ++i)
        ranks[i] = int(std::count(row, row + 6, row[i]));
    int top = *std::max_element(ranks, ranks + 6);
    auto rank = [&](int i) { return top - ranks[i]; };
    return row[b.harmony_heat.pick(rng, {rank(0), rank(1), rank(2), rank(3), rank(4), rank(5)})];
}
Sonority chord_for(const Brief& b, int root, Degree d, Rng& rng, bool final) {
    constexpr int major[] = {0, 2, 4, 5, 7, 9, 10};
    constexpr int minor[] = {0, 2, 3, 5, 7, 8, 10};
    constexpr const char* triads[] = {"", "m", "m", "", "", "m", ""};
    constexpr const char* minor_triads[] = {"m", "dim", "", "m", "", "", ""};
    constexpr const char* sevenths[] = {"maj7", "m7", "m7", "maj7", "7", "m7", ""};
    constexpr const char* minor_sevenths[] = {"m7", "m7b5", "maj7", "m7", "7", "maj7", "7"};
    bool dark = b.palette.minor;
    int pc = root + (dark ? minor : major)[d];
    std::string quality = (dark ? minor_triads : triads)[d];
    bool colored = unit_random(rng) < b.harmony_heat.rate(b.complexity * (jazz(b) ? 1.85 : .48));
    if (colored)
        quality = (dark ? minor_sevenths : sevenths)[d];
    if (b.scale == "dorian" || b.scale == "melodic_minor") {
        if (d == II)
            quality = colored ? "m7" : "m";
        if (d == IV)
            quality = colored ? "7" : "";
    }
    if (b.scale == "harmonic_minor" && d == I)
        quality = "m";
    if (b.scale == "mixolydian" && d == I && colored)
        quality = "7";
    if (d == V && !modal(b))
        quality = colored && dark && jazz(b) ? "7b9" : "7";
    if (jazz(b) && colored && unit_random(rng) < b.harmony_heat.rate(.58)) {
        if (quality == "maj7")
            quality = "maj9";
        else if (quality == "m7")
            quality = "m9";
        else if (quality == "7")
            quality = "13";
    }
    if (std::string_view(b.style.id) == "rock" && d != II && unit_random(rng) < .55)
        quality = "5";
    if (final)
        quality = dark ? "m" : "";
    return {pc % 12, quality};
}

// An alternate bass can connect the previous root to the next one.
// Consider only notes of the current chord and retain the root on ties.
int distance(int x, int y) {
    int d = std::abs(x - y);
    return std::min(d, 12 - d);
}
std::string inversion(const Sonority& s, int from, int to) {
    auto cost = [&](int x) { return distance(from, x) + distance(x, to); };
    int bass = s.root;
    for (int interval : chord(0, s.name(), "/chords").intervals) {
        if (interval > 7)
            continue;
        int pc = (s.root + interval) % 12;
        if (cost(pc) < cost(bass))
            bass = pc;
    }
    return bass == s.root ? s.name() : s.name() + "/" + spell(bass);
}

std::vector<Sonority> route(const Brief& b) {
    std::vector<Sonority> result;
    for (auto& s : b.sections) {
        for (int offset = 0; offset < s.bars; offset += 4) {
            int first = s.first + offset, n = std::min(4, s.bars - offset);
            bool last = first + n == b.bars;
            bool close = last && !b.loop;
            auto rng = stream(b.harmony_seed, 37 + s.family, first);
            // Short form letters span two bars, so the second letter
            // completes a four-bar question or answer.
            bool strong = (first + n) % 4 == 0 || s.name.size() > 1;
            Degree line[4] = {};
            Degree cadence = modal(b) ? VII : V;
            if (close) {
                line[n - 1] = b.ending == "open" ? V : I;
                if (b.modern()) {
                    if (b.ending == "plagal") cadence = IV;
                    if (b.ending == "hold") cadence = VI;
                    if (b.ending == "stop") cadence = V;
                    if (b.ending == "open") cadence = II;
                }
            } else if (last)
                line[n - 1] = cadence;
            else if (!strong)
                line[n - 1] = predecessor(b, cadence, rng);
            else if ((first + n) % 8 == 0 && unit_random(rng) < .65)
                line[n - 1] = I;
            else
                line[n - 1] = unit_random(rng) < .78 ? cadence : IV;
            for (int j = n - 2; j >= 0; --j) {
                line[j] = (close && j == n - 2) ? cadence : predecessor(b, line[j + 1], rng);
            }
            bool home = first == 0 ||
                        (!offset && (s.name == "reprise" || s.name == "theme" || s.name == "verse"));
            if (!offset && s.name == "A" && first % 8 == 0)
                home = true;
            if (!(close && n <= 2) && !(last && n == 1)) {
                if (home) {
                    line[0] = I;
                    if (n > 1 && line[1] == I)
                        line[1] = IV;
                } else if (!offset && (s.name == "bridge" || s.name == "solo" || s.family == 2)) {
                    line[0] = n > 1 && line[1] == IV ? VI : IV;
                }
            }
            for (int j = 0; j < n; ++j) {
                bool final = close && j == n - 1 && b.ending != "open";
                auto x = chord_for(b, s.root, line[j], rng, final);
                // Let a sustained tonic breathe at a cadence, but avoid
                // accidental unisons at the seam of two phrase groups.
                if (j == 0 && n > 1 && !home && !(close && n == 2) && !result.empty() &&
                    x.root == result.back().root) {
                    for (auto d : {VI, IV, II, I}) {
                        auto option = chord_for(b, s.root, d, rng, false);
                        if (option.root != x.root && d != line[1]) {
                            x = option;
                            break;
                        }
                    }
                }
                result.push_back(x);
            }
        }
    }
    return result;
}
} // namespace

Arr harmony(const Brief& b) {
    Arr symbols;
    if (!b.progression.empty()) {
        for (int i = 0; i < b.bars; ++i)
            symbols.emplace_back(Arr{i * b.style.bar, b.progression[i % b.progression.size()]});
        return symbols;
    }
    if (b.modern() && b.scale == b.style.scale && b.style.idiomatic)
        return idiomatic_harmony(b);
    auto path = route(b);
    for (int i = 0; i < b.bars; ++i) {
        auto rng = stream(b.harmony_seed, 71, i);
        const auto& here = path[i];
        const auto& next = path[(i + 1) % b.bars];
        bool last = i + 1 == b.bars;
        double at = i * b.style.bar;
        std::string symbol = here.name();
        if (i && !last && i % 4 != 0 && unit_random(rng) < b.harmony_heat.rate(b.complexity * .52))
            symbol = inversion(here, path[i - 1].root, next.root);
        symbols.emplace_back(Arr{at, symbol});
        // An applied dominant leads into the actual next key or chord.
        // Avoid inserting one on top of an existing dominant or a final tonic.
        std::string_view style = b.style.id;
        double rate = jazz(b) ? .76 : modal(b) ? .19 : .42;
        if (style == "silk" || style == "ambient")
            rate = .08;
        if (style == "lofi")
            rate = .48;
        if (i % 4 != 0 && (!last || b.loop) && unit_random(rng) < b.harmony_heat.rate(b.complexity * rate) &&
            here.root != (next.root + 7) % 12 && next.quality != "dim" && next.quality != "m7b5") {
            int dom = (next.root + 7) % 12;
            if (jazz(b) && b.complexity > .68 && unit_random(rng) < b.harmony_heat.rate(.33))
                dom = (dom + 6) % 12;
            double split = std::ceil(b.style.bar * .5);
            if (dom != here.root)
                symbols.emplace_back(Arr{at + split, spell(dom) + "7"});
        }
    }
    return symbols;
}
} // namespace lac::writer

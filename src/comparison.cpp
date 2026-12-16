#include "composition.hpp"
#include "writing.hpp"
#include "patch.hpp"

namespace lac {
namespace {
// A multiset preserves repeated figures. Count shared fragments rather than
// counting exact note matches at the same absolute index after a pickup.
using Tokens = std::map<std::vector<int>, int>;
struct Features {
    Tokens melody, rhythm, harmony, drums, bass, instruments;
    double bpm;
};

int tick(double beat) { return int(std::round(beat * 12)); }

void line_features(const Part& line, Features& out) {
    const auto& notes = line.notes;
    // A single pitch class must never collide with a signed interval.
    if (notes.size() == 1)
        out.melody[{128 + notes.front().midi % 12}]++;
    for (size_t i = 0; i < notes.size(); ++i) {
        auto& n = notes[i];
        int gap = i ? tick(n.at - notes[i - 1].at) : tick(n.at);
        out.rhythm[{tick(n.at), gap, tick(n.gate())}]++;
        // Signed intervals retain contour across a transposition. Include
        // shorter fragments so two- and three-note lines are comparable.
        std::vector<int> fragment;
        for (size_t j = i + 1; j < notes.size() && j <= i + 3; ++j) {
            fragment.push_back(notes[j].midi - notes[j - 1].midi);
            ++out.melody[fragment];
        }
    }
}

Features describe(const Json& source) {
    auto score = compile(source);
    Features out{};
    out.bpm = score.bpm;
    const Part* lead = nullptr;
    for (auto& part : score.parts) {
        bool drum = part.sound->drum();
        // GM program numbers collapse many different synth patches.
        std::string timbre = part.patch ? part.patch->data.dump() : part.sound->name;
        ++out.instruments[std::vector<int>(timbre.begin(), timbre.end())];
        if (drum) {
            for (auto& n : part.notes)
                ++out.drums[{part.sound->key, tick(n.at)}];
        } else {
            if (!lead || part.id == "theme")
                lead = &part;
            if (part.id == "bass") {
                int start = part.notes.front().midi;
                for (auto& n : part.notes)
                    ++out.bass[{tick(n.at), n.midi - start, tick(n.gate())}];
            }
        }
    }
    if (lead)
        line_features(*lead, out);
    // compile has already validated and bounded every pair and symbol.
    const auto& object = *source.as<Obj>();
    if (auto it = object.find("chords"); it != object.end()) {
        int tonic = -1;
        for (const auto& entry : *it->second.as<Arr>()) {
            auto& pair = *entry.as<Arr>();
            auto c = chord(*pair[0].as<double>(), *pair[1].as<std::string>(), "/chords");
            if (tonic < 0)
                tonic = c.root;
            std::vector<int> token{tick(c.at), (c.root - tonic + 12) % 12,
                                   (c.bass - c.root + 12) % 12};
            token.insert(token.end(), c.intervals.begin(), c.intervals.end());
            ++out.harmony[token];
        }
    }
    return out;
}

double rounded(double value) { return std::round(value * 10000) / 10000; }
Obj compare(const Features& a, const Features& b) {
    Obj metrics;
    double weighted = 0, weights = 0;
    auto match = [&](const char* name, const Tokens& x, const Tokens& y, double weight) {
        if (x.empty() && y.empty()) {
            metrics[name] = Json{}; // JSON null, no evidence from either score
            return;
        }
        int total = 0, common = 0;
        for (auto& [key, count] : x) {
            total += count;
            if (auto i = y.find(key); i != y.end())
                common += std::min(count, i->second);
        }
        for (auto& item : y)
            total += item.second;
        double dice = 2. * common / total;
        metrics[name] = rounded(dice);
        weighted += dice * weight;
        weights += weight;
    };
    match("melody", a.melody, b.melody, 35);
    match("rhythm", a.rhythm, b.rhythm, 20);
    match("harmony", a.harmony, b.harmony, 15);
    match("drums", a.drums, b.drums, 12);
    match("bass", a.bass, b.bass, 10);
    match("instruments", a.instruments, b.instruments, 5);
    double tempo = std::min(a.bpm, b.bpm) / std::max(a.bpm, b.bpm);
    metrics["tempo"] = rounded(tempo);
    metrics["overall"] = rounded((weighted + 3 * tempo) / (weights + 3));
    return metrics;
}

// Compare the generated scores themselves. The similarity metrics intentionally
// ignore transposition and other details, so even 1.0 cannot prove equality.
const Json& take_score(const Arr& takes, size_t i) {
    return takes[i].as<Obj>()->at("score");
}

Json without_performance(Json score) {
    // Only used on a copy of a validated composer output. Keep instrument,
    // articulation, expression, timing, chord, patch and pattern data intact.
    auto& object = std::get<Obj>(score.value);
    object.erase("seed");
    for (auto& part : std::get<Arr>(object.at("parts").value)) {
        auto& fields = std::get<Obj>(part.value);
        if (!fields.count("notes"))
            continue;
        for (auto& note : std::get<Arr>(fields.at("notes").value)) {
            auto& row = std::get<Arr>(note.value);
            if (row.size() > 3)
                row[3] = 1;
        }
    }
    return score;
}

Obj batch_summary(const Arr& takes, Arr warnings) {
    // At most 12 scores. Use full equality, with no hashes or rounding.
    std::vector<size_t> distinct;
    std::map<size_t, Arr> duplicates;
    for (size_t i = 0; i < takes.size(); ++i) {
        auto first = std::find_if(distinct.begin(), distinct.end(), [&](size_t j) {
            return take_score(takes, j) == take_score(takes, i);
        });
        if (first == distinct.end()) {
            distinct.push_back(i);
            continue;
        }
        auto& group = duplicates[*first];
        if (group.empty())
            group.emplace_back(int(*first + 1));
        group.emplace_back(int(i + 1));
    }
    Arr groups;
    for (auto& entry : duplicates)
        groups.emplace_back(std::move(entry.second));

    if (warnings.empty() && !groups.empty()) {
        const char* message = distinct.size() == 1
            ? "All scores are identical. Change the brief or free a fixed control."
            : "Some scores are identical. See duplicate_groups for the take numbers.";
        warnings.emplace_back(Obj{{"code", "duplicate_scores"}, {"path", ""}, {"message", message}});
    }
    if (distinct.size() > 1) {
        auto reference = without_performance(take_score(takes, distinct.front()));
        bool same = std::all_of(distinct.begin() + 1, distinct.end(), [&](size_t i) {
            return without_performance(take_score(takes, i)) == reference;
        });
        if (same)
            warnings.emplace_back(Obj{{"code", "same_notation"}, {"path", ""},
                                      {"message", "Only the score seed or note velocities differ. "
                                                  "Try changing the motif, harmony or rhythm."}});
    }
    return {{"unique_scores", int(distinct.size())}, {"duplicate_groups", std::move(groups)},
            {"warnings", std::move(warnings)}};
}
} // namespace

Obj similarity(const Json& left, const Json& right) {
    auto a = describe(left);
    auto b = describe(right);
    return {{"similarity", compare(a, b)}};
}

Obj candidates(const Json& brief, int count, const std::string& vary) {
    writer::Brief base(brief);
    if (vary != "all" && vary != "melody" && vary != "rhythm" && vary != "harmony" &&
        vary != "arrangement" && vary != "temperature")
        throw Error("usage", "/vary", "Use all, melody, rhythm, harmony, arrangement or temperature");
    if (vary != "all" && !base.modern())
        throw Error("conflict", "/generator", "Separate seeds and temperature require develop");
    if (vary == "harmony" && !base.progression.empty())
        throw Error("conflict", "/progression", "Omit fixed chords to vary harmony");
    Arr takes, pairs, warnings;
    std::vector<Features> features;
    auto input = *brief.as<Obj>();
    input["seed"] = double(base.seed); // One resolved seed per batch, including random requests.
    for (int i = 0; i < count; ++i) {
        if (vary == "temperature") {
            // Endpoints included. Preserve explicit per-domain overrides.
            input["temperature"] = std::round(1000. * i / (count - 1)) / 1000.;
        } else if (vary == "all") {
            input["seed"] = double(base.seed + uint32_t(i));
        } else {
            if (!input.count("seeds"))
                input["seeds"] = Obj{};
            auto& seeds = std::get<Obj>(input.at("seeds").value);
            uint32_t seed = base.seed;
            if (base.fields.has("seeds")) {
                const auto& initial = *base.fields.get("seeds").as<Obj>();
                if (initial.count(vary))
                    seed = uint32_t(*initial.at(vary).as<double>());
            }
            seeds[vary] = double(seed + uint32_t(i));
        }
        Obj take;
        auto score = compose(input, take);
        // A pinned temperature is a batch-level issue only for a temperature sweep.
        if (i == 0 && vary == "temperature")
            warnings = std::move(std::get<Arr>(take.at("warnings").value));
        take.erase("warnings");
        features.push_back(describe(score));
        for (int j = 0; j < i; ++j) {
            auto metrics = compare(features[j], features[i]);
            pairs.emplace_back(Obj{{"left", j + 1}, {"right", i + 1}, {"similarity", std::move(metrics)}});
        }
        take["index"] = i + 1;
        take["brief"] = input;
        take["score"] = std::move(score);
        takes.emplace_back(std::move(take));
    }
    auto result = batch_summary(takes, std::move(warnings));
    result["vary"] = vary;
    result["seed"] = double(base.seed);
    result["candidates"] = std::move(takes);
    result["pairs"] = std::move(pairs);
    return result;
}
} // namespace lac

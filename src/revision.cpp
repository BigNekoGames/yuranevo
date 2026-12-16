#include "revision.hpp"
#include <set>

namespace lac::edit {
Range select(const Fields& f, const std::vector<Bar>& bars, const std::string& field) {
    int first = 1, last = int(bars.size());
    if (f.has(field)) {
        auto path = f.path + "/" + field;
        const auto& pair = array(f.get(field), path, 2, 2);
        first = int(number(pair[0], path + "/0", 1, last, true));
        last = int(number(pair[1], path + "/1", first, last, true));
    }
    return {first, last, bars[first - 1].start, bars[last - 1].end};
}

size_t find(const Score& score, const std::string& id, const std::string& path) {
    for (size_t i = 0; i < score.parts.size(); ++i)
        if (score.parts[i].id == id)
            return i;
    throw Error("part", path, "Unknown part ID");
}
size_t melody(const Score& score, const Fields& f, const std::string& field) {
    if (f.has(field)) {
        auto i = find(score, f.str(field), f.path + "/" + field);
        if (score.parts[i].sound->drum())
            throw Error("part", f.path + "/" + field, "Choose a pitched melody part");
        return i;
    }
    size_t first = score.parts.size();
    for (size_t i = 0; i < score.parts.size(); ++i)
        if (!score.parts[i].sound->drum()) {
            if (score.parts[i].id == "theme")
                return i;
            first = std::min(first, i);
        }
    if (first == score.parts.size())
        throw Error("part", f.path + "/" + field, "No pitched melody");
    return first;
}
namespace {
using Ids = std::set<size_t>;
Ids ids(const Score& s, const Fields& f, const std::string& key) {
    Ids result;
    if (f.has(key)) {
        const auto base = "/" + key;
        for (auto& item : array(f.get(key), base, key == "lock" ? 0 : 1, 32)) {
            std::string path = "/" + key + "/" + std::to_string(result.size());
            auto index = find(s, string(item, path), path);
            if (!result.insert(index).second)
                throw Error("duplicate_id", path, "Choose each part once");
        }
    }
    return result;
}

double onset(const Json& row) { return *row.as<Arr>()->at(0).as<double>(); }
Arr& rows(Json& part) { return std::get<Arr>(std::get<Obj>(part.value).at("notes").value); }

// Extract a single compiled track. Other source patterns remain editable.
Json freeze(const Score& s, size_t index) {
    Score single;
    single.parts.push_back(s.parts[index]);
    auto flat = single.expanded();
    auto track = flat.as<Obj>()->at("parts").as<Arr>()->front();
    auto& obj = std::get<Obj>(track.value);
    obj["swing"] = 0;
    obj["humanize_ms"] = 0;
    return track;
}

void splice(Json& target, Range span, Arr replacement) {
    auto& notes = rows(target);
    auto cut = std::remove_if(notes.begin(), notes.end(),
                              [span](const Json& note) { return span.contains(onset(note)); });
    notes.erase(cut, notes.end());
    notes.insert(notes.end(), std::make_move_iterator(replacement.begin()),
                 std::make_move_iterator(replacement.end()));
    if (notes.empty())
        throw Error("empty", "/bars", "The edit would leave an empty part");
    std::stable_sort(notes.begin(), notes.end(),
                     [](const Json& a, const Json& b) { return onset(a) < onset(b); });
}

Changes symbols(const Arr& list, int fallback) {
    Changes result;
    for (auto& item : list) {
        const auto& pair = *item.as<Arr>();
        result.push_back(chord(onset(item), *pair[1].as<std::string>(), "/chords"));
    }
    if (result.empty())
        result.push_back({0, fallback % 12, fallback % 12, {0, 4, 7}});
    return result;
}

std::string role(const Part& p, const Json& source) {
    const auto& obj = *source.as<Obj>();
    if (obj.count("pattern")) {
        auto name = *obj.at("pattern").as<std::string>();
        for (auto& pat : patterns())
            if (name == pat.name)
                return std::string_view(pat.type) == "bass" ? "bass" : "chords";
    }
    return p.id;
}

// Copy portable gestures (e.g. vibrato), never attach a singer's phonemes
// to a wind or keyboard part. Report each omission to the caller.
void adapt(Arr& notes, const Instrument& target, Obj& info) {
    auto supported = expression_keys(target);
    std::set<std::string> skipped;
    for (auto& note : notes) {
        auto& row = std::get<Arr>(note.value);
        if (row.size() < 6)
            continue;
        auto& gestures = std::get<Obj>(row[5].value);
        for (auto it = gestures.begin(); it != gestures.end();) {
            if (std::find(supported.begin(), supported.end(), Json(it->first)) == supported.end()) {
                skipped.insert(it->first);
                it = gestures.erase(it);
            } else
                ++it;
        }
        if (gestures.empty())
            row.pop_back();
    }
    if (!skipped.empty())
        info["omitted_gestures"] = Arr(skipped.begin(), skipped.end());
}

Arr develop(Json source, const Range& origin, Range destination, const std::string& action,
            int shift, const Changes& changes) {
    double scale = action == "augment" ? 2. : action == "diminish" ? .5 : 1.;
    int pivot = 0, previous = 0;
    Arr output;
    for (auto& note : rows(source)) {
        if (!origin.contains(onset(note)))
            continue;
        double at = destination.start + (onset(note) - origin.start) * scale;
        if (at >= destination.end)
            break;
        auto& row = std::get<Arr>(note.value);
        int pitch = int(*row[1].as<double>());
        if (!pivot)
            pivot = pitch;
        int midi = (action == "invert" ? 2 * pivot - pitch : pitch) + shift;
        double duration = *row[2].as<double>() * scale;
        if (action == "counter") {
            // Contrary motion below the source. Keep short gaps for its attacks.
            const auto& harmony = sounding(changes, at);
            int aim = previous ? previous : pitch - 8;
            int cost = 100000;
            for (int key = std::max(21, pitch - 16); key <= std::min(108, pitch - 3); ++key) {
                for (int d : harmony.intervals) {
                    if ((key - harmony.root - d) % 12)
                        continue;
                    int distance = 2 * std::abs(aim - key) + std::abs(2 * pivot - pitch - 9 - key);
                    if (key == previous || (pitch - key) % 12 < 2)
                        distance += 6;
                    if (distance < cost) {
                        cost = distance;
                        midi = key;
                    }
                }
            }
            if (cost == 100000)
                throw Error("range", "/source", "No lower counterline in range");
            previous = midi;
            duration *= .81;
            row[3] = *row[3].as<double>() * .76;
        }
        row[0] = at;
        row[1] = midi;
        row[2] = std::min(duration, destination.end - at);
        output.emplace_back(std::move(note));
    }
    if (output.empty())
        throw Error("empty", "/source_bars", "No phrase attacks fit the destination");
    return output;
}
} // namespace

Json apply(const Fields& f, Obj& info) {
    Json result = f.get("score");
    auto& root = std::get<Obj>(result.value);
    const auto s = compile(result);
    const auto bars = s.clock.bars(s.beats);
    const auto range = select(f, bars);
    const auto action = f.str("action");
    auto& parts = std::get<Arr>(root.at("parts").value);
    auto locked = ids(s, f, "lock");
    Arr changed, frozen;
    auto check = [&](size_t i) {
        if (locked.count(i))
            throw Error("conflict", "/lock", "A target part is locked");
        changed.emplace_back(s.parts[i].id);
    };
    auto restrict_to = [&](std::initializer_list<std::string_view> extra) {
        for (auto& [key, value] : *f.members)
            if (key != "action" && key != "score" && key != "bars" && key != "lock" &&
                std::find(extra.begin(), extra.end(), key) == extra.end())
                throw Error("conflict", "/" + key, "Field does not apply to this action");
    };
    Arr chords;
    if (root.count("chords"))
        chords = *root.at("chords").as<Arr>();
    if (action == "regenerate") {
        restrict_to({"parts", "seed", "density"});
        auto selected = ids(s, f, "parts");
        if (selected.empty())
            for (size_t i = 0; i < s.parts.size(); ++i)
                if (!locked.count(i))
                    selected.insert(i);
        if (selected.empty())
            throw Error("conflict", "/lock", "All parts are locked");
        uint32_t seed = uint32_t(f.num("seed", s.seed + 1u, 0, 4294967295., true));
        double density = f.num("density", .67, 0, 1);
        info["edit_seed"] = double(seed);
        for (auto i : selected) {
            check(i);
            auto& p = s.parts[i];
            auto harmony = symbols(chords, std::max(0, p.notes.front().midi));
            const auto& params = *parts[i].as<Obj>();
            double swing = params.count("swing") ? *params.at("swing").as<double>()
                : root.count("swing") ? *root.at("swing").as<double>() : 0.;
            auto notes = regenerate(p, harmony, bars, range, seed, density, role(p, parts[i]), swing);
            parts[i] = freeze(s, i);
            splice(parts[i], range, std::move(notes));
        }
    } else if (action == "harmonize" || action == "reharmonize") {
        restrict_to({"source", "key", "mode", "color"});
        auto lead = melody(s, f, "source");
        chords = harmonize(s.parts[lead], bars, range, f, chords);
        root["chords"] = chords;
        info["chords"] = chords;
        auto harmony = symbols(chords, 0);
        bool backing = false;
        for (size_t i = 0; i < s.parts.size(); ++i) {
            const auto& part = s.parts[i];
            if (part.sound->drum())
                continue;
            bool pattern = parts[i].as<Obj>()->count("pattern") != 0;
            auto type = role(part, parts[i]);
            if (i != lead && type == "chords")
                backing = true;
            if (i == lead || locked.count(i)) {
                if (pattern) {
                    parts[i] = freeze(s, i);
                    frozen.emplace_back(part.id);
                }
                continue;
            }
            if (type != "chords" && type != "bass")
                continue;
            check(i);
            if (pattern && range.start == 0 && range.end == s.beats)
                continue;
            auto target = freeze(s, i);
            Arr updates;
            if (pattern) {
                auto refreshed = compile(result);
                auto replacement = freeze(refreshed, i);
                for (auto& note : rows(replacement))
                    if (range.contains(onset(note)))
                        updates.emplace_back(std::move(note));
            } else {
                updates = regenerate(part, harmony, bars, range, s.seed, .47, type);
            }
            splice(target, range, std::move(updates));
            parts[i] = std::move(target);
        }
        if (!backing) {
            std::string id = "chords";
            for (int n = 1; std::any_of(s.parts.begin(), s.parts.end(),
                 [&](const Part& p) { return p.id == id; }); ++n)
                id = "harmony" + std::to_string(n);
            parts.emplace_back(Obj{{"id", id}, {"instrument", "felt"}, {"gain_db", -9},
                                   {"pattern", "hold"}, {"start", range.start}, {"end", range.end}});
            changed.emplace_back(id);
        }
    } else {
        static const std::set<std::string> actions = {
            "invert", "augment", "diminish", "imitate", "counter", "reprise"};
        if (!actions.count(action))
            throw Error("action", "/action", "See lac help for revision actions");
        restrict_to({"source", "target", "source_bars", "semitones", "instrument"});
        size_t origin = melody(s, f, "source");
        auto& line = s.parts[origin];
        auto from = f.has("source_bars") ? select(f, bars, "source_bars") : range;
        bool layered = action == "counter" || action == "imitate";
        auto id = f.has("target") ? f.str("target") : (layered ? action : line.id);
        int delta = int(f.num("semitones", action == "imitate" ? -12 : 0, -48, 48, true));
        if (action == "counter")
            f.forbid("semitones", "Counterpoint follows the chord tones");
        auto notes = develop(freeze(s, origin), from, range, action, delta,
                             symbols(chords, line.notes.front().midi));
        auto match = std::find_if(s.parts.begin(), s.parts.end(), [&](auto& p) { return p.id == id; });
        if (match == s.parts.end()) {
            auto name = f.has("instrument") ? f.str("instrument") : "clarinet";
            for (const auto& instrument : instruments())
                if (name == instrument.name)
                    adapt(notes, instrument, info);
            parts.emplace_back(Obj{{"id", id}, {"instrument", name}, {"gain_db", -7},
                                   {"swing", 0}, {"humanize_ms", 0}, {"notes", std::move(notes)}});
            changed.emplace_back(id);
        } else {
            f.forbid("instrument", "Only new parts accept an instrument");
            size_t i = size_t(match - s.parts.begin());
            check(i);
            if (layered && i == origin)
                throw Error("conflict", "/target", "Choose another voice for the second line");
            adapt(notes, *match->sound, info);
            parts[i] = freeze(s, i);
            splice(parts[i], range, std::move(notes));
        }
    }
    info["revision"] = Obj{{"action", action}, {"bars", Arr{range.first, range.last}},
                            {"beats", Arr{range.start, range.end}},
                            {"seconds", Arr{s.seconds(range.start), s.seconds(range.end)}},
                            {"changed_parts", std::move(changed)}, {"frozen_parts", std::move(frozen)}};
    return result;
}
} // namespace lac::edit

namespace lac {
Json revise(const Json& request, Obj& info) {
    Fields f(request, "", {"score", "action", "bars", "parts", "lock", "source", "target",
                           "source_bars", "semitones", "instrument", "key", "mode", "color",
                           "seed", "density"});
    if (!f.get("score").as<Obj>())
        throw Error("type", "/score", "Expected a score object");
    return edit::apply(f, info);
}
} // namespace lac

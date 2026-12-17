#include "fields.hpp"
#include "factory.hpp"
#include "score.hpp"
#include "music.hpp"
#include <set>

namespace lac {
namespace {
const std::vector<std::string> arts = {"normal", "short", "accent", "mute", "tenuto"};

Changes read_changes(const Fields& f, double beats) {
    Changes changes;
    if (!f.has("chords"))
        return changes;
    for (const auto& j : array(f.get("chords"), "/chords", 1, 2048)) {
        auto path = "/chords/" + std::to_string(changes.size());
        const auto& pair = array(j, path, 2, 2);
        double at = number(pair[0], path + "/0", 0, beats);
        if (at >= beats || (changes.empty() ? at != 0 : at <= changes.back().at))
            throw Error("time", path + "/0", "Changes must start at zero and increase before the end");
        changes.push_back(chord(at, string(pair[1], path + "/1"), path + "/1"));
    }
    return changes;
}

std::vector<Note> explicit_notes(const Fields& f, const Instrument& sound, double start, double end,
                                 const std::shared_ptr<const Expression>& fallback) {
    f.forbid("octave", "Octave is for pitched patterns");
    f.forbid("phrases", "Use phrases with a pattern");
    const double cycle = f.num("cycle", end - start, .0625, end - start);
    auto path = f.path + "/notes";
    auto& rows = array(f.get("notes"), path, 1, event_limit);
    std::vector<Note> events;
    for (size_t k = 0; k < rows.size(); ++k) {
        auto p = path + "/" + std::to_string(k);
        auto& row = array(rows[k], p, 3, 6);
        double at = number(row[0], p + "/0", 0, cycle);
        if (at >= cycle)
            throw Error("time", p + "/0", "Onset must precede the end of the phrase");
        int midi = pitch(row[1], p + "/1", sound.drum());
        double dur = number(row[2], p + "/2", 0, 2048);
        if (dur <= 0 || at + dur > cycle + 1e-9)
            throw Error("time", p + "/2", "Use a positive duration ending within the phrase");
        double vel = row.size() >= 4 ? number(row[3], p + "/3", 0, 1) : .8;
        if (vel <= 0)
            throw Error("range", p + "/3", "Velocity must be greater than zero");
        Art art = Art::Normal;
        if (row.size() >= 5) {
            auto& a = string(row[4], p + "/4");
            auto found = std::find(arts.begin(), arts.end(), a);
            if (found == arts.end())
                throw Error("articulation", p + "/4", "See catalog.articulations");
            art = Art(found - arts.begin());
        }
        auto expression = row.size() == 6 ? read_expression(row[5], p + "/5", sound) : fallback;
        for (int i = 0;; ++i) {
            double t = start + i * cycle + at;
            if (t >= end - 1e-10)
                break;
            if (events.size() == event_limit)
                throw Error("limit", p, "Too many repeated notes");
            events.push_back({t, std::min(dur, end - t), vel, midi, art, expression});
            if (!f.has("cycle"))
                break;
        }
    }
    return events;
}

// Pattern cues stay attached to the harmony until arrange expands the score.
// Beat positions are relative to the part. A change of pattern restarts the grid.
const Pattern& pattern_named(const std::string& name, const std::string& path) {
    for (auto& p : patterns())
        if (name == p.name)
            return p;
    throw Error("pattern", path, "Unknown pattern, see catalog");
}

std::vector<Note> backing(const Fields& f, const Changes& changes, bool drum, double start,
                          double end) {
    f.forbid("cycle", "Use cycle with explicit notes only");
    const auto name = f.str("pattern"), patternPath = f.path + "/pattern";
    const auto& base = pattern_named(name, patternPath);
    std::string_view type = base.type;
    if (drum != (type == "drums"))
        throw Error("pattern", f.path + "/pattern", "Pattern and instrument types differ");
    if (!drum && changes.empty())
        throw Error("required", "/chords", "Pitched patterns need chords");
    if (drum)
        f.forbid("octave", "Drums have fixed pitches");
    int octave = int(f.num("octave", type == "bass" ? 2 : 3, 1, 6, true));
    if (!f.has("phrases"))
        return generate(changes, base, octave, start, end, f.path + "/pattern");

    struct Cue {
        double beat;
        const Pattern* pattern;
        double gain;
    };
    std::vector<Cue> cues;
    const auto path = f.path + "/phrases";
    for (auto& entry : array(f.get("phrases"), path, 1, 256)) {
        auto pos = path + "/" + std::to_string(cues.size());
        const auto& row = array(entry, pos, 2, 3);
        double beat = number(row[0], pos + "/0", 0, end - start);
        if (beat >= end - start || (cues.empty() ? beat != 0 : beat <= cues.back().beat))
            throw Error("time", pos + "/0", "Cues start at zero and increase before the part ends");
        auto id = string(row[1], pos + "/1");
        const Pattern* pat = nullptr;
        if (id != "rest") {
            pat = id == "base" ? &base : &pattern_named(id, pos + "/1");
            if (type != pat->type)
                throw Error("pattern", pos + "/1", "Cue and base pattern need the same role");
        }
        double gain = row.size() == 3 ? number(row[2], pos + "/2", .01, 2) : 1.;
        cues.push_back({beat, pat, gain});
    }
    std::vector<Note> result;
    for (size_t i = 0; i < cues.size(); ++i) {
        auto& cue = cues[i];
        if (!cue.pattern)
            continue;
        // Dynamics alone must not restart a two-bar groove or reset the voicing.
        size_t next = i + 1, volume = i;
        while (next < cues.size() && cues[next].pattern == cue.pattern)
            ++next;
        double stop = next < cues.size() ? start + cues[next].beat : end;
        auto notes = generate(changes, *cue.pattern, octave, start + cue.beat, stop, path);
        if (notes.size() > event_limit - result.size())
            throw Error("limit", path, "Too many generated notes");
        for (auto& note : notes) {
            while (volume + 1 < next && note.at >= start + cues[volume + 1].beat)
                ++volume;
            note.velocity = std::min(1., note.velocity * cues[volume].gain);
            result.push_back(std::move(note));
        }
        i = next - 1;
    }
    return result;
}

uint32_t stream(uint32_t seed, const std::string& id) {
    for (unsigned char c : id)
        seed = (seed ^ c) * 16777619u;
    return mix32(seed);
}
bool letter(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

Part read_part(const Json& j, const std::string& p, const Score& score, const Changes& changes,
               std::set<std::string>& ids, double swing, double jitter) {
    Fields f(j, p, {"id",    "instrument", "notes",      "cycle",    "pattern", "octave",
                    "start", "end",        "transpose",  "velocity", "gain_db", "pan",
                    "room",  "delay",      "tone",       "width",    "swing",   "humanize_ms",
                    "patch", "automation", "expression", "program",  "inserts", "phrases"});
    Part part{};
    part.id = f.str("id");
    if (part.id.empty() || part.id.size() > 32 || !letter(part.id[0]) ||
        !std::all_of(part.id.begin(), part.id.end(), [](char c) {
            return letter(c) || (c >= '0' && c <= '9') || c == '-' || c == '_';
        }))
        throw Error("id", p + "/id", "Use [A-Za-z][A-Za-z0-9_-]{0,31}");
    if (!ids.insert(part.id).second)
        throw Error("duplicate_id", p + "/id", "Use a unique part id");
    part.seed = stream(score.seed, part.id);
    auto name = f.str("instrument");
    for (auto& sound : instruments())
        if (name == sound.name)
            part.sound = &sound;
    if (!part.sound)
        throw Error("instrument", p + "/instrument", "Unknown instrument; run catalog");
    bool drum = part.sound->drum();
    part.program = part.sound->program;
    if (part.sound->kind == Kind::Synth) {
        auto spec = f.has("patch") ? f.get("patch") : Json("init");
        part.patch = std::make_shared<Patch>(read_patch(spec, p + "/patch"));
        auto preset = spec.as<std::string>();
        if (auto obj = spec.as<Obj>(); obj && obj->count("preset"))
            preset = obj->at("preset").as<std::string>();
        if (preset)
            part.program = patch_labels().at(*preset).program;
    } else
        f.forbid("patch", "Only instrument synth takes a patch");
    if (drum)
        f.forbid("program", "Drums use MIDI channel 10");
    else
        part.program = int(f.num("program", part.program, 0, 127, true));
    if (f.has("inserts"))
        part.inserts = read_inserts(f.get("inserts"), p + "/inserts");
    if (f.has("automation"))
        part.automation = read_automation(f.get("automation"), p + "/automation", bool(part.patch),
                                          score.beats, score.loop);
    if (drum)
        f.forbid("transpose", "Drums have fixed pitches");
    if (f.has("pattern") == f.has("notes"))
        throw Error("source", p, "Supply exactly one of notes or pattern");
    double start = f.num("start", 0, 0, score.beats);
    double end = f.num("end", score.beats, 0, score.beats);
    if (start >= end)
        throw Error("time", p + "/end", "End must be after start");
    part.gain_db = f.num("gain_db", 0, -60, 12);
    part.pan = f.num("pan", 0, -1, 1);
    part.room = f.num("room", drum ? .08 : .19, 0, 1);
    part.delay = f.num("delay", 0, 0, 1);
    part.tone = f.num("tone", .5, 0, 1);
    part.width = f.num("width", .75, 0, 1);
    double velocity = f.num("velocity", 1, .01, 2);
    int transpose = int(f.num("transpose", 0, -48, 48, true));
    swing = f.num("swing", swing, 0, 1);
    jitter = f.num("humanize_ms", jitter, 0, 40);
    auto warp = [swing](double t) {
        double phase = t - std::floor(t);
        return t + swing / 3. * std::min(phase, 1. - phase);
    };
    auto fallback = f.has("expression")
                        ? read_expression(f.get("expression"), p + "/expression", *part.sound)
                        : nullptr;
    if (f.has("pattern")) {
        part.notes = backing(f, changes, drum, start, end);
        for (auto& note : part.notes)
            note.expression = fallback;
    } else
        part.notes = explicit_notes(f, *part.sound, start, end, fallback);
    if (part.notes.empty())
        throw Error("empty", p, "Part produces no notes within the selected beats");
    auto by_time = [](const Note& a, const Note& b) { return a.at < b.at; };
    std::stable_sort(part.notes.begin(), part.notes.end(), by_time);
    Rng rng{part.seed};
    for (Note& n : part.notes) {
        n.midi += transpose;
        if (!drum && (n.midi < 21 || n.midi > 108))
            throw Error("pitch", p, "Result outside A0..C8; adjust octave or transpose");
        if (swing != 0 || jitter != 0) {
            double shift = rng.bipolar() * jitter * .001 / score.period(n.at);
            double until = warp(n.at + n.duration) + shift;
            n.at = std::clamp(warp(n.at) + shift, start, std::max(start, end - .0001));
            n.duration = std::max(.0001, until - n.at);
            n.velocity *= 1. + rng.bipolar() * jitter * .004;
        }
        n.velocity = std::min(1., n.velocity * velocity);
        n.duration = std::min(n.duration, end - n.at);
        if (score.frame(n.at) >= score.frame(score.beats) || n.duration <= 0)
            throw Error("time", p, "A note starts too close to the end");
    }
    std::stable_sort(part.notes.begin(), part.notes.end(), by_time);
    return part;
}

// Include releases crossing beat zero and whole-period overlaps for tiny loops.
int peak_voices(const Score& s) {
    int active = 0;
    std::vector<std::pair<int, int>> edge;
    for (auto& part : s.parts)
        for (auto& n : part.notes) {
            int start = s.frame(n.at), end = start + gate_frames(s, n) + tail_frames(s, part, n);
            if (s.loop) {
                active += end / s.frames();
                end %= s.frames();
            }
            edge.emplace_back(start, 1);
            edge.emplace_back(end, -1);
        }
    std::sort(edge.begin(), edge.end());
    int peak = active;
    for (auto& e : edge) {
        active += e.second;
        peak = std::max(peak, active);
    }
    return peak;
}
} // namespace

std::string performance_mode(const std::string& name) {
    if (name != "classic" && name != "live" && name != "acoustic" &&
        name != "expressive")
        throw Error("performance", "/performance", "Use classic, live, acoustic or expressive");
    return name;
}

Score compile(const Json& input) {
    Score s;
    Fields f(input, "",
             {"version", "title", "bpm", "beats", "seed", "sample_rate", "tail", "loop", "swing",
              "humanize_ms", "chords", "parts", "a4", "tuning_cents", "temperament", "tempo", "meter", "performance"});
    number(f.get("version"), "/version", 1, 1, true);
    if (f.has("performance"))
        s.performance = performance_mode(f.str("performance"));
    s.title = f.has("title") ? f.str("title") : "";
    if (s.title.size() > 256)
        throw Error("size", "/title", "Title exceeds 256 UTF-8 bytes");
    s.a4 = f.num("a4", 440, 390, 490);
    if (f.has("temperament")) {
        f.forbid("tuning_cents", "Use either temperament or tuning_cents");
        Fields temp(f.get("temperament"), "/temperament", {"system", "root"});
        s.tuning = temperament(temp.str("system"), temp.has("root") ? temp.str("root") : "C");
    }
    if (f.has("tuning_cents")) {
        auto& offsets = array(f.get("tuning_cents"), "/tuning_cents", 12, 12);
        for (size_t k = 0; k < offsets.size(); ++k)
            s.tuning[k] = number(offsets[k], "/tuning_cents/" + std::to_string(k), -100, 100);
    }
    s.seed = uint32_t(f.num("seed", 1, 0, 4294967295., true));
    s.rate = int(f.num("sample_rate", 48000, 44100, 96000, true));
    if (s.rate != 44100 && s.rate != 48000 && s.rate != 96000)
        throw Error("range", "/sample_rate", "Choose 44100, 48000 or 96000");
    s.bpm = number(f.get("bpm"), "/bpm", 30, 300);
    s.beats = number(f.get("beats"), "/beats", .25, 2048);
    if (f.has("loop")) {
        auto flag = f.get("loop").as<bool>();
        if (!flag)
            throw Error("type", "/loop", "Expected a boolean");
        s.loop = *flag;
    }
    s.tail = f.num("tail", s.loop ? 0 : 1.5, 0, 10);
    if (s.loop && s.tail != 0)
        throw Error("conflict", "/tail", "Loop needs zero tail");
    s.clock.read(*f.members, s.bpm, s.beats);
    if (s.seconds(s.beats) + s.tail > 600)
        throw Error("limit", "/beats", "Duration exceeds 600 seconds");
    double swing = f.num("swing", 0, 0, 1);
    double jitter = f.num("humanize_ms", 0, 0, 40);
    auto changes = read_changes(f, s.beats);
    std::set<std::string> ids;
    for (auto& part : array(f.get("parts"), "/parts", 1, 32)) {
        std::string p = "/parts/" + std::to_string(s.parts.size());
        s.parts.push_back(read_part(part, p, s, changes, ids, swing, jitter));
        if (s.events() > int(event_limit))
            throw Error("limit", p, "Maximum 32768 notes across all parts");
    }
    s.voices = peak_voices(s);
    if (s.voices > 192)
        throw Error("limit", "/parts", "More than 192 simultaneous voices with releases");
    return s;
}

int Score::events() const {
    int total = 0;
    for (auto& part : parts)
        total += int(part.notes.size());
    return total;
}

Obj Score::summary() const {
    return {{"title", title},
            {"parts", int(parts.size())},
            {"events", events()},
            {"voices", voices},
            {"loop", loop},
            {"bpm", bpm},
            {"beats", beats},
            {"seed", double(seed)},
            {"frames", frames()},
            {"sample_rate", rate},
            {"seconds", double(frames()) / rate}};
}
Json Score::expanded() const {
    // Repeated notes may share large gestures. Bound the fully expanded
    // representation before allocating thousands of independent JSON trees.
    size_t expression_nodes = 0;
    for (const auto& part : parts)
        for (const auto& note : part.notes) {
            if (const auto& e = note.expression) {
                expression_nodes +=
                    9 + 3 * (e->bend.size() + e->pressure.size() + e->breath.size() + e->phones.size());
                if (expression_nodes > 168000)
                    throw Error(
                        "limit", "/parts",
                        "Too many expanded control points; shorten the phrase or reduce repetition");
            }
        }
    Arr tracks;
    for (auto& part : parts) {
        Arr notes;
        for (auto& note : part.notes) {
            Json key = part.sound->drum() ? Json("x") : Json(note.midi);
            Arr row{note.at, std::move(key), note.duration, note.velocity};
            if (note.expression || note.art != Art::Normal)
                row.emplace_back(arts[size_t(note.art)]);
            if (note.expression)
                row.emplace_back(note.expression->data());
            notes.emplace_back(std::move(row));
        }
        Obj track{{"id", part.id},
                  {"instrument", part.sound->name},
                  {"gain_db", part.gain_db},
                  {"pan", part.pan},
                  {"room", part.room},
                  {"delay", part.delay},
                  {"tone", part.tone},
                  {"width", part.width},
                  {"notes", std::move(notes)}};
        if (part.patch)
            track["patch"] = part.patch->data;
        if (part.program != part.sound->program)
            track["program"] = part.program;
        if (!part.inserts.empty()) {
            Arr list;
            for (auto& fx : part.inserts)
                list.emplace_back(fx.settings);
            track["inserts"] = std::move(list);
        }
        auto automation = automation_json(part.automation);
        if (!automation.empty())
            track["automation"] = std::move(automation);
        tracks.emplace_back(std::move(track));
    }
    Obj result{{"version", 1},
               {"a4", a4},
               {"tuning_cents", tuning_json(tuning)},
               {"title", title},
               {"bpm", bpm},
               {"beats", beats},
               {"loop", loop},
               {"tail", tail},
               {"sample_rate", rate},
               {"seed", double(seed)},
               {"parts", std::move(tracks)}};
    if (performance != "classic")
        result["performance"] = performance;
    clock.write(result);
    return result;
}
} // namespace lac

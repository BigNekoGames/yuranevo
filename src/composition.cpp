#include "composition.hpp"
#include "writing.hpp"
#include <random>

namespace lac {
namespace writer {
std::string choice(const Fields& f, const char* name, const std::string& fallback) {
    return f.has(name) ? f.str(name) : fallback;
}
const Style& select_style(const std::string& id) {
    for (auto& style : styles)
        if (id == style.id)
            return style;
    throw Error("style", "/style", "Choose a style from lac styles");
}
std::string spell(int pc) {
    constexpr const char* notes[] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
    return notes[pc % 12];
}

namespace {
uint32_t read_seed(const Fields& fields) {
    if (fields.has("seed") && fields.get("seed").as<std::string>()) {
        if (fields.str("seed") != "random")
            throw Error("seed", "/seed", "Use an unsigned 32-bit integer or random");
        // Resolve once, before deriving any per-domain streams.
        std::random_device source;
        return std::uniform_int_distribution<uint32_t>{}(source);
    }
    return uint32_t(fields.num("seed", 1, 0, 4294967295., true));
}
} // namespace

Brief::Brief(const Json& input)
    : fields(input, "", {"version",   "title",     "key",        "scale",       "style",
                         "bars",      "bpm",       "swing",      "seed",        "density",
                         "lead",      "form",      "motif",      "progression", "loop",
                         "generator", "variation", "complexity", "structure",   "arrangement",
                         "seeds", "ensemble", "ending", "temperature", "temperatures",
                         "method", "grid", "performance", "lead_gesture",
                         "drone", "temperament", "tuning_cents"}),
      style(select_style(choice(fields, "style", "chamber"))),
      lead(find_sound(choice(fields, "lead", style.lead), "/lead")),
      root(pitch_class(choice(fields, "key", "D"), "/key")),
      bars(int(fields.num("bars", 8, 2, 64, true))), bpm(fields.num("bpm", style.bpm, 30, 300)),
      density(fields.num("density", .64, 0., 1.)), swing(fields.num("swing", style.swing, 0., 1.)),
      seed(read_seed(fields)), form(choice(fields, "form", "AABA")),
      title(choice(fields, "title", style.label)) {
    number(fields.get("version"), "/version", 1, 1, true);
    if (lead.drum)
        throw Error("sound", "/lead", "Choose a pitched sound or synth patch");
    if (fields.has("loop")) {
        auto value = fields.get("loop").as<bool>();
        if (!value)
            throw Error("type", "/loop", "Expected a boolean");
        loop = *value;
    }
    if (form.empty() || form.size() > 32 || form.find_first_not_of("ABCD") != std::string::npos)
        throw Error("form", "/form", "Use 1..32 letters A to D. Each letter spans two bars.");
    scale = choice(fields, "scale", style.scale);
    auto selected = palettes.find(scale);
    if (selected == palettes.end())
        throw Error("scale", "/scale", "Choose a scale from lac styles");
    palette = selected->second;
    const std::string motif_path = "/motif", progression_path = "/progression";
    if (fields.has("motif")) {
        for (const auto& j : array(fields.get("motif"), motif_path, 1, 16))
            motif.push_back(int(number(j, "/motif/" + std::to_string(motif.size()), -12, 12, true)));
    }
    if (fields.has("progression")) {
        for (const auto& j : array(fields.get("progression"), progression_path, 1, 64)) {
            auto path = "/progression/" + std::to_string(progression.size());
            auto name = string(j, path);
            chord(0, name, path);
            progression.push_back(name);
        }
    }
    drone = palette.drone && progression.empty();
    if (fields.has("drone")) {
        auto value = fields.get("drone").as<bool>();
        if (!value)
            throw Error("type", "/drone", "Expected a boolean");
        drone = *value;
        if (drone)
            fields.forbid("progression", "Choose a tonic drone or a chord progression");
    }
    if (fields.has("lead_gesture")) {
        const auto name = fields.str("lead_gesture");
        const auto& bank = instruments();
        auto id = lead.patch ? "synth" : lead.id;
        for (const auto& inst : bank)
            if (inst.name == id)
                read_expression(name, "/lead_gesture", inst);
    }
    plan(*this);
}
std::string Brief::classic_chord(int bar) const {
    if (!progression.empty())
        return progression[bar % progression.size()];
    // Repeat a short call, lift in the bridge and rest on the tonic.
    if (bar == bars - 1 && !loop)
        return spell(root) + (palette.minor ? "m" : "");
    bool bridge = form[(bar / 2) % form.size()] != 'A';
    int slot = bridge ? 4 + bar % 4 : bar % 4;
    std::string_view id = style.id;
    bool jazz = id == "jazz" || id == "bossa" || id == "lofi" || id == "odd";
    if (palette.minor) {
        constexpr int intervals[] = {0, 8, 3, 10, 5, 3, 8, 7};
        constexpr const char* quality[] = {"m", "", "", "", "m", "", "", "7"};
        constexpr const char* color[] = {"m9", "maj7", "maj9", "6", "m7", "maj7", "maj7", "7b9"};
        return spell(root + intervals[slot]) + (jazz ? color[slot] : quality[slot]);
    }
    constexpr int intervals[] = {0, 7, 9, 5, 2, 9, 5, 7};
    constexpr const char* quality[] = {"", "", "m", "", "m", "m", "", "7"};
    constexpr const char* color[] = {"maj9", "6", "m7", "maj7", "m9", "m7", "maj9", "13"};
    return spell(root + intervals[slot]) + (jazz ? color[slot] : quality[slot]);
}

int degree_pitch(const Brief& b, int degree, int root) {
    const auto& keys = b.palette.steps;
    int count = int(keys.size());
    int slot = (degree % count + count) % count;
    int tonic = 60 + root - (root > 7 ? 12 : 0);
    return std::clamp(tonic + keys[slot] + 12 * ((degree - slot) / count), 40, 92);
}
namespace {
int resolve(int target, const Chord& changes) {
    int best = target, nearest = 13;
    for (int step : changes.intervals) {
        int d = (changes.root + step - target + 126) % 12 - 6;
        if (std::abs(d) < nearest) {
            nearest = std::abs(d);
            best = target + d;
        }
    }
    return best;
}
struct Fragment {
    std::vector<int> degrees, slots;
};
// Seed each two-bar section by letter so editing the form does not rewrite
// unrelated phrases. Melody generation is independent of orchestration.
Fragment fragment(const Brief& b, int section, int half) {
    Rng rng{mix32(b.seed + uint32_t(section * 131 + half * 17))};
    Fragment result;
    const auto& shape = phrases.at(b.style.id);
    auto& grid = half ? shape.answer : shape.call;
    int degree = half ? 4 : 2 + section;
    for (size_t i = 0; i < grid.size(); ++i) {
        int k = grid[i];
        double random = .5 + .5 * rng.bipolar();
        bool anchor = i == 0 || i == grid.size() / 2;
        if (!anchor && random > b.density)
            continue;
        int stride = int(std::round(rng.bipolar() * 2.29));
        if (stride == 0)
            stride = half ? -1 : 1;
        if (degree + stride > 9 || degree + stride < -2)
            stride = -stride;
        degree += stride;
        int note = degree;
        if (!b.motif.empty()) {
            int offset = b.motif[(result.slots.size() + half * grid.size()) % b.motif.size()];
            note = section == 1 ? 4 - offset : section + offset;
        }
        result.slots.push_back(k);
        result.degrees.push_back(note);
    }
    return result;
}
Arr melody(const Brief& b, const Changes& changes) {
    Arr notes;
    Rng rng{mix32(b.seed + 1597)};
    int previous = -1;
    for (int bar = 0; bar < b.bars; ++bar) {
        int section = b.form[(bar / 2) % b.form.size()] - 'A';
        auto phrase = fragment(b, section, bar % 2);
        bool close = bar == b.bars - 1 && !b.loop;
        if (close)
            phrase.slots = {0, int(b.style.bar * 2)};
        for (size_t k = 0; k < phrase.slots.size(); ++k) {
            double pos = phrase.slots[k] * .25;
            double next = k + 1 < phrase.slots.size() ? phrase.slots[k + 1] * .25 : b.style.bar;
            double at = b.style.bar * bar + pos;
            double len = (next - pos) * (close ? .91 : k % 3 == 2 ? .72 : .94);
            int target = degree_pitch(b, phrase.degrees[k], b.root);
            bool anchor = k == 0 || k == phrase.slots.size() / 2;
            int pitch = anchor ? resolve(target, changes[bar]) : target;
            if (b.motif.empty() && pitch == previous) {
                int alternate = degree_pitch(b, phrase.degrees[k] + (bar % 2 ? -1 : 1), b.root);
                if (!anchor || resolve(alternate, changes[bar]) != pitch)
                    pitch = anchor ? resolve(alternate, changes[bar]) : alternate;
            }
            if (close && k == 1)
                pitch = resolve(degree_pitch(b, 0, b.root), changes[bar]);
            previous = pitch;
            double v =
                std::clamp((k == 0 ? .81 : .68) + .072 * rng.bipolar() + .033 * section, .28, .97);
            Arr note{at, pitch, len, std::round(v * 1000.) / 1000.};
            if (b.lead.family == "voice") {
                constexpr const char* vowels[] = {"ma", "nei", "hu", "so", "ma", "sha", "nei", "hu"};
                note.emplace_back("normal");
                note.emplace_back(vowels[notes.size() % 8]);
            } else if (len >= .92 && b.lead.family == "wind") {
                note.emplace_back("tenuto");
                note.emplace_back(k == 0 ? "scoop" : "taper");
            } else if (len >= 1.43 && b.lead.family == "bowed") {
                note.emplace_back("tenuto");
                note.emplace_back("swell");
            } else if (k == 0 && bar % 2 == 0)
                note.emplace_back("accent");
            notes.emplace_back(std::move(note));
        }
    }
    return notes;
}
} // namespace

Obj track(const Sound& s, const char* id, double gain, double pan, double room) {
    Obj p = s.fields();
    p["id"] = id;
    p["gain_db"] = gain;
    p["pan"] = pan;
    p["room"] = room;
    return p;
}

namespace {
Arr percussion(const Brief& b, int lane) {
    if (b.modern() && (b.arrangement != "steady" || b.style.idiomatic || !b.grid.empty()))
        return groove(b, lane);
    Arr notes;
    std::string_view style = b.style.id;
    int steps = int(b.style.bar * 4);
    int pulses = b.style.pulses;
    for (int bar = 0; bar < b.bars; ++bar) {
        bool fill = (bar % 4 == 3);
        bool close = bar == b.bars - 1 && !b.loop;
        for (int k = 0; k < steps; ++k) {
            if (close && (k > steps / 2 || (b.ending == "stop" && k > 2)))
                break;
            bool play;
            if (lane == 0) {
                if (style == "club")
                    play = k % 4 == 0;
                else if (style == "sand")
                    play = k == 0 || k == 8;
                else if (style == "waltz" || style == "jazz")
                    play = k == 0;
                else
                    play = k == 0 || k == steps / 2 || (k == steps - 3 && bar % 2 == 1);
            } else if (lane == 1) {
                play = style == "sand"                       ? k == 4 || k == 10
                       : style == "river" || style == "silk" ? k == 3 || k == 6 || k == 12
                                                             : k % 8 == 4;
                if (fill && !close && k == steps - 2)
                    play = true;
            } else {
                // Distribute the high hits evenly even in the 7/8 and 5/4 styles.
                int rotation = style == "club" ? 2 : 0;
                play = ((k + steps - rotation) * pulses) % steps < pulses;
                if (style == "jazz")
                    play = k % 4 == 0 || k % 8 == 6;
            }
            if (!play)
                continue;
            double vel = lane == 0 ? .82 : lane == 1 ? .67 : k % 4 ? .43 : .62;
            double at = bar * b.style.bar + k * .25;
            notes.emplace_back(Arr{at, "x", .17, vel});
        }
    }
    return notes;
}
} // namespace
Json write(const Brief& b, Obj& info) {
    Arr symbols, parts;
    Changes changes;
    if (b.drone) {
        for (const auto& s : b.sections)
            for (int i = 0; i < s.bars; ++i)
                symbols.emplace_back(Arr{(s.first + i) * b.style.bar, spell(s.root) + "5"});
        info["drone"] = true;
    } else if (b.classic) {
        for (int i = 0; i < b.bars; ++i)
            symbols.emplace_back(Arr{i * b.style.bar, b.classic_chord(i)});
    } else {
        symbols = harmony(b);
    }
    for (const auto& entry : symbols) {
        const auto& pair = *entry.as<Arr>();
        changes.push_back(chord(*pair[0].as<double>(), *pair[1].as<std::string>(), "/progression"));
    }
    double trim = b.lead.family == "wind" || b.lead.family == "bowed" ? -3.4 : -1.5;
    auto lead = track(b.lead, "theme", trim, .07, .24);
    lead["notes"] = b.classic ? melody(b, changes) : develop(b, changes);
    if (b.fields.has("lead_gesture")) {
        // Override only this line, before a canon copies it. Fast notes
        // retain their articulation but have no time for a full ornament.
        auto name = b.fields.str("lead_gesture");
        for (auto& note : std::get<Arr>(lead.at("notes").value)) {
            auto& row = std::get<Arr>(note.value);
            if (row.size() > 5)
                row.resize(5);
            if (name == "plain" || *row[2].as<double>() * 60. / b.bpm < .22)
                continue;
            if (row.size() == 4)
                row.emplace_back("normal");
            row.emplace_back(name);
        }
    }
    lead["delay"] = .115;
    std::string_view style = b.style.id;
    bool electric = b.modern() && (style == "rock" || style == "metal" || style == "punk");
    if (electric) {
        lead["gain_db"] = -2.8;
        lead["inserts"] = Arr{Obj{{"type", "highpass"}, {"hz", 143}},
                              Obj{{"type", "drive"}, {"drive_db", 18}, {"mix", .72}},
                              Obj{{"type", "eq"}, {"hz", 2350}, {"db", 4}}};
    } else if (style == "rock")
        lead["inserts"] = Arr{Obj{{"type", "drive"}, {"drive_db", 8}, {"mix", .36}},
                              Obj{{"type", "eq"}, {"hz", 2400}, {"db", 3}}};
    else if (style == "vocal" || style == "jazz")
        lead["inserts"] = Arr{Obj{{"type", "compressor"}, {"threshold_db", -17}, {"ratio", 2.3}}};
    else if (style == "ambient")
        lead["inserts"] = Arr{Obj{{"type", "autopan"}, {"rate_hz", .18}, {"depth", .48}}};
    parts.emplace_back(std::move(lead));
    auto comp = track(find_sound(b.style.harmony, "/style"), "chords", -7.6, -.29, .23);
    comp["pattern"] = b.drone ? "hold" : b.style.pattern;
    comp["octave"] = 3;
    comp["humanize_ms"] = 5;
    if (b.bars >= 4)
        comp["automation"] =
            Obj{{"gain_db", Arr{Arr{0, -9.5}, Arr{b.beats() * .59, -6.8}, Arr{b.beats(), -9.5}}}};
    if (electric) {
        comp["octave"] = 2;
        comp["pan"] = -.44;
        comp["inserts"] = Arr{Obj{{"type", "highpass"}, {"hz", 92}},
                              Obj{{"type", "drive"}, {"drive_db", 19}, {"mix", .9}},
                              Obj{{"type", "eq"}, {"hz", 2090}, {"db", 5}}};
        if (b.bars >= 4)
            comp["automation"] = Obj{{"gain_db", Arr{Arr{0, -3}, Arr{b.beats() * .67, -1.5},
                                                       Arr{b.beats(), b.loop ? -3 : -4}}}};
    } else if (style == "lofi")
        comp["inserts"] =
            Arr{Obj{{"type", "lowpass"}, {"hz", 3880}}, Obj{{"type", "drive"}, {"mix", .26}},
                Obj{{"type", "crusher"}, {"mix", .09}, {"bits", 9}}};
    else if (style == "electro")
        comp["inserts"] = Arr{Obj{{"type", "phaser"}, {"rate_hz", .29}, {"mix", .37}}};
    else if (style == "odd")
        comp["inserts"] = Arr{Obj{{"type", "tremolo"}, {"rate_hz", b.bpm / 30.}, {"depth", .34}}};
    bool cut = b.ending == "stop" && b.arrangement == "steady";
    if (cut)
        comp["end"] = b.beats() - b.style.bar + .81;
    parts.emplace_back(std::move(comp));
    auto bass = track(find_sound(b.style.bass, "/style"), "bass", -4.3, -.04, .09);
    bass["pattern"] = b.drone ? "root" : b.style.line;
    bass["octave"] = 2;
    if (cut)
        bass["end"] = b.beats() - b.style.bar + .81;
    if (b.modern() && style == "silk" && b.band == 1)
        bass["gain_db"] = -10.;
    // In octave one a fifth below C1 can land on Ab0, below the
    // supported range. Keep that bass line in the standard register.
    auto tooLow = [](const Chord& c) {
        int fifth = c.intervals[std::min<size_t>(2, c.intervals.size() - 1)];
        return c.bass == 0 && (c.root + fifth) % 12 == 8;
    };
    if (electric && std::none_of(changes.begin(), changes.end(), tooLow))
        bass["octave"] = 1;
    parts.emplace_back(std::move(bass));
    const char* kit[] = {b.style.low, b.style.mid, b.style.high};
    const char* ids[] = {"low", "mid", "high"};
    for (int i = 0; i < 3; ++i)
        if (*kit[i]) {
            double gain = i == 0 ? -5. : i == 1 ? -8. : -10.;
            if (electric)
                gain += i == 0 ? 5. : i == 1 ? 6. : 3.;
            auto drum = track(find_sound(kit[i], "/style"), ids[i], gain,
                              i == 2   ? .31
                              : i == 1 ? -.12
                                       : 0.,
                              .1);
            auto hits = percussion(b, i);
            if (hits.empty())
                continue;
            drum["notes"] = std::move(hits);
            parts.emplace_back(std::move(drum));
        }
    if (b.arrangement != "steady")
        orchestrate(b, changes, parts, info);
    if (b.method == "canon" || b.method == "call_response")
        write_dialogue(b, changes, parts, info);
    if (b.fields.has("lead_gesture")) {
        const auto& line = *parts.front().as<Obj>()->at("notes").as<Arr>();
        info["ornamented_notes"] = int(std::count_if(line.begin(), line.end(),
            [](const Json& row) { return row.as<Arr>()->size() == 6; }));
    }
    if (b.modern() && std::string_view(b.style.technique) == "octave") {
        auto doubling = track(b.lead, "octave", -9., -.19, .15);
        Arr notes;
        for (const auto& event : *parts.front().as<Obj>()->at("notes").as<Arr>()) {
            auto row = *event.as<Arr>();
            row[1] = *row[1].as<double>() + 12;
            notes.emplace_back(std::move(row));
        }
        doubling["notes"] = std::move(notes);
        if (info.count("ensemble"))
            std::get<Arr>(info.at("ensemble").value).emplace_back(Obj{
                {"id","octave"}, {"sound", doubling.count("patch") ? doubling.at("patch") : doubling.at("instrument")}});
        parts.emplace_back(std::move(doubling));
    }
    return Obj{{"version", 1},
               {"title", b.title},
               {"bpm", b.bpm},
               {"beats", b.beats()},
               {"swing", b.swing},
               {"loop", b.loop},
               {"tail", b.loop ? 0. : 1.8},
               {"seed", double(b.seed)},
               {"chords", std::move(symbols)},
               {"parts", std::move(parts)}};
}
} // namespace writer

Json compose(const Json& brief, Obj& info) {
    writer::Brief b(brief);
    Arr sections;
    for (auto& s : b.sections)
        sections.emplace_back(Obj{{"section", s.name},
                                  {"start_bar", s.first + 1},
                                  {"bars", s.bars},
                                  {"key", writer::spell(s.root)}});
    Obj report =
        Obj{{"generator", b.classic ? "classic" : b.previous ? "develop03" : "develop"},
            {"sections", std::move(sections)},
            {"beats_per_bar", b.style.bar},
            {"progression_repeats", !b.progression.empty() && int(b.progression.size()) < b.bars}};
    report["arrangement"] = b.arrangement;
    report["method"] = b.modern() ? b.method : "legacy";
    report["performance"] = b.performance;
    report["seed"] = double(b.seed);
    if (b.modern()) {
        report["seeds"] = Obj{{"melody", double(b.melody_seed)}, {"harmony", double(b.harmony_seed)},
                              {"rhythm", double(b.rhythm_seed)}, {"arrangement", double(b.arrangement_seed)}};
        report["temperature"] = b.temperature;
        report["temperatures"] = Obj{{"melody", b.melody_heat.value},
                                     {"harmony", b.harmony_heat.value},
                                     {"rhythm", b.rhythm_heat.value},
                                     {"arrangement", b.arrangement_heat.value}};
        report["ending"] = b.ending;
        report["band"] = b.band;
    }
    auto score = writer::write(b, report);
    auto& data = std::get<Obj>(score.value);
    if (b.performance != "classic")
        data["performance"] = b.performance;
    // The score compiler validates explicit tuning with the same paths
    // and limits as a hand-edited score.
    if (b.fields.has("temperament")) {
        b.fields.forbid("tuning_cents", "Choose temperament or tuning_cents");
        data["temperament"] = b.fields.get("temperament");
    } else if (b.fields.has("tuning_cents"))
        data["tuning_cents"] = b.fields.get("tuning_cents");
    else if (*b.palette.tuning)
        data["temperament"] = Obj{{"system", b.palette.tuning}, {"root", writer::spell(b.root)}};
    // Keep the bar grid for editing in scores outside the default 4/4.
    if (b.modern() && b.style.bar != 4) {
        int unit = b.style.bar == 3.5 || std::string_view(b.style.pattern) == "jig_step" ? 8 : 4;
        std::get<Obj>(score.value)["meter"] = Arr{Json(Arr{0, int(b.style.bar * unit / 4), unit})};
    }
    Arr warnings;
    if (*b.palette.tuning && !b.fields.has("temperament") && !b.fields.has("tuning_cents") &&
        std::any_of(b.sections.begin(), b.sections.end(), [&](auto& s) { return s.root != b.root; }))
        warnings.emplace_back(Obj{{"code", "fixed_tuning"}, {"path", "/structure"},
                                  {"message", "The scale tuning stays rooted at the original key."}});
    if (b.fields.has("lead_gesture") && b.fields.str("lead_gesture") != "plain" &&
        *report.at("ornamented_notes").as<double>() == 0)
        warnings.emplace_back(Obj{{"code", "short_notes"}, {"path", "/lead_gesture"},
                                  {"message", "No lead note lasts 220 ms. Try a slower tempo."}});
    if (b.fields.has("temperature") && b.fields.has("temperatures") &&
        b.fields.get("temperatures").as<Obj>()->size() == 4) {
        warnings.emplace_back(Obj{
            {"code", "temperature_overridden"}, {"path", "/temperatures"},
            {"message", "All four temperatures are fixed. Remove at least one override "
                        "to use the global temperature."}});
    }
    info["warnings"] = std::move(warnings);
    info["composition"] = std::move(report);
    return score;
}
Obj composer_catalog() {
    Arr styles, methods;
    for (auto method : writer::methods)
        methods.emplace_back(method);
    for (auto& s : writer::styles)
        styles.emplace_back(Obj{{"id", s.id},
                                {"label_ja", s.label},
                                {"method", s.method},
                                {"performance", s.idiomatic ? "live" : "classic"},
                                {"technique", s.technique},
                                {"pattern", s.pattern},
                                {"line", s.line},
                                {"drums", Arr{s.low, s.mid, s.high}},
                                {"scale", s.scale},
                                {"beats_per_bar", s.bar},
                                {"bpm", s.bpm},
                                {"swing", s.swing},
                                {"lead", s.lead},
                                {"harmony", s.harmony},
                                {"bass", s.bass}});
    Obj scales, defaults;
    for (auto& [id, palette] : writer::palettes) {
        Arr semitones;
        for (int n : palette.steps)
            semitones.emplace_back(n);
        scales[id] = std::move(semitones);
        if (palette.drone)
            defaults[id] = Obj{{"drone", true}, {"performance", "acoustic"},
                               {"tuning", *palette.tuning ? palette.tuning : "equal"}};
    }
    return {{"styles", std::move(styles)},
            {"methods", std::move(methods)},
            {"performances", Arr{"classic","live","acoustic","expressive"}},
            {"scale_defaults", std::move(defaults)},
            {"scales", std::move(scales)},
            {"sections", writer::roles()},
            {"arrangements", writer::arrangements()},
            {"generators", Arr{"develop", "develop03", "classic"}},
            {"temperature", Obj{{"min", 0}, {"max", 1}, {"default", writer::Temperature::standard}}},
            {"random_seed", "random"},
            {"seed_domains", Arr{"melody", "harmony", "rhythm", "arrangement"}},
            {"endings", Arr{"auto", "resolve", "plagal", "hold", "stop", "open"}},
            {"brief", Obj{{"version", 1}, {"style", "silk"}, {"key", "D"}, {"bars", 8}, {"seed", 19}}}};
}
} // namespace lac

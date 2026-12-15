#include "patch.hpp"
#include "fields.hpp"
#include "factory.hpp"

namespace lac {
namespace {
const Arr waves{"sine",    "triangle", "saw",   "pulse", "bell",  "reed",  "hollow", "formant",
                "drawbar", "arc",      "chime", "nasal", "fifth", "spike", "comb",   "octaves"};
const Arr modes{"lp12", "lp24", "bp", "hp", "notch", "vowel"};
const Arr shapes{"sine", "triangle", "saw", "square", "random"};
const Arr sources{"lfo1", "lfo2", "env", "amp", "velocity", "key", "random", "macro1", "macro2"};
const Arr destinations{"pitch", "cutoff", "resonance", "pulse", "level",
                       "pan",   "fm",     "detune",    "morph", "ring"};
struct Range {
    const char* name;
    double lo, hi;
};
constexpr Range controls[] = {{"gain_db", -60, 12}, {"pan", -1, 1},        {"room", 0, 1},
                              {"delay", 0, 1},      {"cutoff", 30, 20000}, {"resonance", 0, .98},
                              {"macro1", 0, 1},     {"macro2", 0, 1}};
static_assert(sizeof(controls) / sizeof(controls[0]) == size_t(Control::Count));

const Obj& base() {
    static const Obj defaults = *parse(R"({
        "osc":[{"wave":"saw"}], "unison":1, "detune":9, "spread":0.8,
        "noise":0,"morph":0,"ring":0, "fm":0, "drive":0.1, "glide_ms":0, "chorus":0,
        "macro1":0, "macro2":0,
        "amp":{"attack":0.009,"decay":0.25,"sustain":0.68,"release":0.33},
        "env":{"attack":0.008,"decay":0.34,"sustain":0.18,"release":0.32},
        "filter":{"mode":"lp12","cutoff":1800,"resonance":0.17,"env":1.45,"key":0.5,"velocity":0.8},
        "lfo1":{"shape":"sine","hz":5.1,"beats":0,"delay":0.22,"phase":0},
        "lfo2":{"shape":"triangle","hz":0.23,"beats":0,"delay":0,"phase":0},
        "routes":[{"from":"macro1","to":"cutoff","amount":2},{"from":"macro2","to":"pitch","amount":0.12}]
    })")
                                     .as<Obj>();
    return defaults;
}

template <class T> T choice(const Fields& f, const char* key, const Arr& options) {
    auto value = f.str(key);
    for (size_t i = 0; i < options.size(); ++i)
        if (value == *options[i].as<std::string>())
            return T(i);
    throw Error("enum", f.path + "/" + key, "Choose one of " + Json(options).dump());
}
void merge(Obj& into, const Obj& src, const std::string& path) {
    for (auto& [key, val] : src) {
        if (key == "preset")
            continue;
        auto it = into.find(key);
        if (it == into.end())
            throw Error("unknown", path + "/" + pointer_key(key), "Unknown patch parameter");
        if (auto obj = it->second.as<Obj>()) {
            auto values = val.as<Obj>();
            if (!values)
                throw Error("type", path + "/" + key, "Expected an object");
            Obj result = *obj;
            for (auto& [field, value] : *values)
                result[field] = value;
            it->second = std::move(result);
        } else
            it->second = val;
    }
}
Adsr envelope(const Json& j, const std::string& path) {
    Fields e(j, path, {"attack", "decay", "sustain", "release"});
    return {e.num("attack", 0, 0, 10), e.num("decay", 0, 0, 10), e.num("sustain", 1, 0, 1),
            e.num("release", 0, 0, 8)};
}
Lfo lfo(const Json& j, const std::string& path) {
    Fields f(j, path, {"shape", "hz", "beats", "delay", "phase"});
    double sync = f.num("beats", 0, 0, 64);
    if (sync > 0 && sync < .03125)
        throw Error("range", path + "/beats", "Use 0 or 1/32..64");
    return {choice<Shape>(f, "shape", shapes), f.num("hz", 0, .01, 40), sync, f.num("delay", 0, 0, 8),
            f.num("phase", 0, 0, 1)};
}
} // namespace

Patch read_patch(const Json& value, const std::string& path) {
    auto src = value.as<Obj>();
    auto name = value.as<std::string>();
    if (!src && !name)
        throw Error("type", path, "Use a patch object or a preset name");
    if (src && src->count("preset"))
        name = &string(src->at("preset"), path + "/preset");
    Obj data = base();
    if (name) {
        auto preset = presets().find(*name);
        if (preset == presets().end())
            throw Error("preset", src ? path + "/preset" : path, "Unknown synth preset; run catalog");
        merge(data, *preset->second.as<Obj>(), path);
    }
    if (src)
        merge(data, *src, path);
    Patch result{};
    Arr normal;
    auto& oscillators = array(data.at("osc"), path + "/osc", 1, 3);
    for (size_t i = 0; i < oscillators.size(); ++i) {
        auto p = path + "/osc/" + std::to_string(i);
        Fields f(oscillators[i], p,
                 {"wave", "wave_to", "level", "semi", "cents", "pulse", "pan", "phase"});
        auto wave = choice<Wave>(f, "wave", waves);
        Oscillator osc{wave,
                       oscillators[i].as<Obj>()->count("wave_to") ? choice<Wave>(f, "wave_to", waves)
                                                                  : wave,
                       f.num("level", 1, 0, 1),
                       f.num("semi", 0, -36, 36),
                       f.num("cents", 0, -100, 100),
                       f.num("pulse", .5, .05, .95),
                       f.num("pan", 0, -1, 1),
                       f.num("phase", -1, -1, 1)};
        result.osc.push_back(osc);
        normal.emplace_back(Obj{{"wave", f.str("wave")},
                                {"wave_to", waves[size_t(osc.wave_to)]},
                                {"level", osc.level},
                                {"semi", osc.semi},
                                {"cents", osc.cents},
                                {"pulse", osc.pulse},
                                {"pan", osc.pan},
                                {"phase", osc.phase}});
    }
    data.at("osc") = std::move(normal);
    result.amp = envelope(data.at("amp"), path + "/amp");
    result.env = envelope(data.at("env"), path + "/env");
    result.lfo[0] = lfo(data.at("lfo1"), path + "/lfo1");
    result.lfo[1] = lfo(data.at("lfo2"), path + "/lfo2");
    Fields filter(data.at("filter"), path + "/filter",
                  {"mode", "cutoff", "resonance", "env", "key", "velocity"});
    result.filter = {choice<Mode>(filter, "mode", modes), filter.num("cutoff", 0, 30, 20000),
                     filter.num("resonance", 0, 0, .98),  filter.num("env", 0, -8, 8),
                     filter.num("key", 0, -1, 1),         filter.num("velocity", 0, -4, 4)};
    auto& links = array(data.at("routes"), path + "/routes", 0, 16);
    for (size_t i = 0; i < links.size(); ++i) {
        Fields r(links[i], path + "/routes/" + std::to_string(i), {"from", "to", "amount"});
        result.routes.push_back({choice<Source>(r, "from", sources),
                                 choice<Dest>(r, "to", destinations),
                                 number(r.get("amount"), r.path + "/amount", -48, 48)});
    }
    auto get = [&](const char* k, double lo, double hi, bool integer = false) {
        return number(data.at(k), path + "/" + k, lo, hi, integer);
    };
    result.unison = int(get("unison", 1, 7, true));
    result.detune = get("detune", 0, 60);
    result.spread = get("spread", 0, 1);
    result.noise = get("noise", 0, 1);
    result.fm = get("fm", 0, 6);
    result.morph = get("morph", 0, 1);
    result.ring = get("ring", 0, 1);
    result.drive = get("drive", 0, 1);
    result.glide_ms = get("glide_ms", 0, 2000);
    result.chorus = get("chorus", 0, 1);
    result.macro1 = get("macro1", 0, 1);
    result.macro2 = get("macro2", 0, 1);
    result.data = std::move(data);
    return result;
}

Json patch_catalog() {
    Obj bank;
    for (const auto& [name, raw] : presets())
        bank[name] = read_patch(name, "").data;
    Obj info;
    for (const auto& [key, label] : patch_labels())
        info[key] =
            Obj{{"label_ja", label.label}, {"family", label.family}, {"gm_program_0", label.program}};
    Obj ranges;
    for (auto& c : controls)
        ranges[c.name] = Arr{c.lo, c.hi};
    return Obj{{"presets", std::move(bank)}, {"info", std::move(info)},        {"waves", waves},
               {"filters", modes},           {"lfo_shapes", shapes},           {"sources", sources},
               {"targets", destinations},    {"automation", std::move(ranges)}};
}

Automation read_automation(const Json& value, const std::string& path, bool synth, double beats,
                           bool loop) {
    auto fields = value.as<Obj>();
    if (!fields)
        throw Error("type", path, "Expected a map from parameter to points");
    Automation result;
    for (auto& [k, v] : *fields) {
        auto where = path + "/" + pointer_key(k);
        size_t i = 0;
        while (i < result.size() && controls[i].name != k)
            ++i;
        if (i == result.size())
            throw Error("unknown", where, "Unknown automation parameter");
        if (!synth && i >= size_t(Control::Cutoff))
            throw Error("conflict", where, "Synth only");
        for (auto& row : array(v, where, 1, 512)) {
            auto at = where + "/" + std::to_string(result[i].size());
            auto& pair = array(row, at, 2, 2);
            double t = number(pair[0], at + "/0", 0, beats);
            if (!result[i].empty() && result[i].back().at >= t)
                throw Error("time", at + "/0", "Automation beats must increase");
            result[i].push_back({t, number(pair[1], at + "/1", controls[i].lo, controls[i].hi)});
        }
        if (loop && result[i].front().at == 0 && result[i].back().at == beats &&
            result[i].front().value != result[i].back().value)
            throw Error("loop_seam", where,
                        "Match values at beat zero and the loop end, or omit one endpoint");
    }
    return result;
}
Obj automation_json(const Automation& curves) {
    Obj obj;
    for (size_t i = 0; i < curves.size(); ++i) {
        if (curves[i].empty())
            continue;
        Arr rows;
        for (auto& point : curves[i])
            rows.emplace_back(Arr{point.at, point.value});
        obj[controls[i].name] = std::move(rows);
    }
    return obj;
}
} // namespace lac

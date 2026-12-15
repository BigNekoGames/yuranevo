#include "effects.hpp"
#include "fields.hpp"

namespace lac {
namespace {
struct Knob {
    const char* name;
    double minimum, maximum, initial;
    bool whole = false;
};
struct EffectSpec {
    Effect type;
    const char *id, *label;
    double wet;
    std::vector<Knob> knobs;
};
constexpr Knob hz{"rate_hz", .02, 20, .44}, depth{"depth", 0, 1, .66};
constexpr Knob filter_q{"q", .25, 8, .707}, feedback{"feedback", -.85, .85, .35};
const EffectSpec effects[] = {
    {Effect::Highpass, "highpass", "低域カット", 1, {{"hz", 25, 16000, 135}, filter_q}},
    {Effect::Lowpass, "lowpass", "高域カット", 1, {{"hz", 25, 20000, 3100}, filter_q}},
    {Effect::Peak, "eq", "ピーキングEQ", 1, {{"hz", 40, 18000, 1700}, filter_q, {"db", -18, 18, 4}}},
    {Effect::Compressor,
     "compressor",
     "コンプレッサー",
     1,
     {{"threshold_db", -50, 0, -19},
      {"ratio", 1, 20, 4},
      {"attack_ms", .5, 200, 12},
      {"release_ms", 5, 500, 95},
      {"makeup_db", 0, 18, 2}}},
    {Effect::Drive,
     "drive",
     "サチュレーション",
     .65,
     {{"drive_db", 0, 32, 12}, {"tone_hz", 400, 20000, 4800}}},
    {Effect::Crush,
     "crusher",
     "ビットクラッシャー",
     .54,
     {{"bits", 3, 16, 7, true}, {"hold", 1, 64, 5, true}}},
    {Effect::Tremolo, "tremolo", "トレモロ", 1, {{"rate_hz", .02, 20, 5.3}, depth}},
    {Effect::Pan, "autopan", "オートパン", 1, {hz, depth}},
    {Effect::Phaser, "phaser", "フェイザー", .5, {hz, depth, feedback}},
    {Effect::Flanger, "flanger", "フランジャー", .48, {hz, depth, feedback}},
    {Effect::Chorus, "chorus", "ステレオコーラス", .36, {hz, depth, {"delay_ms", 6, 36, 15}}},
    {Effect::Rotary,
     "rotary",
     "回転スピーカー",
     .78,
     {{"rate_hz", .02, 12, 4.9}, depth, {"split_hz", 200, 2400, 810}}}};
} // namespace
Obj insert_catalog() {
    Obj specs;
    for (auto& spec : effects) {
        Obj params{{"mix", Arr{0, 1, spec.wet}}};
        Arr integers;
        for (auto& k : spec.knobs) {
            params[k.name] = Arr{k.minimum, k.maximum, k.initial};
            if (k.whole)
                integers.emplace_back(k.name);
        }
        specs[spec.id] = Obj{{"label_ja", spec.label},
                             {"controls", std::move(params)},
                             {"integers", std::move(integers)}};
    }
    return specs;
}
std::vector<Insert> read_inserts(const Json& value, const std::string& path) {
    std::vector<Insert> result;
    for (auto& row : array(value, path, 0, 6)) {
        auto p = path + "/" + std::to_string(result.size());
        auto obj = row.as<Obj>();
        if (!obj)
            throw Error("type", p, "Expected an insert object");
        if (!obj->count("type"))
            throw Error("required", p + "/type", "Specify an effect type");
        auto& id = string(obj->at("type"), p + "/type");
        const EffectSpec* spec = nullptr;
        for (auto& fx : effects)
            if (id == fx.id)
                spec = &fx;
        if (!spec)
            throw Error("effect", p + "/type", "See catalog.inserts for effect types");
        Obj settings{{"type", id}, {"mix", spec->wet}};
        auto read = [&](const Knob& knob) {
            auto it = obj->find(knob.name);
            settings[knob.name] = it == obj->end() ? knob.initial
                                                   : number(it->second, p + "/" + knob.name,
                                                            knob.minimum, knob.maximum, knob.whole);
        };
        read({"mix", 0, 1, spec->wet});
        for (auto& knob : spec->knobs)
            read(knob);
        for (const auto& kv : *obj)
            if (!settings.count(kv.first))
                throw Error("unknown", p + "/" + pointer_key(kv.first), "Unknown control for " + id);
        result.push_back({spec->type, std::move(settings)});
    }
    return result;
}
} // namespace lac

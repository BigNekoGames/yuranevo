#include "writing.hpp"

namespace lac::writer {
namespace {
// The family selects a recognisable motif, not a unique random melody
// for each appearance. Intro and outro foreshadow and recall the theme.
const std::map<std::string, int> families = {{"intro", 0},     {"theme", 0},   {"verse", 0},
                                             {"variation", 0}, {"reprise", 0}, {"outro", 0},
                                             {"chorus", 1},    {"bridge", 2},  {"solo", 3}};
} // namespace

Arr arrangements() {
    return {"adaptive", "sparse", "full", "steady"};
}

Arr roles() {
    Arr names;
    for (const auto& item : families)
        names.emplace_back(item.first);
    return names;
}

void plan(Brief& b) {
    const auto& f = b.fields;
    auto mode = f.has("generator") ? f.str("generator") : "develop";
    if (mode != "classic" && mode != "develop" && mode != "develop03")
        throw Error("generator", "/generator", "Choose develop, develop03 or classic");
    b.classic = mode == "classic";
    b.previous = mode == "develop03";
    b.live = b.modern() && b.style.idiomatic;
    if (f.has("performance")) {
        auto performance = f.str("performance");
        if (performance != "classic" && performance != "live")
            throw Error("performance", "/performance", "Use classic or live");
        b.live = performance == "live";
    }
    b.melody_seed = b.harmony_seed = b.rhythm_seed = b.arrangement_seed = b.seed;
    if (!b.modern())
        for (auto key : {"seeds", "ending", "ensemble", "temperature", "temperatures", "method", "grid"})
            f.forbid(key, "This control requires the develop generator");
    if (f.has("seeds")) {
        Fields seeds(f.get("seeds"), "/seeds", {"melody", "harmony", "rhythm", "arrangement"});
        auto read = [&](const char* key) {
            return uint32_t(seeds.num(key, b.seed, 0, 4294967295., true));
        };
        b.melody_seed = read("melody");
        b.harmony_seed = read("harmony");
        b.rhythm_seed = read("rhythm");
        b.arrangement_seed = read("arrangement");
    }
    if (b.modern()) {
        b.temperature = f.num("temperature", Temperature::standard, 0, 1);
        b.melody_heat = b.harmony_heat = b.rhythm_heat = b.arrangement_heat = Temperature{b.temperature};
        if (f.has("temperatures")) {
            Fields levels(f.get("temperatures"), "/temperatures",
                          {"melody", "harmony", "rhythm", "arrangement"});
            b.melody_heat.value = levels.num("melody", b.temperature, 0, 1);
            b.harmony_heat.value = levels.num("harmony", b.temperature, 0, 1);
            b.rhythm_heat.value = levels.num("rhythm", b.temperature, 0, 1);
            b.arrangement_heat.value = levels.num("arrangement", b.temperature, 0, 1);
        }
        b.method = f.has("method") ? f.str("method") : b.style.method;
        if (std::find(std::begin(methods), std::end(methods), b.method) == std::end(methods))
            throw Error("method", "/method", "Choose a method from lac styles");
        if (f.has("grid")) {
            Fields grid(f.get("grid"), "/grid", {"call", "answer", "low", "mid", "high"});
            if (grid.members->empty())
                throw Error("size", "/grid", "Provide at least one rhythm lane");
            const int width = int(4 * b.style.bar);
            for (const auto& [name, row] : *grid.members) {
                auto path = "/grid/" + name;
                if ((name == "low" && !*b.style.low) || (name == "mid" && !*b.style.mid) ||
                    (name == "high" && !*b.style.high))
                    throw Error("grid", path, "This style has no such percussion part");
                auto& lane = b.grid[name];
                for (const auto& hit : array(row, path, 1, width)) {
                    auto pos = path + "/" + std::to_string(lane.size());
                    int step = int(number(hit, pos, 0, width - 1, true));
                    if (!lane.empty() && step <= lane.back())
                        throw Error("grid", pos, "Grid steps must be strictly increasing");
                    lane.push_back(step);
                }
            }
        }
        choose_band(b);
        b.ending = f.has("ending") ? f.str("ending") : "auto";
        if (b.loop) {
            if (b.ending != "auto")
                throw Error("conflict", "/ending", "A loop has no ending");
            b.ending = "loop";
        } else if (b.ending == "auto") {
            // The final gesture and section layout belong to the overall form.
            auto rng = stream(b.seed, 401, 0);
            const char* options[] = {"resolve", "plagal", "hold", "stop", "resolve", "open"};
            b.ending = options[int(unit_random(rng) * 6)];
            if (!b.progression.empty() && b.ending == "open")
                b.ending = "resolve";
        } else if (b.ending != "resolve" && b.ending != "plagal" && b.ending != "hold" &&
                   b.ending != "stop" && b.ending != "open") {
            throw Error("ending", "/ending", "See lac styles for endings");
        }
        if (!f.has("form") && !f.has("structure")) {
            auto rng = stream(b.seed, 409, 0);
            // Each eight-bar group shares a theme. Long pieces can leave it
            // for a bridge or a new verse before returning in the last group.
            const char* heads[] = {"AABA", "ABAC", "AABB", "ABBA", "ABAB", "ABCA"};
            const char* middle[] = {"BCBB", "CADA", "ACCB", "BBCA", "CDCB", "CCDA"};
            b.form = heads[int(unit_random(rng) * 6)];
            for (int bar = 8; bar < b.bars; bar += 8) {
                auto index = int(unit_random(rng) * 6);
                b.form += bar + 8 >= b.bars ? heads[index] : middle[index];
            }
        }
    }
    if (b.classic) {
        for (auto key : {"structure", "variation", "complexity", "arrangement"})
            f.forbid(key, "This control requires the develop generator");
    }
    b.arrangement = b.classic ? "steady" : f.has("arrangement") ? f.str("arrangement") : "adaptive";
    auto options = arrangements();
    if (std::none_of(options.begin(), options.end(),
                     [&](const Json& j) { return b.arrangement == *j.as<std::string>(); }))
        throw Error("arrangement", "/arrangement", "Choose an arrangement from lac styles");
    b.variation = f.num("variation", .65, 0, 1);
    b.complexity = f.num("complexity", .52, 0, 1);
    int visits[4] = {};
    if (!f.has("structure")) {
        for (int i = 0; i < b.bars; i += 2) {
            char letter = b.form[(i / 2) % b.form.size()];
            int family = letter - 'A';
            b.sections.push_back(
                {std::string(1, letter), i, std::min(2, b.bars - i), b.root, family, visits[family]++});
        }
        return;
    }

    f.forbid("form", "Use either structure or form");
    int total = 0;
    const std::string structure_path = "/structure";
    for (auto& row : array(f.get("structure"), structure_path, 1, 64)) {
        auto path = "/structure/" + std::to_string(b.sections.size());
        Fields section(row, path, {"section", "bars", "key", "energy"});
        auto name = section.str("section");
        auto family = families.find(name);
        if (family == families.end())
            throw Error("section", path + "/section", "Choose a section from lac styles");
        int count = int(number(section.get("bars"), path + "/bars", 1, 64, true));
        if (total + count > 64)
            throw Error("range", path + "/bars", "The complete structure must fit in 64 bars");
        int root = b.root;
        if (section.has("key")) {
            if (!b.progression.empty())
                throw Error("conflict", path + "/key", "A section key needs automatic harmony");
            root = pitch_class(section.str("key"), path + "/key");
        }
        b.sections.push_back({name, total, count, root, family->second, visits[family->second]++});
        if (b.arrangement == "steady")
            section.forbid("energy", "Section energy needs a changing arrangement");
        b.sections.back().energy = section.num("energy", -1., 0., 1.);
        total += count;
    }
    if (total < 2)
        throw Error("range", "/structure", "Use at least two bars in total");
    if (f.has("bars") && b.bars != total)
        throw Error("conflict", "/bars", "Omit bars or match the sum of the section lengths");
    b.bars = total;
}
} // namespace lac::writer

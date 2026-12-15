#include "fields.hpp"
#include "score.hpp"

namespace lac {
namespace {
constexpr int max_points = 32;
const std::array<std::string, size_t(Phone::Count)> phone_names = {"a", "e", "i",  "o", "u", "m",
                                                                   "n", "s", "sh", "f", "h"};

bool can_breathe(const Instrument& sound) {
    std::string_view family(sound.family);
    return family == "voice" || family == "wind";
}

// Both numeric curves and vowel/consonant paths use strictly ordered pairs.
// The first and last values are held outside the supplied interval.
template <class Read> void read_pairs(const Fields& f, const std::string& key, Read read) {
    std::string path = f.path + "/" + key;
    const auto& rows = array(f.get(key), path, 1, max_points);
    double previous = -1;
    for (size_t i = 0; i < rows.size(); ++i) {
        std::string where = path + "/" + std::to_string(i);
        const auto& pair = array(rows[i], where, 2, 2);
        double at = number(pair[0], where + "/0", 0, 1);
        if (at <= previous)
            throw Error("time", where + "/0", "Positions must strictly increase from 0 to 1");
        read(at, pair[1], where + "/1");
        previous = at;
    }
}

Curve curve(const Fields& f, const std::string& key, double lo, double hi) {
    Curve result;
    if (f.has(key))
        read_pairs(f, key, [&](double at, const Json& value, const std::string& path) {
            result.push_back({at, number(value, path, lo, hi)});
        });
    return result;
}
Arr pairs(const Curve& points) {
    Arr rows;
    for (auto p : points)
        rows.emplace_back(Arr{p.at, p.value});
    return rows;
}
double ease(double x) {
    x = std::clamp(x, 0., 1.);
    return x * x * (3. - 2. * x);
}
} // namespace

std::shared_ptr<const Expression> read_expression(const Json& data, const std::string& path,
                                                  const Instrument& sound) {
    if (auto name = data.as<std::string>()) {
        if (*name == "plain")
            return nullptr;
        auto it = gestures().find(*name);
        if (it == gestures().end())
            throw Error("gesture", path, "See catalog.expression.presets");
        try {
            return read_expression(it->second, path, sound);
        } catch (const Error& e) {
            // A preset name is one scalar in the original JSON.
            throw Error(e.code, path, e.what());
        }
    }
    Fields f(data, path, {"bend", "pressure", "vibrato", "breath", "phones"});
    if (f.members->empty())
        throw Error("empty", path, "Add a gesture, or omit the sixth note field");
    if (sound.drum()) {
        f.forbid("bend", "Percussion accepts pressure only");
        f.forbid("vibrato", "Percussion accepts pressure only");
    }
    if (!can_breathe(sound))
        f.forbid("breath", "Breath requires a wind or vocal instrument");
    if (std::string_view(sound.family) != "voice")
        f.forbid("phones", "Phones require a vocal instrument");
    auto exp = std::make_shared<Expression>();
    exp->bend = curve(f, "bend", -1200, 1200);
    exp->pressure = curve(f, "pressure", 0, 2);
    exp->breath = curve(f, "breath", 0, 1);
    if (f.has("vibrato")) {
        auto p = path + "/vibrato";
        Fields v(f.get("vibrato"), p, {"cents", "hz", "delay"});
        exp->vibrato.cents = number(v.get("cents"), p + "/cents", 0, 100);
        exp->vibrato.hz = v.num("hz", 5.5, .1, 12);
        exp->vibrato.delay = v.num("delay", .2, 0, .95);
        exp->custom_vibrato = true;
    }
    if (f.has("phones"))
        read_pairs(f, "phones", [&](double at, const Json& value, const std::string& where) {
            const auto& symbol = string(value, where);
            auto it = std::find(phone_names.begin(), phone_names.end(), symbol);
            if (it == phone_names.end())
                throw Error("phone", where, "See catalog.expression.phones");
            exp->phones.push_back({at, Phone(it - phone_names.begin())});
        });
    return exp;
}

Json Expression::data() const {
    Obj out;
    if (!bend.empty())
        out["bend"] = pairs(bend);
    if (!pressure.empty())
        out["pressure"] = pairs(pressure);
    if (!breath.empty())
        out["breath"] = pairs(breath);
    if (custom_vibrato)
        out["vibrato"] = Obj{{"cents", vibrato.cents}, {"hz", vibrato.hz}, {"delay", vibrato.delay}};
    if (!phones.empty()) {
        Arr rows;
        for (auto p : phones)
            rows.emplace_back(Arr{p.at, phone_names[size_t(p.value)]});
        out["phones"] = std::move(rows);
    }
    return out;
}

double curve_value(const Curve& points, double pos, double fallback) {
    if (points.empty())
        return fallback;
    if (pos <= points.front().at)
        return points.front().value;
    if (pos >= points.back().at)
        return points.back().value;
    const auto hi = std::upper_bound(points.begin(), points.end(), pos,
                                     [](double t, const Point& p) { return t < p.at; });
    const Point& lo = *(hi - 1);
    double fraction = ease((pos - lo.at) / (hi->at - lo.at));
    return lo.value + fraction * (hi->value - lo.value);
}
double Expression::max_pitch_ratio() const {
    double top = 0;
    for (auto p : bend)
        top = std::max(top, p.value);
    return std::exp2((top + vibrato.cents) / 1200.);
}
double Expression::pitch_cents(double position, double seconds) const {
    double cents = curve_value(bend, position, 0);
    if (vibrato.cents > 0) {
        double ramp = ease((position - vibrato.delay) / std::min(.18, 1. - vibrato.delay));
        cents += ramp * vibrato.cents * std::sin(2 * pi * vibrato.hz * seconds);
    }
    return cents;
}
Arr expression_keys(const Instrument& sound) {
    Arr keys{"pressure"};
    if (!sound.drum()) {
        keys.emplace_back("bend");
        keys.emplace_back("vibrato");
    }
    if (can_breathe(sound))
        keys.emplace_back("breath");
    if (std::string_view(sound.family) == "voice")
        keys.emplace_back("phones");
    return keys;
}
Obj expression_catalog() {
    Arr phones;
    for (auto& name : phone_names)
        phones.emplace_back(name);
    return {{"presets", gestures()},
            {"reset", "plain"},
            {"note_index", 5},
            {"position", "0..1 of the played gate"},
            {"max_points", max_points},
            {"bend_cents", Arr{-1200, 1200}},
            {"pressure", Arr{0, 2}},
            {"breath", Arr{0, 1}},
            {"vibrato", Obj{{"cents", Arr{0, 100}}, {"hz", Arr{.1, 12}}, {"delay", Arr{0, .95}}}},
            {"phones", std::move(phones)},
            {"example", Arr{0, "D4", 2, .8, "normal", Obj{{"bend", Arr{Arr{0, -90}, Arr{.18, 0}}}}}}};
}
} // namespace lac

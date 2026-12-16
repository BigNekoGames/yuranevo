#include "conductor.hpp"
#include "fields.hpp"

namespace lac {
namespace {
// Integrate seconds per quarter linearly. Inversion uses the stable
// quadratic root, including the constant and nearly constant cases.
double slope(const std::vector<TempoPoint>& map, size_t i) {
    const auto& a = map[i];
    if (i + 1 == map.size() || map[i + 1].step)
        return 0;
    const auto& b = map[i + 1];
    return (b.period - a.period) / (b.beat - a.beat);
}
size_t segment(const std::vector<TempoPoint>& map, double beat) {
    auto next = std::upper_bound(map.begin(), map.end(), beat,
                                 [](double x, const TempoPoint& p) { return x < p.beat; });
    return next == map.begin() ? 0 : size_t(next - map.begin() - 1);
}
} // namespace

void Conductor::read(const Obj& score, double bpm, double beats) {
    const std::string tempoPath = "/tempo", meterPath = "/meter";
    tempo.clear();
    meter.clear();
    if (score.count("tempo")) {
        tempo.push_back({0, 60. / bpm, 0, false});
        for (auto& item : array(score.at("tempo"), tempoPath, 1, 512)) {
            auto path = "/tempo/" + std::to_string(tempo.size() - 1);
            auto& row = array(item, path, 2, 3);
            double at = number(row[0], path + "/0", 0, beats);
            double period = 60. / number(row[1], path + "/1", 30, 300);
            auto mode = row.size() == 3 ? string(row[2], path + "/2") : "ramp";
            if (mode != "ramp" && mode != "step")
                throw Error("mode", path + "/2", "Use ramp or step");
            auto& last = tempo.back();
            if (at - last.beat < 1. / 960. - 1e-10)
                throw Error("time", path + "/0", "Leave at least one MIDI tick after the last point");
            const double avg = mode == "step" ? last.period : (period + last.period) / 2;
            double elapsed = last.elapsed + (at - last.beat) * avg;
            tempo.push_back({at, period, elapsed, mode == "step"});
        }
    }
    if (score.count("meter")) {
        for (auto& item : array(score.at("meter"), meterPath, 1, 512)) {
            auto path = "/meter/" + std::to_string(meter.size());
            auto& row = array(item, path, 3, 3);
            double at = number(row[0], path + "/0", 0, beats);
            int top = int(number(row[1], path + "/1", 1, 32, true));
            int bottom = int(number(row[2], path + "/2", 1, 16, true));
            if (bottom & (bottom - 1))
                throw Error("meter", path + "/2", "Use 1, 2, 4, 8 or 16");
            if (at >= beats || (meter.empty() ? at != 0 : at <= meter.back().beat ||
                std::fmod(at - meter.back().beat, meter.back().length()) != 0))
                throw Error("time", path + "/0", "Begin at zero and change meter on bar lines");
            meter.push_back({at, top, bottom});
        }
    }
}

double Conductor::period_at(double beat) const {
    size_t i = segment(tempo, beat);
    return tempo[i].period + slope(tempo, i) * (beat - tempo[i].beat);
}
double Conductor::seconds(double beat) const {
    size_t i = segment(tempo, beat);
    double x = beat - tempo[i].beat;
    return tempo[i].elapsed + x * (tempo[i].period + slope(tempo, i) * x / 2);
}
double Conductor::beat_at(double sec) const {
    auto it = std::upper_bound(tempo.begin(), tempo.end(), sec,
                               [](double s, const TempoPoint& p) { return s < p.elapsed; });
    size_t i = it == tempo.begin() ? 0 : size_t(it - tempo.begin() - 1);
    const auto& a = tempo[i];
    double y = std::max(0., sec - a.elapsed);
    return a.beat + 2 * y / (a.period + std::sqrt(a.period * a.period + 2 * slope(tempo, i) * y));
}
std::vector<Bar> Conductor::bars(double beats) const {
    std::vector<Bar> result;
    size_t i = 0;
    for (double at = 0; at < beats;) {
        while (i + 1 < meter.size() && meter[i + 1].beat <= at)
            ++i;
        double end = std::min(beats, at + (meter.empty() ? 4 : meter[i].length()));
        result.push_back({at, end});
        at = end;
    }
    return result;
}
void Conductor::write(Obj& out) const {
    if (!tempo.empty()) {
        Arr rows;
        for (auto& p : tempo) {
            if (!p.beat)
                continue;
            Arr row{p.beat, 60. / p.period};
            if (p.step)
                row.emplace_back("step");
            rows.emplace_back(std::move(row));
        }
        out["tempo"] = std::move(rows);
    }
    if (!meter.empty()) {
        Arr rows;
        for (auto& m : meter)
            rows.emplace_back(Arr{m.beat, m.numerator, m.denominator});
        out["meter"] = std::move(rows);
    }
}
} // namespace lac

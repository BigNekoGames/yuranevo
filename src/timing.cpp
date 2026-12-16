#include "timing.hpp"
#include <charconv>
#include <limits>

namespace lac {
namespace {
double decimal(const std::string& s, double limit, bool integer = false) {
    double n = 0;
    auto r = std::from_chars(s.data(), s.data() + s.size(), n);
    if (r.ec != std::errc{} || r.ptr != s.data() + s.size() || !std::isfinite(n) || n <= 0 ||
        n > limit || (integer && n != std::floor(n)))
        throw Error("usage", "", "Use a positive duration or video rate within the documented limits");
    return n;
}
double video_rate(const std::string& fps) {
    auto slash = fps.find('/');
    double rate = slash == std::string::npos ? decimal(fps, 240)
                                             : decimal(fps.substr(0, slash), 1000000, true) /
                                                   decimal(fps.substr(slash + 1), 1000000, true);
    if (rate < 1 || rate > 240)
        throw Error("usage", "", "Use 1..240 fps, for example 24 or 30000/1001");
    return rate;
}
} // namespace
Obj Timing::fit(Json& input) const {
    bool video = !frames.empty() && !fps.empty() && seconds.empty();
    bool duration = !seconds.empty() && frames.empty() && fps.empty();
    if (!video && !duration)
        throw Error("usage", "", "Choose --seconds S or --frames N --fps RATE");
    auto source = compile(input);
    double rate = video ? video_rate(fps) : 1.;
    int count = video ? int(decimal(frames, 144000, true)) : 0;
    double length = video ? count / rate : decimal(seconds, 600);
    if (length > 600.)
        throw Error("duration", "/beats", "Target exceeds 600 seconds");

    // Solve for tempo in the sample domain, preserving score beats, pitch,
    // automation, loop intent and the original tail measured in seconds.
    int frames_out = int(std::llround(length * source.rate));
    double available = double(frames_out) / source.rate - source.tail;
    double tempo = available > 0 ? source.beats * 60. / available : 0.;
    Obj report{{"source_bpm", source.bpm}, {"target_seconds", length}, {"target_samples", frames_out}};
    if (video) {
        report["video_frames"] = count;
        report["fps"] = rate;
    }
    if (!source.clock.tempo.empty()) {
        auto& obj = std::get<Obj>(input.value);
        double factor = available > 0 ? source.seconds(source.beats) / available : 0;
        auto scale = [&](Json& value) {
            double bpm = *value.as<double>() * factor;
            if (bpm < 30. - 1e-9 || bpm > 300. + 1e-9)
                throw Error("duration", "/tempo", "Fitting the tempo curve would exceed 30..300 BPM");
            value = std::clamp(bpm, 30., 300.);
        };
        scale(obj.at("bpm"));
        for (auto& row : std::get<Arr>(obj.at("tempo").value))
            scale(std::get<Arr>(row.value)[1]);
        if (compile(input).frames() != frames_out)
            throw Error("duration", "/tempo", "Cannot fit this curve to the requested frame count");
        return report;
    }
    // A rounded target may lie a fraction of one sample past a tempo bound.
    // Clamp first, then check the actual output length at that legal tempo.
    tempo = std::clamp(tempo, 30., 300.);
    if (source.beats * (60. / tempo) + source.tail > 600.)
        tempo = std::nextafter(tempo, std::numeric_limits<double>::infinity());
    std::get<Obj>(input.value)["bpm"] = tempo;
    source.bpm = tempo;
    if (source.frames() != frames_out)
        throw Error("duration", "/bpm",
                    "Target length requires a tempo outside 30..300 BPM. Change the number of beats or "
                    "the tail.");
    return report;
}
} // namespace lac

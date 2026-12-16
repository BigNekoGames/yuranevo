#include "bends.hpp"
#include <tuple>

namespace lac {
bool needs_bends(const Score& score, const Part& part) {
    if (part.sound->drum())
        return false;
    for (const auto& n : part.notes)
        if (score.a4 != 440. || score.tuning[n.midi % 12] != 0. ||
            (n.expression && n.expression->pitch_motion()))
            return true;
    return false;
}
BendTrack pitch_events(const Score& score, const Part& part, int ppq, int available) {
    BendTrack track;
    auto tick = [&](double at) { return int(std::lround(at * ppq)); };
    const int end = tick(score.beats);
    const double concert = 1200. * std::log2(score.a4 / 440.);
    const int step = std::max(1, tick(.006 / score.spb()));
    std::vector<int> free_at;
    for (const auto& n : part.notes) {
        int at = std::min(end - 1, tick(n.at));
        int off = std::clamp(tick(n.at + n.gate()), at + 1, end);
        int ch = 0;
        while (ch < track.channels && free_at[ch] > at)
            ++ch;
        if (ch == track.channels) {
            if (ch >= available)
                throw Error("midi_limit", "/parts",
                            "Per-note bends exceed 15 pitched channels. Reduce overlapping notes or "
                            "omit --bends.");
            ++track.channels;
            free_at.push_back(0);
        }
        free_at[ch] = off;
        double cents = concert + score.tuning[n.midi % 12];
        const auto* e = n.expression.get();
        bool moving = e && e->pitch_motion();
        int previous = 8192;
        for (int t = at; t < off; t += step) {
            double pos = double(t - at) / (off - at);
            double elapsed = pos * n.gate() * score.spb();
            if (!score.clock.tempo.empty()) {
                elapsed = score.seconds(n.at + pos * n.gate()) - score.seconds(n.at);
                pos = elapsed / (score.seconds(n.at + n.gate()) - score.seconds(n.at));
            }
            double pitch = cents + (moving ? e->pitch_cents(pos, elapsed) : 0.);
            int wheel =
                std::clamp(int(std::lround(8192. + 8192. * pitch / (100. * bend_range))), 0, 16383);
            if (wheel != previous) {
                track.events.push_back({t, ch, BendEvent::Wheel, 0, wheel});
                previous = wheel;
            }
            if (!moving)
                break;
        }
        const int velocity =
            std::clamp(int(std::lround(n.velocity * (n.art == Art::Accent ? 150 : 127))), 1, 127);
        track.events.push_back({at, ch, BendEvent::On, n.midi, velocity});
        track.events.push_back({off, ch, BendEvent::Off, n.midi, 0});
        if (previous != 8192)
            track.events.push_back({off, ch, BendEvent::Center, 0, 8192});
    }
    std::sort(track.events.begin(), track.events.end(), [](auto& a, auto& b) {
        return std::tie(a.tick, a.kind, a.channel) < std::tie(b.tick, b.kind, b.channel);
    });
    return track;
}
} // namespace lac

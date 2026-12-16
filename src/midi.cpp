#include "io.hpp"
#include "bends.hpp"
#include <array>
#include <tuple>

namespace lac {
namespace {
constexpr int ppq = 960;
struct Chunk {
    std::vector<unsigned char> bytes;
    void put(int x) { bytes.push_back(static_cast<unsigned char>(x)); }
    void big(int x, int length) {
        for (int i = length - 1; i >= 0; --i)
            put(x >> (8 * i));
    }
    void var(int value) {
        if (value >= 128)
            var_more(value >> 7);
        put(value & 127);
    }
    void var_more(int value) {
        if (value >= 128)
            var_more(value >> 7);
        put(128 | (value & 127));
    }
    void text(const std::string& s) { bytes.insert(bytes.end(), s.begin(), s.end()); }
    void name(const std::string& s) {
        var(0);
        put(255);
        put(3);
        var(int(s.size()));
        text(s);
    }
    void track(Output& out, int delta) {
        var(delta);
        put(255);
        put(47);
        put(0);
        Chunk head;
        head.text("MTrk");
        head.big(int(bytes.size()), 4);
        out.write(head.bytes.data(), head.bytes.size());
        out.write(bytes.data(), bytes.size());
    }
};
struct Event {
    int tick, key, velocity;
};
int tick(double at) {
    return int(std::lround(at * ppq));
}
int pitched(int slot) {
    return slot + (slot >= 9);
}
void settings(Chunk& track, int ch, const Part& p, bool use_wheel) {
    track.var(0);
    track.put(0xc0 | ch);
    track.put(p.program);
    auto cc = [&](int key, int value) {
        track.var(0);
        track.put(0xb0 | ch);
        track.put(key);
        track.put(value);
    };
    cc(10, int(std::lround((p.pan + 1.) * 63.5)));
    if (use_wheel) {
        cc(101, 0);
        cc(100, 0);
        cc(6, bend_range);
        cc(38, 0);
        cc(101, 127);
        cc(100, 127);
    }
}
} // namespace

Obj midi(const Score& score, const fs::path& destination, bool bends) {
    int melodic = 0;
    for (auto& p : score.parts)
        melodic += !p.sound->drum();
    if (melodic > 15)
        throw Error("midi_limit", "/parts", "MIDI supports up to 15 pitched parts");
    Output out(destination);
    Chunk file;
    file.text("MThd");
    file.big(6, 4);
    file.big(1, 2);
    file.big(1 + int(score.parts.size()), 2);
    file.big(ppq, 2);
    out.write(file.bytes.data(), file.bytes.size());
    int end = tick(score.beats);
    Chunk tempo;
    tempo.name(score.title);
    // MIDI has step tempos. Use the exact average period of each
    // 1/16-quarter slice, splitting at every meter or tempo boundary.
    std::map<int, const Signature*> points{{0, nullptr}, {end, nullptr}};
    for (auto& m : score.clock.meter)
        points[tick(m.beat)] = &m;
    int lastTick = 0;
    for (auto& p : score.clock.tempo) {
        int target = tick(p.beat);
        if (!p.step)
            for (int t = lastTick + ppq / 16; t < target; t += ppq / 16)
                points.try_emplace(t, nullptr);
        points.try_emplace(target, nullptr);
        lastTick = target;
    }
    auto delta = [&](int t) {
        tempo.var(t - lastTick);
        lastTick = t;
        tempo.put(255);
    };
    lastTick = 0;
    int previous = 0;
    for (auto it = points.begin(); it != points.end(); ++it) {
        const auto& [t, meter] = *it;
        if (meter) {
            delta(t);
            tempo.put(88);
            tempo.put(4);
            tempo.put(meter->numerator);
            tempo.put(int(std::log2(meter->denominator)));
            tempo.put(24);
            tempo.put(8);
        }
        if (t >= end)
            break;
        double a = double(t) / ppq, b = double(std::next(it)->first) / ppq;
        int micros = score.clock.tempo.empty() ? int(std::lround(60000000. / score.bpm))
            : int(std::lround(1e6 * (score.seconds(b) - score.seconds(a)) / (b - a)));
        if (micros != previous) {
            delta(t);
            tempo.put(81);
            tempo.put(3);
            tempo.big(micros, 3);
            previous = micros;
        }
    }
    tempo.track(out, end - lastTick);

    int channel = 0, merged = 0, wheel_events = 0;
    for (const auto& p : score.parts) {
        Chunk track;
        track.name(p.id);
        if (!p.sound->drum())
            --melodic;
        if (bends && needs_bends(score, p)) {
            // Leave at least one channel for each subsequent pitched part.
            auto data = pitch_events(score, p, ppq, 15 - channel - melodic);
            for (int j = 0; j < data.channels; ++j)
                settings(track, pitched(channel + j), p, true);
            int time = 0;
            for (const auto& ev : data.events) {
                track.var(ev.tick - time);
                time = ev.tick;
                int ch = pitched(channel + ev.channel);
                if (ev.kind == BendEvent::Wheel || ev.kind == BendEvent::Center) {
                    track.put(0xe0 | ch);
                    track.put(ev.value & 127);
                    track.put(ev.value >> 7);
                    ++wheel_events;
                } else {
                    track.put((ev.kind == BendEvent::On ? 0x90 : 0x80) | ch);
                    track.put(ev.key);
                    track.put(ev.value);
                }
            }
            channel += data.channels;
            track.track(out, end - time);
            continue;
        }
        int ch = p.sound->drum() ? 9 : pitched(channel++);
        if (!p.sound->drum())
            settings(track, ch, p, false);

        // Note-off must precede a new note-on for the same key. Collapse
        // unresolvable unisons, and end overlaps at the next attack.
        std::array<int, 128> last;
        last.fill(-1);
        std::vector<Event> events;
        for (const auto& n : p.notes) {
            int key = p.sound->drum() ? p.sound->key : n.midi;
            int at = std::min(end - 1, tick(n.at));
            int off = std::clamp(tick(n.at + n.gate()), at + 1, end);
            int v =
                std::clamp(int(std::lround(n.velocity * (n.art == Art::Accent ? 150 : 127))), 1, 127);
            int& prev = last[key];
            if (prev >= 0) {
                if (events[prev].tick == at) {
                    events[prev].velocity = std::max(events[prev].velocity, v);
                    events[prev + 1].tick = std::max(events[prev + 1].tick, off);
                    ++merged;
                    continue;
                }
                events[prev + 1].tick = std::min(events[prev + 1].tick, at);
            }
            prev = int(events.size());
            events.push_back({at, key, v});
            events.push_back({off, key, 0});
        }
        std::sort(events.begin(), events.end(), [](auto& a, auto& b) {
            return std::tie(a.tick, a.velocity, a.key) < std::tie(b.tick, b.velocity, b.key);
        });
        int time = 0;
        for (const auto& e : events) {
            track.var(e.tick - time);
            time = e.tick;
            track.put((e.velocity ? 0x90 : 0x80) | ch);
            track.put(e.key);
            track.put(e.velocity);
        }
        track.track(out, end - time);
    }
    out.commit();
    return {{"file", destination.u8string()},
            {"format", 1},
            {"ppq", ppq},
            {"merged_unisons", merged},
            {"pitched_channels", channel},
            {"pitch_events", wheel_events},
            {"bends", bends}};
}
} // namespace lac

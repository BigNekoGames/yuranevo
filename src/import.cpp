#include "music.hpp"
#include "smf.hpp"
#include "sounds.hpp"
#include <deque>
#include <tuple>

namespace lac::smf {
namespace {
struct Hit {
    double start, end;
    int ch, key, velocity, program, pan;
};
struct Channel {
    int program = 0, pan = 64, rpn_hi = 127, rpn_lo = 127, range = 2, fine = 0, wheel = 8192;
    bool pedal = false;
    std::array<std::deque<size_t>, 128> keys;
    std::vector<size_t> held;
    Curve wheel_cents;

    void change_wheel(double now) {
        double value = (wheel - 8192) * (100. * range + fine) / 8192.;
        if (!wheel_cents.empty() && wheel_cents.back().at == now)
            wheel_cents.back().value = value;
        else
            wheel_cents.push_back({now, value});
    }
};

struct Performance {
    std::array<Channel, 16> channels;
    std::vector<Hit> hits;
    int unmatched = 0, forced = 0, unsupported = 0, tempo_count = 0, clipped_bends = 0, resampled = 0,
        other = 0;
    size_t controls = 0;
    double now = 0, bpm = 120;

    void control(Channel& c, int k, int v) {
        switch (k) {
        case 10:
            c.pan = v;
            break;
        case 64:
            c.pedal = v >= 64;
            if (!c.pedal) {
                for (auto i : c.held)
                    hits[i].end = now;
                c.held.clear();
            }
            break;
        case 101:
            c.rpn_hi = v;
            break;
        case 100:
            c.rpn_lo = v;
            break;
        case 6:
        case 38:
            if (!c.rpn_hi && !c.rpn_lo) {
                if (k == 6)
                    c.range = v;
                else
                    c.fine = v;
                c.change_wheel(now);
            } else
                ++other;
            break;
        default:
            ++other;
            break;
        }
    }

    void play(const Song& song) {
        uint64_t tick = 0;
        int tempo = 500000;
        auto advance = [&](uint64_t to) {
            now += double(to - tick) / song.division * (tempo * 1.e-6);
            tick = to;
            if (now > 600.)
                throw Error("limit", "", "MIDI exceeds 600 seconds");
        };
        for (auto& e : song.messages) {
            advance(e.tick);
            if (e.status == 0x51) {
                tempo = e.value;
                ++tempo_count;
                if (!tick)
                    bpm = 60000000. / tempo;
                continue;
            }
            int ch = e.status & 15, kind = e.status & 0xf0;
            auto& c = channels[ch];
            int key = e.key;
            if (kind == 0x90 && e.value) {
                if (hits.size() == event_limit)
                    throw Error("limit", "", "MIDI exceeds 32768 notes");
                c.keys[key].push_back(hits.size());
                hits.push_back({now, -1, ch, key, e.value, c.program, c.pan});
            } else if (kind == 0x80 || kind == 0x90) {
                auto& keys = c.keys[key];
                if (keys.empty()) {
                    ++unmatched;
                    continue;
                }
                auto i = keys.front();
                keys.pop_front();
                if (c.pedal && ch != 9)
                    c.held.push_back(i);
                else
                    hits[i].end = now;
            } else if (kind == 0xc0)
                c.program = key;
            else if (kind == 0xb0)
                control(c, key, e.value);
            else if (kind == 0xe0) {
                c.wheel = key + 128 * e.value;
                c.change_wheel(now);
            } else
                ++other;
        }
        advance(song.end);
        for (auto& hit : hits)
            if (hit.end < 0) {
                hit.end = now;
                ++forced;
            }
        // Keep elapsed time even for a multi-tempo file. The output score
        // has a single tempo and fractional quarter-note positions.
        bpm = std::clamp(bpm, 30., std::min(300., 2047. * 60. / std::max(1., now)));
    }

    void capture_pitch(const Hit& h, Arr& note) {
        const auto& wheel = channels[h.ch].wheel_cents;
        if (wheel.empty() || h.ch == 9)
            return;
        auto start = std::upper_bound(wheel.begin(), wheel.end(), h.start,
                                      [](double a, const Point& p) { return a < p.at; });
        auto last = std::lower_bound(start, wheel.end(), h.end,
                                     [](const Point& p, double b) { return p.at < b; });
        double initial = start == wheel.begin() ? 0. : (start - 1)->value;
        if (last == start && initial == 0)
            return;
        Arr points;
        auto point = [&](double t, double cents) {
            if (std::abs(cents) > 1200)
                ++clipped_bends;
            points.emplace_back(Arr{t, std::clamp(cents, -1200., 1200.)});
        };
        point(0., initial);
        int count = int(last - start);
        int used = std::min(31, count);
        if (count > used)
            ++resampled;
        // Preserve the first and last change. The renderer interpolates
        // smoothly between retained points. Do not include a reset at off.
        double previous = 0;
        for (int i = 0; i < used; ++i) {
            auto& p = start[i * (count - 1) / std::max(1, used - 1)];
            double pos = std::min(1., (p.at - h.start) / (h.end - h.start));
            if (pos > previous) {
                point(pos, p.value);
                previous = pos;
            }
        }
        controls += points.size() * 3 + 4;
        if (controls > 198000)
            throw Error("limit", "", "Too many MIDI pitch points. Split the file into sections.");
        note.emplace_back("normal");
        note.emplace_back(Obj{{"bend", std::move(points)}});
    }

    Json score() {
        using Key = std::tuple<int, int, int>;
        std::map<Key, Arr> groups;
        const double speed = bpm / 60.;
        for (const auto& h : hits) {
            bool drum = h.ch == 9;
            if (h.end <= h.start || (drum ? !midi_sound(true, h.key) : h.key < 21 || h.key > 108)) {
                ++unsupported;
                continue;
            }
            auto& notes = groups[{h.ch, drum ? h.key : h.program, h.pan}];
            if (groups.size() > 32)
                throw Error("midi_limit", "",
                            "More than 32 channel, sound and pan combinations. Split the MIDI file.");
            Arr row{h.start * speed, drum ? Json("x") : Json(h.key), (h.end - h.start) * speed,
                    h.velocity / 127.};
            capture_pitch(h, row);
            notes.emplace_back(std::move(row));
        }
        if (groups.empty())
            throw Error("midi_empty", "", "No playable MIDI notes within range");
        Arr parts;
        for (auto& [key, notes] : groups) {
            auto [channel, address, pan] = key;
            const auto* sound = midi_sound(channel == 9, address);
            if (!sound)
                throw Error("midi_data", "", "Unmapped MIDI program");
            auto part = sound->fields();
            part["id"] = "ch" + std::to_string(channel + 1) + "_" + std::to_string(parts.size() + 1);
            part["notes"] = std::move(notes);
            part["pan"] = pan == 64 ? 0. : pan / 63.5 - 1.;
            if (channel != 9)
                part["program"] = address;
            parts.emplace_back(std::move(part));
        }
        double beats = std::max(.25, now * speed);
        return Obj{{"version", 1},
                   {"bpm", bpm},
                   {"beats", beats},
                   {"tail", std::clamp(599.999 - now, 0., 1.5)},
                   {"title", "Imported MIDI"},
                   {"parts", std::move(parts)}};
    }
};
} // namespace

Json import_score(const std::string& bytes, Obj& report) {
    auto song = decode(bytes);
    auto music = std::make_unique<Performance>();
    music->play(song);
    auto result = music->score();
    report["midi"] = Obj{{"format", song.format},
                         {"ppq", song.division},
                         {"tempo_events", music->tempo_count},
                         {"skipped_notes", music->unsupported},
                         {"unmatched_offs", music->unmatched},
                         {"forced_offs", music->forced},
                         {"resampled_bends", music->resampled},
                         {"clipped_points", music->clipped_bends},
                         {"other_messages", music->other}};
    return result;
}
} // namespace lac::smf

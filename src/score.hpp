#pragma once
#include "expression.hpp"
#include "conductor.hpp"
#include "effects.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace lac {
constexpr const char* version = "0.7.1";
constexpr double pi = 3.14159265358979323846;

enum class Kind {
    Piano,
    Felt,
    Tines,
    Organ,
    Vibes,
    Marimba,
    Celesta,
    Nylon,
    Harp,
    Upright,
    Pizz,
    Strings,
    Cello,
    Flute,
    Clarinet,
    Brass,
    Pad,
    Lead,
    Pulse,
    Sub,
    Synth,
    Koto,
    Oud,
    Sitar,
    Erhu,
    Bamboo,
    Panpipe,
    Duduk,
    Kalimba,
    Bonang,
    Kick,
    Snare,
    Hat,
    OpenHat,
    Shaker,
    Rim,
    Clap,
    Ride,
    Tom,
    Brush,
    Taiko,
    Tabla,
    FrameDrum,
    Lute,
    Lyre,
    Shamisen,
    Kora,
    Harpsichord,
    Santur,
    Gamba,
    Ney,
    Sho,
    Ocarina,
    Udu,
    Darbuka,
    VoxSolo,
    VoxAir,
    VoxMachine,
    Orchestra,
    Struck,
    Electric,
    Keyboard,
    Percussion
};
struct Instrument {
    const char* name;
    Kind kind;
    const char* family;
    int program;    // GM, zero based
    int key;        // -1 for pitched instruments
    double release; // seconds after note-off
    double trim;    // fixed timbral balance
    const char* label = "";
    size_t variant = 0;
    bool drum() const { return key != -1; }
};
struct Pattern {
    const char* name;
    const char* type;
    const char* description;
};
const std::vector<Instrument>& instruments();
const std::vector<Pattern>& patterns();
Json catalog();

enum class Art { Normal, Short, Accent, Mute, Tenuto };
struct Note {
    double at, duration, velocity;
    int midi;
    Art art;
    std::shared_ptr<const Expression> expression{};
    double gate() const { return duration * (art == Art::Short ? .47 : art == Art::Mute ? .63 : 1.); }
};
struct Part {
    std::string id;
    const Instrument* sound;
    double gain_db, pan, room, delay, tone, width;
    std::shared_ptr<const Patch> patch;
    Automation automation;
    std::vector<Insert> inserts;
    std::vector<Note> notes;
    uint32_t seed;
    int program = 0;
};
struct Score {
    std::string title;
    int rate = 48000;
    double bpm = 120, beats = 0, tail = 0;
    uint32_t seed = 1;
    bool loop = false;
    std::string performance = "classic";
    double a4 = 440;
    Tuning tuning{};
    int voices = 0;
    std::vector<Part> parts;
    bool acoustic() const { return performance == "acoustic" || performance == "expressive"; }
    double spb() const { return 60. / bpm; }
    Conductor clock;
    double period(double beat) const { return clock.tempo.empty() ? spb() : clock.period_at(beat); }
    double seconds(double beat) const { return clock.tempo.empty() ? beat * spb() : clock.seconds(beat); }
    int frame(double beat) const { return int(std::llround(seconds(beat) * rate)); }
    int frames() const { return int(std::llround((seconds(beats) + tail) * rate)); }
    int events() const;
    Obj summary() const;
    Json expanded() const;
};

// No standard-library random distributions. Independent streams keep one
// part's performance stable when unrelated tracks are inserted or reordered.
inline uint32_t mix32(uint32_t n) {
    n ^= n >> 16;
    n *= 0x7feb352du;
    n ^= n >> 15;
    n *= 0x846ca68bu;
    return n ^ (n >> 16);
}
struct Rng {
    uint32_t state;
    double bipolar() { return double(mix32(state += 0x9e3779b9u)) * (1. / 2147483648.) - 1.; }
};
inline int gate_frames(const Score& s, const Note& n) {
    return std::max(1, s.frame(n.at + n.gate()) - s.frame(n.at));
}
inline int tail_frames(const Score& s, const Part& p, const Note& n) {
    double release = p.patch ? p.patch->amp.release : p.sound->release;
    return std::max(int(.004 * s.rate), int(release * (n.art == Art::Mute ? .34 : 1.) * s.rate));
}
std::string performance_mode(const std::string& name);
Score compile(const Json& input);
} // namespace lac

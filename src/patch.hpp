#pragma once
#include "json.hpp"
#include <array>
#include <memory>
#include <string_view>

namespace lac {
enum class Wave {
    Sine,
    Triangle,
    Saw,
    Pulse,
    Bell,
    Reed,
    Hollow,
    Formant,
    Drawbar,
    Arc,
    Chime,
    Nasal,
    Fifth,
    Spike,
    Comb,
    Octaves,
    Count
};
enum class Mode { Low12, Low24, Band, High, Notch, Vowel };
enum class Shape { Sine, Triangle, Saw, Square, Random };
enum class Source { Lfo1, Lfo2, Env, Amp, Velocity, Key, Random, Macro1, Macro2 };
enum class Dest { Pitch, Cutoff, Resonance, Pulse, Level, Pan, Fm, Detune, Morph, Ring, Count };
struct Oscillator {
    Wave wave, wave_to;
    double level, semi, cents, pulse, pan, phase;
};
struct Adsr {
    double attack, decay, sustain, release;
};
struct Filter {
    Mode mode;
    double cutoff, resonance, env, key, velocity;
};
struct Lfo {
    Shape shape;
    double hz, beats, delay, phase;
};
struct Route {
    Source from;
    Dest to;
    double amount;
};
struct Patch {
    std::vector<Oscillator> osc;
    Adsr amp, env;
    Filter filter;
    Lfo lfo[2];
    std::vector<Route> routes;
    int unison;
    double detune, spread, fm, morph, ring, noise, drive, chorus, glide_ms, macro1, macro2;
    Json data;
};

enum class Control { Gain, Pan, Room, Delay, Cutoff, Resonance, Macro1, Macro2, Count };
struct Point {
    double at, value;
};
using Automation = std::array<std::vector<Point>, size_t(Control::Count)>;
const std::map<std::string, Json>& presets();
Patch read_patch(const Json& value, const std::string& path);
Json patch_catalog();
Automation read_automation(const Json& value, const std::string& path, bool synth, double beats,
                           bool loop);
Obj automation_json(const Automation& curves);
} // namespace lac

#pragma once
#include "fields.hpp"
#include "music.hpp"
#include "sounds.hpp"
#include "styles.hpp"

namespace lac::writer {
struct Section {
    std::string name;
    int first, bars, root, family, visit;
    double energy = -1.; // negative requests the section default
};

// Temperature changes the odds of increasingly adventurous musical choices.
// At 0.4 the pre-temperature generator's original distribution is preserved.
struct Temperature {
    static constexpr double standard = .4;
    double value = standard;
    double rate(double probability) const;
    int pick(Rng& rng, std::initializer_list<int> ranks) const;
    int ordered(Rng& rng, int count) const;
};

struct Brief {
    Fields fields;
    Style style;
    Sound lead;
    int root, bars;
    double bpm, density, swing;
    uint32_t seed;
    bool loop = false;
    Palette palette;
    std::vector<int> motif;
    std::vector<std::string> progression;
    std::string form, title, scale;
    bool classic = false, previous = false;
    bool modern() const { return !classic && !previous; }
    std::map<std::string, std::vector<int>> grid;
    std::string method = "sectional";
    std::string performance = "classic";
    bool drone = false;
    std::string ending = "resolve";
    int band = 0;
    uint32_t melody_seed, harmony_seed, rhythm_seed, arrangement_seed;
    double temperature = Temperature::standard;
    Temperature melody_heat, harmony_heat, rhythm_heat, arrangement_heat;
    std::string arrangement;
    double variation, complexity;
    std::vector<Section> sections;
    double beats() const { return bars * style.bar; }

    explicit Brief(const Json& input);
    std::string classic_chord(int bar) const;
};

// One stream per decision. Adding a drum or an ornament must never re-roll
// harmony. The mix function and the inputs are fixed across platforms.
inline Rng stream(uint32_t seed, uint32_t channel, int index) {
    return Rng{mix32(mix32(seed ^ channel) + uint32_t(index))};
}
inline double unit_random(Rng& rng) {
    return .5 * (rng.bipolar() + 1.);
}

std::string spell(int pc);
int degree_pitch(const Brief& b, int degree, int root);
void plan(Brief& b);
void choose_band(Brief& b);
std::vector<int> subject_shape(const Brief& b, int family);
std::vector<int> pulse_grid(const Brief& b, int family, bool answer);
std::vector<int> closing_grid(const Brief& b);
Arr groove(const Brief& b, int lane);
void texture(const Brief& b, int bar, double energy, std::string& chords, std::string& bass);
Arr roles();
Arr arrangements();
Obj track(const Sound& s, const char* id, double gain, double pan, double room);
void write_dialogue(const Brief& b, const Changes& changes, Arr& parts, Obj& info);
void orchestrate(const Brief& b, const Changes& changes, Arr& parts, Obj& info);
Arr idiomatic_harmony(const Brief& b);
Arr harmony(const Brief& b);
Arr develop(const Brief& b, const Changes& changes);
} // namespace lac::writer

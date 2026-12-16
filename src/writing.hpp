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

struct Brief {
    Fields fields;
    const Style style;
    const Sound lead;
    int root, bars;
    double bpm, density, swing;
    uint32_t seed;
    bool loop = false;
    Palette palette;
    std::vector<int> motif;
    std::vector<std::string> progression;
    std::string form, title, scale;
    bool classic = false;
    std::string arrangement;
    double variation, complexity;
    std::vector<Section> sections;
    double beats() const { return bars * style.bar; }

    explicit Brief(const Json& input);
    std::string classic_chord(int bar) const;
};

// One stream per decision. Adding a drum or an ornament must never re-roll
// harmony. The mix function and the inputs are fixed across platforms.
inline Rng stream(const Brief& b, uint32_t channel, int index) {
    return Rng{mix32(mix32(b.seed ^ channel) + uint32_t(index))};
}
inline double unit_random(Rng& rng) {
    return .5 * (rng.bipolar() + 1.);
}

std::string spell(int pc);
int degree_pitch(const Brief& b, int degree, int root);
void plan(Brief& b);
Arr roles();
Arr arrangements();
Obj track(const Sound& s, const char* id, double gain, double pan, double room);
void orchestrate(const Brief& b, const Changes& changes, Arr& parts, Obj& info);
Arr harmony(const Brief& b);
Arr develop(const Brief& b, const Changes& changes);
} // namespace lac::writer

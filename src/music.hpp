#pragma once
#include "score.hpp"

namespace lac {
struct Chord {
    double at;
    int root, bass;
    std::vector<int> intervals;
};

constexpr size_t event_limit = 32768;
using Changes = std::vector<Chord>;
int pitch_class(const std::string& name, const std::string& path);
int pitch(const Json& j, const std::string& path, bool drum);
Chord chord(double at, const std::string& name, const std::string& path);
std::vector<Note> generate(const Changes& changes, const Pattern& pattern, int octave, double start,
                           double end, const std::string& path);
} // namespace lac

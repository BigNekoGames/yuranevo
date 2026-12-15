#pragma once
#include "json.hpp"

namespace lac {
enum class Effect {
    Highpass,
    Lowpass,
    Peak,
    Compressor,
    Drive,
    Crush,
    Tremolo,
    Pan,
    Phaser,
    Flanger,
    Chorus,
    Rotary
};
struct Insert {
    Effect type;
    Obj settings;
    double get(const char* key) const { return *settings.at(key).as<double>(); }
};
std::vector<Insert> read_inserts(const Json& value, const std::string& path);
Obj insert_catalog();
} // namespace lac

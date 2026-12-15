#pragma once
#include "score.hpp"

namespace lac {
struct Sound {
    std::string id, label, family;
    bool drum, patch;
    int address;
    Obj fields() const;
};
const std::vector<Sound>& sounds();
const Sound& find_sound(const std::string& id, const std::string& path);
const Sound* midi_sound(bool drum, int address);
Obj search_sounds(const std::string& word);
Json audition(const std::string& id);
} // namespace lac

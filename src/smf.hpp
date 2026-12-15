#pragma once
#include "json.hpp"
#include <cstdint>

namespace lac::smf {
struct Message {
    // Channel messages keep their full status. Tempo is a synthetic 0x51.
    uint64_t tick;
    int status, key, value;
};
struct Song {
    int format, division;
    uint64_t end = 0;
    std::vector<Message> messages;
};
Song decode(const std::string& bytes);
Json import_score(const std::string& bytes, Obj& report);
} // namespace lac::smf

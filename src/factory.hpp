#pragma once
#include "json.hpp"

namespace lac {
struct PatchLabel {
    std::string label, family;
    int program;
};
const std::map<std::string, PatchLabel>& patch_labels();
void add_designs(Obj& bank);
} // namespace lac

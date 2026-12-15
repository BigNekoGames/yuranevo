#pragma once
#include "score.hpp"

namespace lac {
struct Timing {
    std::string seconds, frames, fps;
    Obj fit(Json& input) const;
};
} // namespace lac

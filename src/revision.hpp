#pragma once
#include "fields.hpp"
#include "music.hpp"

namespace lac {
Json revise(const Json& request, Obj& info);
Obj diagnose(const Json& score);
Obj search(const Json& request);

namespace edit {
struct Range {
    int first, last; // one-based inclusive bars
    double start, end;
    bool contains(double t) const { return start <= t && t < end; }
};
Range select(const Fields& f, const std::vector<Bar>& bars, const std::string& field = "bars");
size_t find(const Score& score, const std::string& id, const std::string& path);
size_t melody(const Score& score, const Fields& f, const std::string& field);
Arr harmonize(const Part& lead, const std::vector<Bar>& bars, const Range& span,
              const Fields& f, const Arr& previous);
const Chord& sounding(const Changes& changes, double beat);
Arr regenerate(const Part& part, const Changes& changes, const std::vector<Bar>& bars,
               const Range& range, uint32_t seed, double density, const std::string& role, double swing = 0);
} // namespace edit
} // namespace lac

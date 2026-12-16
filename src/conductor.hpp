#pragma once
#include "json.hpp"

namespace lac {
// The internal unit remains the quarter note, including compound meters.
struct TempoPoint {
    double beat, period, elapsed;
    bool step;
};
struct Signature {
    double beat;
    int numerator, denominator;
    double length() const { return 4. * numerator / denominator; }
};
struct Bar {
    double start, end;
};

struct Conductor {
    std::vector<TempoPoint> tempo;
    std::vector<Signature> meter;

    void read(const Obj& score, double bpm, double beats);
    double seconds(double beat) const;
    double beat_at(double seconds) const;
    double period_at(double beat) const;
    std::vector<Bar> bars(double beats) const;
    void write(Obj& out) const;
};
} // namespace lac

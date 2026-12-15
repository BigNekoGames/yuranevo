#pragma once
#include "patch.hpp"

namespace lac {
struct Instrument;

// Times in this file are measured over the played gate of ONE note.
// A repeated phrase shares the immutable curves, but no oscillator state.
using Curve = std::vector<Point>;
struct Vibrato {
    double cents = 0, hz = 5.5, delay = .2;
};
enum class Phone { A, E, I, O, U, M, N, S, Sh, F, H, Count };
struct PhonePoint {
    double at;
    Phone value;
};
struct Expression {
    Curve bend, pressure, breath;
    std::vector<PhonePoint> phones;
    Vibrato vibrato;
    bool custom_vibrato = false;
    bool pitch_motion() const { return !bend.empty() || custom_vibrato; }
    double max_pitch_ratio() const;
    double pitch_cents(double position, double seconds) const;
    Json data() const;
};

double curve_value(const Curve& c, double position, double fallback);
std::shared_ptr<const Expression> read_expression(const Json& data, const std::string& path,
                                                  const Instrument& sound);
Arr expression_keys(const Instrument& sound);
Obj expression_catalog();
const Obj& gestures();

using Tuning = std::array<double, 12>;
Tuning temperament(const std::string& system, const std::string& root);
Obj tuning_catalog();
Arr tuning_json(const Tuning& table);
} // namespace lac

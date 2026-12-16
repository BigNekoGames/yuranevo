#include "score.hpp"
#include "music.hpp"

namespace lac {
Tuning temperament(const std::string& system, const std::string& root) {
    int tonic = pitch_class(root, "/temperament/root");
    Tuning offsets{};
    if (system == "equal")
        return offsets;
    // Fixed, intentionally approximate maps. Unused degrees keep their
    // 12-TET spacing before the common A4 reference is subtracted.
    if (system == "rast") {
        offsets[(tonic + 4) % 12] = offsets[(tonic + 11) % 12] = -50.;
    } else if (system == "bayati") {
        offsets[(tonic + 2) % 12] = -50.;
    } else if (system == "slendro") {
        // Five equal steps at 0, 240, 480, 720 and 960 cents.
        offsets[(tonic + 2) % 12] = 40.;
        offsets[(tonic + 5) % 12] = -20.;
        offsets[(tonic + 7) % 12] = 20.;
        offsets[(tonic + 10) % 12] = -40.;
    } else if (system == "just") {
        // One fixed 5-limit map. The chosen ratios do not follow chord changes.
        constexpr double ratio[] = {1.,        16. / 15., 9. / 8., 6. / 5., 5. / 4., 4. / 3.,
                                    45. / 32., 3. / 2.,   8. / 5., 5. / 3., 9. / 5., 15. / 8.};
        for (int i = 0; i < 12; ++i)
            offsets[(tonic + i) % 12] = 1200. * std::log2(ratio[i]) - 100. * i;
    } else {
        if (system != "pythagorean" && system != "quarter_comma")
            throw Error("temperament", "/temperament/system", "See catalog.temperament.systems");
        const double fifth = system == "pythagorean" ? 1.5 : std::pow(5., .25);
        double error = 1200. * std::log2(fifth) - 700.;
        // The cycle is cut between the eighth ascending fifth and fourth
        // descending fifth. Each of these twelve steps fills one pitch class.
        for (int step = -3; step <= 8; ++step)
            offsets[(tonic + 7 * step + 36) % 12] = step * error;
    }
    const double anchor = offsets[9];
    for (double& value : offsets)
        value -= anchor;
    return offsets;
}
Arr tuning_json(const Tuning& table) {
    Arr offsets;
    for (double cents : table)
        offsets.emplace_back(cents);
    return offsets;
}
Obj tuning_catalog() {
    return {{"systems", Arr{"equal", "just", "pythagorean", "quarter_comma", "rast", "bayati", "slendro"}},
            {"anchor", "A4"},
            {"default_root", "C"},
            {"order", "C..B"},
            {"example", Obj{{"system", "quarter_comma"}, {"root", "D"}}}};
}
} // namespace lac

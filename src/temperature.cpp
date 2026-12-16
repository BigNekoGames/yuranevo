#include "writing.hpp"

namespace lac::writer {
// Rank 0 is the idiomatic choice. Larger ranks mark bigger departures.
// Reweight a finite set of legal alternatives, without inventing new notes.
// A rank-r option gets its original weight times (temperature / 0.4)^r.
// At zero, ties between rank-zero options still use the original seed.
double Temperature::rate(double probability) const {
    // Binary choice between the base gesture and a rank-two ornament.
    if (value == standard || probability <= 0. || probability >= 1.)
        return probability;
    double ratio = value / standard;
    double weighted = probability * ratio * ratio;
    return weighted / (1. - probability + weighted);
}

namespace {
template <class Rank>
int sample(Rng& rng, double temperature, int count, Rank rank) {
    // Use exactly one draw even when the result is certain. This keeps
    // later decisions on the same stream aligned across temperatures.
    double draw = unit_random(rng);
    if (temperature == Temperature::standard)
        return int(draw * count);
    double ratio = temperature / Temperature::standard;
    auto weight = [&](int i) {
        double w = 1.;
        for (int r = rank(i); r > 0; --r)
            w *= ratio;
        return w;
    };
    double sum = 0.;
    for (int i = 0; i < count; ++i)
        sum += weight(i);
    double point = draw * sum;
    for (int i = 0; i < count; ++i) {
        point -= weight(i);
        if (point < 0.)
            return i;
    }
    return count - 1;
}
} // namespace

int Temperature::pick(Rng& rng, std::initializer_list<int> ranks) const {
    return sample(rng, value, int(ranks.size()), [&](int i) { return ranks.begin()[i]; });
}

int Temperature::ordered(Rng& rng, int count) const {
    // Cap rank so one pattern cannot dominate larger drum libraries.
    return sample(rng, value, count, [](int i) { return std::min(i, 2); });
}
} // namespace lac::writer

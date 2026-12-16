#include "resonance.hpp"

namespace lac {
namespace {
// Two different ways to excite a group of wire strings. The harpsichord
// jack plucks close to the bridge and the damper returns at key-up. The
// hammered strings ring on, with slightly different decay times per course.
class Courses final : public Voice {
    Modes body;
    Air edge;
    const bool hammer;
    double strike, loss;

    void pluck(bool acoustic) {
        double pick = .072 + .007 * rng.bipolar();
        for (int h = 1; h <= 36; ++h) {
            double stretched = h * std::sqrt(1. + .000036 * (h * h - 1));
            double at_pick = sin_cycles(.5 * pick * h) / sin_cycles(.5 * pick);
            double weight = at_pick * std::pow(double(h), -1.12) * std::exp(-h * (.068 - .055 * tone));
            // Shorter strings lose high orders faster. The jack on a
            // long bass string excites many more audible partials.
            if (acoustic) {
                double contact = std::pow(double(h), .42 * unit((385. - freq) / 310.));
                weight *= contact * std::exp(-(h - 1) * freq / 5200.);
            }
            double angle = .008 * rng.bipolar();
            double decay = 1.19 / (1. + .017 * h * h);
            body.add(freq * stretched, .68 * weight, decay, angle, -.27);
            body.add(freq * stretched * 1.00176, .34 * weight, decay * 1.17, angle + .028, .38);
            if (h <= 12)
                body.add(freq * stretched * 1.999, .19 * weight, decay * .76, .39, .12);
        }
        if (acoustic) {
            // Brief bridge noise and soundboard modes survive the jack
            // attack. Keep the noise short to avoid hiss during sustain.
            strike *= 2.35;
            loss = exp_decay(.017, rate);
            body.add(103, .29, .09, .14);
            body.add(246, .21, .075, .33);
            body.add(419, .19, .053, .41);
        }
        body.add(126, .12, .045, .16);
        body.add(311, .09, .024, .3);
        edge.tune(3560 + 800 * tone, 1.08, rate);
    }
    void hammer_strings() {
        // Small alternating offsets prevent an artificially periodic chorus.
        for (int k = -1; k <= 1; ++k) {
            double ratio = 1. + k * .0027 + .00036 * rng.bipolar();
            double pan = k * .52;
            for (int h = 1; h <= 23; ++h) {
                double f = freq * ratio * h * std::sqrt(1. + .000147 * (h * h - 1));
                double strength = std::abs(sin_cycles(h * .104)) + .083;
                strength *= std::pow(double(h), -.93 + .27 * tone);
                double sustain = (1.66 + .19 * rng.bipolar()) / (1. + .079 * h * h);
                body.add(f, .57 * strength, sustain, .048 * rng.bipolar(), pan);
            }
        }
        // Quiet sympathetic metal and the short soundboard knock.
        for (double ratio : {1.501, 2.007, 2.991, 4.016, 6.018, 8.065})
            body.add(freq * ratio, .073, 1.32, rng.bipolar(), rng.bipolar() * .7);
        body.add(281, .15, .031, .06);
        body.add(586, .094, .063, .27);
        edge.tune(2410 + 2100 * tone, 1.25, rate);
    }

  public:
    explicit Courses(const Trigger& t)
        : Voice(t), body(rate), hammer(t.part.sound->kind == Kind::Santur), strike(hammer ? .31 : .47),
          loss(exp_decay(hammer ? .013 : .006, rate)) {
        if (hammer)
            hammer_strings();
        else
            pluck(t.score.performance == "acoustic");
        if (moving_pitch())
            body.reserve_pitch(gesture->max_pitch_ratio());
    }
    void mix(Frame* out, int count, const Values&) override {
        for (int i = 0; i < count; ++i, ++age) {
            if (moving_pitch() && age % 16 == 0)
                body.bend_pitch(pitch_ratio());
            Frame x = body.next();
            double noise = edge.sample(rng.bipolar());
            double contact = noise * strike;
            strike *= loss;
            if (!hammer && age >= gate && age - gate < rate / 80)
                contact += .041 * noise * smooth((age - gate) / (.0015 * rate)) *
                           smooth(1. - (age - gate) / (.0125 * rate));
            double gain = smooth(age / (rate * (hammer ? .0018 : .0012)));
            if (age >= gate) {
                double u = double(life - 1 - age) / (life - gate);
                gain *= u * u;
            }
            out[i] += Frame{x.l + contact, x.r + contact} * (gain * level * pressure());
        }
    }
};
} // namespace
std::unique_ptr<Voice> course_voice(const Trigger& t) {
    return std::make_unique<Courses>(t);
}
} // namespace lac

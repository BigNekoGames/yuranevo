#include "resonance.hpp"
#include "acoustic.hpp"

namespace lac {
namespace {
// A travelling string. The low-pass junction removes energy on each
// round trip. A first-order all-pass supplies the fraction of a sample
// left after subtracting that junction's low-frequency group delay.
class StringLoop {
    std::vector<double> line;
    size_t head = 0;
    double damp = 0, loss = 0, ap = 0;
    double last = 0, previous_in = 0, previous_out = 0;

  public:
    void excite(int rate, double freq, double position, double brightness, double seconds,
                double damping, Rng& rng) {
        damp = std::clamp(damping, .04, .48);
        double period = rate / freq;
        int size = int(std::floor(period - damp));
        double fraction = period - damp - size;
        ap = (1. - fraction) / (1. + fraction);
        loss = std::exp(-1. / (freq * seconds));
        line.resize(size);
        int count = std::min(52, int(period * .435));
        for (int h = 1; h <= count; ++h) {
            double weight = sin_cycles(h * position * .5) / sin_cycles(position * .5);
            weight *= std::pow(double(h), -1.82 + .54 * brightness) *
                      std::exp(-(h - 1) * (.23 - .208 * brightness));
            double phase = (.025 + .024 * std::min(8, h)) * rng.bipolar() + .25;
            for (int i = 0; i < size; ++i)
                line[i] += weight * sin_cycles(phase + double(i * h) / period);
        }
        // A short, aperiodic pick edge gives way to the periodic string.
        for (double& x : line)
            x += rng.bipolar() * (.044 + .19 * brightness);
        double mean = 0, power = 0;
        for (auto x : line)
            mean += x;
        mean /= size;
        for (auto& x : line) {
            x -= mean;
            power += x * x;
        }
        double scale = .75 / std::sqrt(std::max(1e-8, power / size));
        for (auto& x : line)
            x *= scale;
        previous_in = previous_out = last = line.back();
    }
    double sample() {
        double out = line[head];
        double filtered = out + damp * (last - out);
        last = out;
        double delayed = previous_in + ap * (filtered - previous_out);
        previous_in = filtered;
        previous_out = delayed;
        line[head] = loss * delayed;
        if (++head == line.size())
            head = 0;
        return out;
    }
};

// The string is never retriggered for bends. Advance its simulation clock
// continuously. A fixed low-pass reserves bandwidth for upward excursions,
// then cubic interpolation reads the motion between two string samples.
class StringClock {
    static constexpr int radius = 10, taps = radius * 2 + 1;
    std::array<double, taps> history{}, fir{};
    std::array<double, 4> x{};
    double position = 0;
    int head = 0;
    bool filter = false;
    double next(StringLoop& string) {
        if (!filter)
            return string.sample();
        history[head] = string.sample();
        if (++head == taps)
            head = 0;
        double value = 0;
        for (int i = 0; i < taps; ++i) {
            value += history[head] * fir[i];
            if (++head == taps)
                head = 0;
        }
        return value;
    }

  public:
    void prepare(StringLoop& string, double max_ratio) {
        filter = max_ratio > 1.01;
        if (filter) {
            double cut = .413 / max_ratio, sum = 0;
            for (int k = -radius; k <= radius; ++k) {
                double sinc = k == 0 ? 2 * cut : std::sin(2 * pi * cut * k) / (pi * k);
                fir[radius + k] = sinc * (.5 + .5 * std::cos(pi * k / radius));
                sum += fir[radius + k];
            }
            for (double& v : fir)
                v /= sum;
            for (int k = 0; k < radius; ++k)
                next(string);
        }
        x[1] = next(string);
        x[0] = x[1];
        x[2] = next(string);
        x[3] = next(string);
    }
    double advance(StringLoop& string, double ratio) {
        double a = x[1] - x[2];
        double b = x[2] - x[0];
        double c = x[3] - x[1];
        double y =
            x[1] + .5 * position * (b + position * ((-6 * a - 2 * b - c) + position * (4 * a + b + c)));
        position += ratio;
        while (position >= 1.) {
            x[0] = x[1];
            x[1] = x[2];
            x[2] = x[3];
            x[3] = next(string);
            position -= 1.;
        }
        return y;
    }
};

struct Pluck {
    double position, brightness, decay, damping, body, click, double_course;
};
Pluck design(Kind k) {
    switch (k) {
    case Kind::Lute:
        return {.152, .79, .63, .34, 246, .25, .0036};
    case Kind::Lyre:
        return {.298, .57, 1.13, .27, 334, .16, 0};
    case Kind::Kora:
        return {.129, .87, 1.36, .21, 168, .32, 0};
    case Kind::Shamisen:
        return {.058, .99, .38, .23, 454, .72, 0};
    case Kind::Harp:
        return {.24, .65, 1.76, .15, 271, .052, 0};
    case Kind::Pizz:
        return {.23, .73, .15, .44, 414, .39, 0};
    case Kind::Upright:
        return {.142, .68, .34, .43, 112, .21, 0};
    case Kind::Koto:
        return {.078, .97, 1.04, .12, 623, .36, 0};
    case Kind::Oud:
        return {.113, .84, .41, .37, 194, .35, .0053};
    case Kind::Sitar:
        return {.071, .97, 1.15, .145, 415, .31, .0026};
    default:
        return {.167, .64, .83, .30, 219, .27, 0};
    }
}

class Plucked final : public Voice {
    Kind kind;
    Pluck p;
    StringLoop a, b;
    std::unique_ptr<StringClock> clock_a, clock_b;
    double ratio = 1, step = 0;
    double buzz = 0;
    Air attack;
    Modes body;
    double dust = 1, fade, click_decay, initial = 1, initial_decay;
    double ringing = 0;
    FilterState cavity[3]{};
    Coeff shape[3]{};
    bool doubled;
    AcousticBody board;
    bool acoustic = false;

  public:
    explicit Plucked(const Trigger& t)
        : Voice(t), kind(t.part.sound->kind), p(design(kind)), body(rate),
          fade(kind == Kind::Upright ? .006 : .0018), click_decay(exp_decay(.012, rate)),
          doubled(p.double_course != 0) {
        acoustic = t.score.acoustic();
        if (acoustic)
            board.start(rate, p.body * 1.47, p.body * 5.31, .017, (.09 + .24 * tone) * velocity);
        initial_decay = exp_decay(kind == Kind::Upright ? .071 : .046, rate);
        shape[0] = Coeff::make(p.body, .28, rate);
        shape[1] = Coeff::make(p.body * 1.82, .34, rate);
        shape[2] = Coeff::make(p.body * 3.67, .45, rate);
        double bright = unit(p.brightness + (tone - .5) * .93);
        double decay = p.decay * std::pow(260. / freq, .28) * (t.note.art == Art::Mute ? .37 : 1.);
        double position = p.position * (1. + .03 * rng.bipolar());
        double damping = p.damping + (.5 - tone) * .21;
        if (acoustic && kind == Kind::Nylon) {
            // A forceful stroke closer to the bridge excites more high
            // partials, particularly on the longer wound strings.
            double force = smooth((velocity - .42) / .49);
            position *= 1.07 - .48 * force;
            bright = unit(bright + .23 * force);
            damping -= .08 * force;
            p.click *= .81 + 1.14 * force;
        }
        if (t.stroke.active) {
            position *= 1. - 1.14 * t.stroke.tone;
            damping += .055 * t.stroke.repeat;
            p.click *= 1. + 1.71 * t.stroke.tone;
            if (kind == Kind::Nylon)
                p.click *= .47 + 1.30 * smooth((velocity - .43) / .42);
        }
        a.excite(rate, freq, position, bright, decay, damping, rng);
        if (doubled)
            b.excite(rate, freq * (1. + p.double_course), position * 1.15, bright, decay, damping, rng);
        attack.tune((kind == Kind::Upright ? 650 : 1360) + tone * 2680, 1.16, rate);
        for (int n = 2; n <= 17; ++n) {
            double weight = bright * (.43 + .22 * rng.bipolar()) / std::sqrt(double(n));
            double partial = n * freq * (1. + .00013 * n * n + .0013 * rng.bipolar());
            // A nail leaving the nylon string briefly excites the bridge.
            // Let these modes die away independently of the string loop.
            if (t.stroke.active && kind == Kind::Nylon) {
                double nail = smooth((velocity - .43) / .42);
                weight *= 1. + (1.68 * nail - .55) * smooth((partial - 1000.) / 1300.);
            }
            body.add(partial, weight, (.088 + .026 * rng.bipolar()) / (1. + .024 * n * n),
                     rng.bipolar());
        }
        body.add(p.body, .17, .037, .12);
        body.add(p.body * 1.64, .061, .031, .36);
        body.add(freq, kind == Kind::Upright ? .12 : .14, decay, .23);
        if (kind == Kind::Upright) {
            body.add(freq * 2.001, .34, .18, .137);
            body.add(freq * 3.004, .29, .095, .341);
            body.add(freq * 5.011, .16, .075, .087);
            body.add(526, .103, .051, .13);
        }
        if (kind == Kind::Koto || kind == Kind::Sitar) {
            body.add(freq * 2.003, .19, decay * .46, .31, -.26);
            body.add(freq * 3.01, .14, decay * .79, .27, .35);
            body.add(freq * 4.012, .09, decay * .71, .06, -.31);
        }
        if (kind == Kind::Kora) {
            body.add(152, .22, .092, .17);
            body.add(318, .16, .059, .42);
            body.add(733, .12, .047, .31);
            body.add(1450, .093, .019, .17);
            body.add(freq * 1.498, .098, .72, .04, .35);
            body.add(freq * 4.009, .142, .19, .2, .47);
            body.add(freq * 2.006, .24, .31, .21, -.23);
            body.add(freq * 3.001, .18, .24, .13, .19);
        } else if (kind == Kind::Lyre) {
            body.add(freq * 1.5, .041, .72, .02, .37);
            body.add(freq * 2.0011, .106, .62, .18, -.31);
            body.add(freq * 4.0042, .037, .36, .11);
        } else if (kind == Kind::Lute) {
            body.add(210, .146, .061, .24);
            body.add(451, .12, .051, .37);
            body.add(freq * 1.999, .23, .36, .23, -.32);
            body.add(freq * 2.005, .175, .34, .27, .33);
        } else if (kind == Kind::Shamisen) {
            body.add(322, .31, .054, .17);
            body.add(711, .22, .032, .09);
            body.add(1423, .24, .029, .32);
            body.add(2037, .26, .017, .24);
            body.add(3330, .115, .019, .43);
            body.add(freq * 2.003, .39, .145, .18);
            body.add(freq * 4.013, .19, .138, .31);
            body.add(freq * 6.009, .14, .086, .27);
            attack.tune(2480 + tone * 1480, 1.0, rate);
            p.click = 1.37;
            fade = .0008;
        }
        if (kind == Kind::Sitar)
            for (int i : {2, 3, 4, 6, 8})
                body.add(freq * i * .999, .048, 1.65, .11 * i, .56 * rng.bipolar());
        if (acoustic) {
            // Two transverse polarisations exchange energy. Their beating
            // gradually reveals the lower partials after the pick leaves.
            double split = kind == Kind::Koto ? .0028 : kind == Kind::Harp ? .0012 : .0037;
            for (int h = 1; h <= 9; ++h) {
                double amplitude = (.19 + .18 * bright) / std::pow(double(h), .89);
                body.add(freq * h * (1. - split + .000064 * h * h), amplitude,
                         decay * 1.21 / std::sqrt(double(h)), .18 + .07 * rng.bipolar(), .31);
            }
            if (kind == Kind::Koto || kind == Kind::Harp || kind == Kind::Kora)
                for (double multiple : {1.497, 2.007, 3.012})
                    body.add(freq * multiple, .113, .82, .19 * rng.bipolar(), -.53);
        }
        if (moving_pitch()) {
            double limit = gesture->max_pitch_ratio();
            clock_a = std::make_unique<StringClock>();
            clock_a->prepare(a, limit);
            if (doubled) {
                clock_b = std::make_unique<StringClock>();
                clock_b->prepare(b, limit);
            }
            body.reserve_pitch(limit * 1.032);
            ratio = pitch_ratio();
        }
    }
    void mix(Frame* dst, int frames, const Values&) override {
        for (int i = 0; i < frames; ++i, ++age) {
            if (clock_a && age % 16 == 0) {
                double target = std::exp2(gesture->pitch_cents(std::min(1., double(age + 16) / gate),
                                                               double(age + 16) / rate) /
                                          1200.);
                step = (target - ratio) / 16.;
            }
            double x = clock_a ? clock_a->advance(a, ratio) : a.sample();
            double y = clock_b ? clock_b->advance(b, ratio) : doubled ? b.sample() : x;
            double g = smooth(age / (fade * rate));
            if (age >= gate) {
                double r = double(life - 1 - age) / (life - gate);
                g *= r * r * r;
            }
            double transient = attack.sample(rng.bipolar()) * p.click * dust;
            dust *= click_decay;
            if (age % 16 == 0)
                body.bend_pitch(ratio * (1. + initial * (kind == Kind::Koto      ? .021
                                                         : kind == Kind::Upright ? .031
                                                                                 : .008)));
            ratio += step;
            if (kind == Kind::Sitar) {
                // A light, asymmetric bridge contact, with a soft knee.
                x += .27 * (bend(3. * x + .61) - bend(.61));
                y += .24 * (bend(3. * y + .61) - bend(.61));
            }
            if (kind == Kind::Shamisen) {
                // A short asymmetric rattle follows the initial plectrum.
                double contact = bend(3.8 * x + .68) - bend(.68);
                buzz += .41 * (contact - buzz);
                x += y * .095 + .71 * (contact - buzz);
                y = x;
            }
            auto r = body.next();
            double bridge = .5 * (x + y) + transient;
            double resonant = .12 * cavity[0].process(bridge, shape[0], Mode::Band) +
                              .101 * cavity[1].process(bridge, shape[1], Mode::Band) +
                              .088 * cavity[2].process(bridge, shape[2], Mode::Band);
            ringing += .04 * (resonant - ringing);
            double wood = resonant - .33 * ringing;
            double scale = .66 + initial * .27;
            x = scale * x + wood;
            y = scale * y + wood;
            initial *= initial_decay;
            Frame output{.75 * x + .25 * y + transient + r.l, .25 * x + .75 * y + transient + r.r};
            if (acoustic)
                output = board.tick(output, rng.bipolar());
            dst[i] += output * (g * level * pressure());
        }
    }
};
} // namespace
std::unique_ptr<Voice> plucked_voice(const Trigger& t) {
    return std::make_unique<Plucked>(t);
}
} // namespace lac

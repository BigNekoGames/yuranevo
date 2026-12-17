#include "wavetable.hpp"

namespace lac {
namespace {
// Original, stylised vowel and consonant targets. A point is a target sound,
// not text. Each column is smoothly interpolated while the source continues.
struct Mouth {
    double center[4], weight[4];
    double voiced, frication, noise_hz, nasal;
};
constexpr Mouth shapes[] = {
    {{782, 1190, 2610, 3520}, {1., .86, .38, .18}, 1., .016, 1360, 0},     // a
    {{455, 1910, 2640, 3490}, {.86, .87, .47, .16}, 1., .016, 2040, 0},    // e
    {{288, 2240, 3040, 3760}, {.73, .93, .57, .18}, 1., .017, 2700, 0},    // i
    {{510, 863, 2470, 3370}, {.97, .71, .18, .07}, 1., .012, 1110, 0},     // o
    {{335, 713, 2120, 3050}, {.94, .54, .15, .04}, 1., .012, 935, 0},      // u
    {{249, 1060, 2130, 3180}, {.93, .09, .036, .016}, .84, .014, 830, 1.}, // m
    {{288, 1540, 2210, 3240}, {.83, .23, .14, .04}, .83, .018, 1870, .82}, // n
    {{330, 1810, 4750, 7130}, {.06, .16, .46, .72}, 0, .69, 6740, 0},      // s
    {{390, 1490, 2860, 4380}, {.04, .27, .61, .54}, 0, .72, 3490, 0},      // sh
    {{410, 980, 2600, 5130}, {.08, .18, .29, .31}, 0, .53, 4800, 0},       // f
    {{705, 1250, 2310, 3560}, {.72, .54, .26, .15}, 0, .73, 1460, 0},      // h
};
static_assert(sizeof(shapes) / sizeof(*shapes) == size_t(Phone::Count));
Mouth shape_at(const Expression* e, double pos, Phone neutral) {
    auto shape = [](Phone phone) { return shapes[size_t(phone)]; };
    if (!e || e->phones.empty())
        return shape(neutral);
    const auto& path = e->phones;
    if (pos <= path.front().at)
        return shape(path.front().value);
    if (pos >= path.back().at)
        return shape(path.back().value);
    auto right = std::upper_bound(path.begin(), path.end(), pos,
                                  [](double t, const PhonePoint& p) { return t < p.at; });
    const auto& left = *(right - 1);
    double mix = smooth((pos - left.at) / (right->at - left.at));
    auto morph = [mix](double a, double b) { return a + (b - a) * mix; };
    Mouth a = shape(left.value), b = shape(right->value);
    for (int j = 0; j < 4; ++j) {
        a.center[j] = morph(a.center[j], b.center[j]);
        a.weight[j] = morph(a.weight[j], b.weight[j]);
    }
    a.voiced = morph(a.voiced, b.voiced);
    a.frication = morph(a.frication, b.frication);
    a.noise_hz = morph(a.noise_hz, b.noise_hz);
    a.nasal = morph(a.nasal, b.nasal);
    return a;
}

// Smooth narrow phonetic transitions at control rate. This also protects
// against a pair of points so close that only one lies on a control tick.
void approach(Mouth& current, const Mouth& target, double blend) {
    auto move = [blend](double& a, double b) { a += (b - a) * blend; };
    for (int j = 0; j < 4; ++j) {
        move(current.center[j], target.center[j]);
        move(current.weight[j], target.weight[j]);
    }
    move(current.voiced, target.voiced);
    move(current.frication, target.frication);
    move(current.noise_hz, target.noise_hz);
    move(current.nasal, target.nasal);
}

struct Tract {
    Coeff bands[4], noise_band, notch;
    FilterState formant[4], wind, nose;
    double gains[4]{};
    double voiced = 0, noise_gain = 0, nasal = 0;
    void set(const Mouth& target, double scale, double damping, int rate) {
        constexpr double bandwidth[] = {94., 132., 221., 343.};
        for (int j = 0; j < 4; ++j) {
            double center = target.center[j] * scale;
            double k = std::clamp(damping * bandwidth[j] / center, .048, .65);
            bands[j] = Coeff::make(center, k, rate);
            // Bandpass has gain 1/k. Compensate part of it to keep narrow
            // nasal and high vowel resonances from overpowering the source.
            gains[j] = target.weight[j] * std::sqrt(k);
        }
        noise_band = Coeff::make(target.noise_hz * scale, .86, rate);
        notch = Coeff::make(761 * scale, .59, rate);
        voiced = target.voiced;
        noise_gain = target.frication;
        nasal = target.nasal;
    }
    double sample(double source, double noise, double breath) {
        double air = wind.process(noise, noise_band, Mode::Band);
        double voice = voiced * (1. - .57 * breath) * source;
        double excitation = voice + (.21 * noise + .58 * air) * (noise_gain + .51 * breath);
        double stopped = nose.process(excitation, notch, Mode::Notch);
        double in = excitation + nasal * (stopped - excitation);
        double out = 0;
        for (int j = 0; j < 4; ++j)
            out += gains[j] * formant[j].process(in, bands[j], Mode::Band);
        return .103 * voice + 1.35 * out + .23 * air * noise_gain;
    }
};

class Vocal final : public Voice {
    bool airy, machine;
    double phase, second, flutter, attack, increment = 0;
    WaveBank::Lookup source;
    Tract left, right;
    Mouth mouth{};
    double jitter = 0, soft = 0, sub_phase = 0;
    double join = 0, lip = 0, air_motion = 0;
    bool expressive;
    void update() {
        double t = double(age) / rate;
        double pitch = pitch_ratio();
        if (!machine && (!gesture || !gesture->custom_vibrato)) {
            double v = sin_cycles(t * (airy ? 4.7 : 5.33) + flutter + .036 * sin_cycles(.81 * t));
            pitch *= 1. + smooth((t - .067) / .27) * (airy ? .003 : .0068) * v;
        }
        if (!machine && (!gesture || gesture->bend.empty()))
            pitch *= 1. - .019 * (1. - .88 * join) * std::exp(-t * 29.);
        if (!machine) {
            jitter += .037 * (rng.bipolar() - jitter);
            pitch *= 1. + .0065 * jitter + .00058 * sin_cycles(13.27 * t + flutter);
        }
        increment = std::min(.42, freq * pitch / rate);
        source = bank().select(Wave::Saw, .437 / increment);
        auto shape = shape_at(gesture, progress(), machine ? Phone::E : airy ? Phone::U : Phone::A);
        if (expressive) {
            // Let the vowel open after the attack and relax before release.
            // Preserve written consonants, vibrato and pitch curves.
            double onset = (1. - join) * (1. - smooth(t / (airy ? .15 : .071)));
            double off = 1. - smooth((gate - age) / std::min(.085 * rate, .28 * gate));
            double motion = sin_cycles(.83 * t + flutter);
            double opening = (.074 * onset + .044 * off) * shape.voiced;
            shape.center[0] *= 1. - opening;
            shape.weight[2] *= 1. + (.25 * velocity + .1 * motion - .14) * shape.voiced;
            if (machine)
                lip = .074 * onset + .025 * motion;
            else {
                air_motion = (.084 * onset + .053 * off + .017 * motion) * shape.voiced;
                lip = .16 + .13 * velocity - .83 * opening + .031 * motion;
            }
        }
        if (age == 0)
            mouth = shape;
        else
            approach(mouth, shape, 1. - std::exp(-16. / (.0023 * rate)));
        double scale = (machine ? .865 : airy ? 1.143 : 1.0) * (.89 + .22 * tone);
        if (!machine)
            scale *= 1. + .0071 * sin_cycles(t * 2.7 + flutter);
        double damping = machine ? .72 : airy ? 1.61 : 1.;
        left.set(mouth, scale, damping, rate);
        if (airy)
            right.set(mouth, scale * .976, damping, rate);
    }

  public:
    explicit Vocal(const Trigger& t)
        : Voice(t), airy(t.part.sound->kind == Kind::VoxAir),
          machine(t.part.sound->kind == Kind::VoxMachine), phase(0), second(.23),
          flutter(rng.bipolar()), attack(std::min(machine ? .013
                                                  : airy  ? .094
                                                          : .036,
                                                  std::max(.0015, .38 * gate / rate))),
          join(t.stroke.join), expressive(t.stroke.active) {
        if (expressive)
            attack *= 1. - .56 * join - .8 * t.stroke.tone;
    }
    void mix(Frame* out, int count, const Values&) override {
        for (int i = 0; i < count; ++i, ++age) {
            if (age % 16 == 0)
                update();
            double grit = breath() + (airy ? .48 : machine ? 0. : .033);
            if (!machine)
                grit += .153 * (1. - join) * (1. - smooth(age / (rate * .11))) + air_motion;
            double x = source.sample(phase);
            if (expressive && !machine) {
                // Vary closed time by subtracting a delayed band-limited
                // ramp. Interpolate the strength of the second edge.
                double closed = source.sample(fract(phase + .41 - .29 * lip));
                x = (1. - .3 * lip) * x - lip * closed;
            }
            double y = x;
            if (machine) {
                // A narrow pulse and moving duty cycle give a vocoder-like buzz.
                x -= source.sample(fract(phase + .29 + lip + .027 * sin_cycles(.57 * age / rate)));
                sub_phase = fract(sub_phase + .5 * increment);
                // A pitched subharmonic and a metallic sideband remain
                // phase-locked to the same moving fundamental.
                double fm = 1. - smooth((increment - .129) / .061);
                second = fract(second + increment * 1.49);
                x = .69 * x + .37 * sin_cycles(sub_phase) +
                    .28 * fm * sin_cycles(phase) * sin_cycles(second);
            } else if (airy) {
                double extra = source.sample(second);
                x = .73 * y + .32 * extra;
                y = .29 * y + .74 * extra;
                second = fract(second + increment * 1.0068);
            } else {
                soft += std::min(1., 9300. / rate) * (x - soft);
                x = (.74 * x + .39 * soft) * (1. + .039 * sin_cycles(.91 * age / rate + flutter));
            }
            phase = fract(phase + increment);
            double l = left.sample(x, rng.bipolar(), unit(grit));
            double r = airy ? right.sample(y, rng.bipolar(), unit(grit)) : l;
            double g = smooth(age / (attack * rate));
            if (age >= gate) {
                double u = double(life - 1 - age) / (life - gate);
                g *= u * u * u;
            }
            out[i] += Frame{l, r} * (g * level * pressure());
        }
    }
};
} // namespace
std::unique_ptr<Voice> vocal_voice(const Trigger& t) {
    return std::make_unique<Vocal>(t);
}
} // namespace lac

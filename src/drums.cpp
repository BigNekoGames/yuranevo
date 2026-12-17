#include "resonance.hpp"

namespace lac {
namespace {
using K = Kind;
class Drum final : public Voice {
    K kind;
    Modes shell;
    Air wire;
    double pitch_drop = 0, pitch_decay = 1;
    double attack = .001, noise_gain = 0, noise_decay = 0, click = 0, click_decay;
    double highpass = 0, low = 0;
    double start_noise = 0, second = 0;
    void membrane(double f, double sustain, double drop, double sweep) {
        shell.add(f, .99, sustain);
        shell.add(f * 1.58, .24, .49 * sustain, .22);
        shell.add(f * 2.13, .21, .35 * sustain, .36);
        shell.add(f * 2.71, .12, .24 * sustain, .19);
        shell.add(f * 3.62, .074, .17 * sustain, .04);
        pitch_drop = drop;
        pitch_decay = exp_decay(sweep, rate);
    }
    void dust(double band, double amount, double tau, double tick = 0, double hp = 0) {
        wire.tune(band, 1.22, rate);
        noise_gain = start_noise = amount;
        noise_decay = exp_decay(tau, rate);
        highpass = hp ? pole(hp, rate) : 0;
        click = tick;
    }
    void metal(bool ride, bool open) {
        double lifetime = ride ? .41 : open ? .154 : .034;
        for (int i = 0; i < 39; ++i) {
            double f = 3700. + i * 264. + rng.bipolar() * 93.;
            double length = lifetime * (1. + .53 * rng.bipolar());
            shell.add(f * (ride ? .74 : .99), (ride ? .062 : .049) * (.8 + .28 * rng.bipolar()), length,
                      rng.bipolar(), .44 * rng.bipolar());
        }
        if (ride) {
            shell.add(1513, .137, .536);
            shell.add(2437, .079, .61);
            shell.add(855, .139, .055);
            shell.add(2896, .22, .034, .13);
            shell.add(3564, .247, .019, .19);
            shell.add(4086, .31, .027);
        }
        dust(9800, ride ? .61 : 1.09, lifetime * .62, .065, ride ? 3100 : 4400);
    }

  public:
    explicit Drum(const Trigger& t)
        : Voice(t), kind(t.part.sound->kind), shell(rate), click_decay(exp_decay(.0031, rate)) {
        bool acoustic = t.score.acoustic();
        double timbre = .88 + .24 * tone;
        if (t.stroke.active)
            click_decay = exp_decay(.0031 * (1. - t.stroke.tone), rate);
        switch (kind) {
        case K::Kick:
            shell.add(49 * timbre, 1.12, .134);
            shell.add(98 * timbre, .22, .047, .19);
            shell.add(174 * timbre, .124, .023);
            pitch_drop = 2.3 + tone;
            pitch_decay = exp_decay(.013, rate);
            attack = .00065;
            dust(2950, .11, .008, .19);
            break;
        case K::Snare:
            membrane((acoustic ? 228 : 187) * timbre, acoustic ? .068 : .054, .55, .009);
            shell.add(323, .26, .089, .06);
            if (acoustic)
                dust(3650, 1.16, .074, .11, 650);
            else
                dust(4710, 1.59, .073, .14, 980);
            break;
        case K::Hat:
        case K::OpenHat:
        case K::Ride:
            metal(kind == K::Ride, kind == K::OpenHat);
            if (acoustic && kind != K::Ride) {
                double ring = kind == K::OpenHat ? .25 : .067;
                shell.add(2740, .13, ring, .36, -.25);
                shell.add(3570, .16, ring * .78, .12, .23);
                noise_decay = exp_decay(ring * .56, rate);
            }
            break;
        case K::Shaker:
            attack = .012;
            if (acoustic) {
                attack = .023;
                dust(6500, 1.36, .079, .03, 1840);
            } else
                dust(10100, 1.67, .037, .05, 3560);
            break;
        case K::Brush:
            attack = .018;
            dust(4420, 1.32, .138, .079, 641);
            shell.add(207, .21, .056);
            break;
        case K::Rim:
            shell.add(504 * timbre, .67, .033);
            shell.add(897 * timbre, .51, .022, .15);
            shell.add(1431, .42, .012, .21);
            shell.add(2267, .29, .017);
            dust(3710, .44, .012, .26);
            break;
        case K::Clap:
            dust(1850, 1.7, .009, 0, 614);
            second = exp_decay(acoustic ? .044 : .078, rate);
            break;
        case K::Tom:
            membrane(117 * timbre, .124, .28, .029);
            dust(1700, .25, .019, .13);
            break;
        case K::Taiko:
            membrane(71 * timbre, .24, .22, .023);
            shell.add(134 * timbre, .4, .19, .15);
            shell.add(295 * timbre, .21, .13, .12, .43);
            shell.add(428 * timbre, .33, .041, .17, -.38);
            dust(1780, .52, .028, .36);
            break;
        case K::Tabla:
            membrane(206 * timbre, .152, -.28, .036);
            shell.add(412 * timbre, .41, .113, .04);
            shell.add(618 * timbre, .35, .09, .27);
            dust(2190, .34, .023, .23);
            break;
        case K::Udu:
            // A low air cavity and a much shorter ceramic tap have different
            // spectra. The attack rises into the open pitch as the hand lifts.
            shell.add(106 * timbre, .98, .164, .02);
            shell.add(201 * timbre, .18, .056, .12);
            shell.add(445, .23, .051, .31, -.14);
            shell.add(657, .18, .041, .06, .29);
            shell.add(1217, .23, .025, .11);
            shell.add(1924, .102, .034, .17);
            shell.add(2803, .066, .015, .12);
            pitch_drop = -.36;
            pitch_decay = exp_decay(.058, rate);
            dust(1325, .84, .026, .12);
            break;
        case K::Darbuka: {
            // Move from a centred stroke to a brighter edge hit with tone.
            const double edge = smooth((tone - .26) / .48);
            membrane((126 + 128 * edge) * timbre, .128, .4, .016);
            shell.add(351 * timbre, .285, .076, .22);
            shell.add(491 * timbre, .14, .037, .17);
            shell.add(612 * timbre, .21 + .19 * edge, .071, .12, .23);
            shell.add(887 * timbre, .11 + .26 * edge, .033, .39, -.22);
            shell.add(1472, .15 + .36 * edge, .022, .06);
            shell.add(2813, .105, .025, .05);
            attack = .00074;
            dust(3190, .93 + .93 * edge, .028, .31 + .15 * edge, 354);
            break;
        }
        case K::FrameDrum:
            membrane((acoustic ? 93 : 144) * timbre, acoustic ? .16 : .087, .24, .021);
            shell.add(327, .29, .107, .28);
            dust(2370, .67, .047, .21, 302);
            break;
        default:
            break;
        }
    }
    void mix(Frame* dst, int frames, const Values&) override {
        for (int i = 0; i < frames; ++i, ++age) {
            if (kind == K::Clap) {
                if (age == int(.011 * rate) || age == int(.023 * rate))
                    noise_gain = start_noise * .82;
                if (age == int(.034 * rate)) {
                    noise_gain = start_noise * .69;
                    noise_decay = second;
                }
            }
            if (std::abs(pitch_drop) > 1e-7) {
                shell.bend_pitch(1. + pitch_drop);
                pitch_drop *= pitch_decay;
            }
            auto x = shell.next();
            double n = rng.bipolar();
            double noise = wire.sample(n);
            low += (noise - low) * highpass;
            double y = (noise - low) * noise_gain + n * click;
            noise_gain *= noise_decay;
            click *= click_decay;
            double g = level * smooth(age / (rate * attack)) * smooth((life - 1 - age) / (.029 * rate));
            if (kind == K::Brush || kind == K::OpenHat || kind == K::Ride)
                g *= 1. - smooth(double(age - gate) / (life - gate));
            dst[i] += Frame{x.l + y, x.r + y} * (g * pressure());
        }
    }
};
} // namespace
std::unique_ptr<Voice> drum_voice(const Trigger& t) {
    return std::make_unique<Drum>(t);
}
} // namespace lac

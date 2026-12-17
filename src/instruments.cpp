#include "resonance.hpp"
#include "library.hpp"
#include "acoustic.hpp"

namespace lac {
std::unique_ptr<Voice> plucked_voice(const Trigger&);
std::unique_ptr<Voice> course_voice(const Trigger&);
namespace {
using K = Kind;
class Melodic final : public Voice {
    K kind;
    Modes body;
    Air air;
    AcousticBody board;
    bool acoustic_piano = false;
    double attack_s = .003, dust = 0, dust_decay = 0, hiss = 0;
    double vibrato = 0, speed = 5, scoop = 0, tremolo = 0, tremolo_speed = 0;
    double phase, gain_motion = 1;
    bool breathing = false;

    void harmonic(double ratio, double amp, double seconds, double offset = 0, double side = 0) {
        body.add(freq * ratio, amp, seconds, offset, side);
    }
    void noise(double amount, double duration, double band, double sustained = 0) {
        air.tune(band, .91, rate);
        dust = amount;
        dust_decay = exp_decay(duration, rate);
        hiss = sustained;
    }

    void piano(bool soft, bool measured, bool expressive) {
        attack_s = soft ? .007 : .0026;
        double touch = unit(tone + (soft ? -.27 : .07));
        double stiffness = .000049 + .000139 * std::pow(freq / 440., 1.62) + .006 / freq;
        double sustain = (soft ? 1.52 : 2.09) / std::pow(.57 + freq / 490., .63);
        const bool detailed = expressive && measured;
        double hardness = smooth((velocity - .43) / .46);
        double treble = smooth((freq - 165.) / 520.);
        // String stiffness stretches the upper modes. The second, slightly
        // detuned course has a slower decay so the colour evolves in the tail.
        for (int h = 1; h <= 28; ++h) {
            double ratio = h * std::sqrt((1. + stiffness * h * h) / (1. + stiffness));
            double hammer = std::abs(sin_cycles(.067 * h)) / .40865;
            double weight = hammer * std::pow(double(h), -1.64 + .43 * touch);
            weight *= std::exp(-(h - 1) * (.24 - .219 * touch));
            // Wound bass strings support long-lived upper partials.
            if (measured) {
                double bass = unit((330. - freq) / 250.);
                weight *= 1. + (.55 + .78 * bass) * smooth((h - 1.) / 3.);
                // Harder hammer contact excites the short-lived upper modes.
                // Keep the fundamental intact even in the top octave.
                if (detailed && h > 1) {
                    double lift = (.78 + 3.34 * hardness) * (1. - treble) + .32 * treble;
                    weight *= 1. + (lift - 1.) * smooth((freq * ratio - 1130.) / 890.);
                }
            }
            double tau = sustain / (1. + .205 * std::pow(double(h), 1.79));
            double start = .017 * rng.bipolar();
            if (measured && h > 1)
                tau *= 1. + .45 * unit((480. - freq) / 360.);
            harmonic(ratio * .99958, weight * .61, tau * .82, start, -.18);
            harmonic(ratio * 1.00081, weight * .39, tau * 1.36, start + .018, .29);
            if (h < (detailed ? 8 : 18))
                harmonic(ratio * 1.003, weight * .38, .039 + .007 * rng.bipolar(), rng.bipolar(),
                         .24 * rng.bipolar());
            if (h < 9)
                harmonic(ratio * 1.00187, weight * .113, tau * .48, start - .026, .14);
        }
        noise(.19 + touch * .29, .012, 1020. + 2400. * touch);
        if (detailed) {
            dust *= .87 + .75 * hardness;
            // Long bass strings still radiate above the first 28 modes.
            // Choose actual stretched partials around the hammer's attack
            // band. Spend five of the freed unison slots on these modes.
            double energy = (.175 + .115 * smooth((freq - 27.) / 36.)) * hardness *
                            (1. - smooth((freq - 92.) / 148.));
            for (double hz : {1750., 1970., 2250., 2610., 3070.}) {
                double target = hz / freq;
                double square = (std::sqrt(1. + 4. * stiffness * target * target * (1. + stiffness))
                                 - 1.) / (2. * stiffness);
                double h = std::round(std::sqrt(square));
                if (energy > 0)
                    harmonic(h * std::sqrt((1. + stiffness * h * h) / (1. + stiffness)),
                             energy * 2000. / hz, .086 * 2000. / hz, rng.bipolar(), .3 * rng.bipolar());
            }
        }
        for (int k = 0; k < (detailed ? 10 : 11); ++k)
            body.add(95. + k * 68. + 21. * rng.bipolar(), .039, .031 + .016 * rng.bipolar(),
                     rng.bipolar(), .3 * rng.bipolar());
        body.add(118, .145, .038, .28);
        body.add(283, .106, .041, .09);
        if (soft)
            body.add(570, .029, .014, .22);
    }

    void mallet() {
        double scale = std::pow(480. / freq, .38);
        double b = .38 + tone;
        switch (kind) {
        case K::Vibes:
            attack_s = .0038;
            harmonic(1, .94, 1.76 * scale);
            harmonic(1.002, .086, 1.43 * scale, .11, .4);
            harmonic(4.008, .276 * b, .235 * scale, .16);
            harmonic(9.93, .111 * b, .15 * scale, .34, .2);
            harmonic(15.32, .043 * b, .05 * scale);
            tremolo = .126;
            tremolo_speed = 4.38;
            noise(.169, .007, 3180);
            break;
        case K::Marimba:
            harmonic(1, 1.11, .32 * scale, .04);
            harmonic(3.982, .29 * b, .102 * scale, .23);
            harmonic(9.89, .137 * b, .053 * scale);
            harmonic(18.66, .077 * b, .021 * scale, .32);
            body.add(390, .14, .022, .13);
            noise(.17, .011, 2100);
            break;
        case K::Kalimba:
            harmonic(1, .96, .72 * scale);
            harmonic(5.94, .28 * b, .18, .27);
            harmonic(11.87, .14 * b, .083, .06);
            harmonic(2.02, .089, .16);
            body.add(337, .16, .052, .17);
            noise(.21, .012, 1580);
            break;
        case K::Bonang:
            harmonic(1, .83, 1.53 * scale);
            harmonic(1.005, .23, 1.24 * scale, .02, .44);
            harmonic(1.54, .36 * b, .64, .17, -.23);
            harmonic(2.23, .41 * b, .59, .02);
            harmonic(2.98, .34 * b, .36, .26, .37);
            harmonic(4.51, .26 * b, .22, .04);
            harmonic(6.37, .11 * b, .17, .26);
            noise(.147, .019, 1250);
            break;
        default:
            harmonic(1, .84, 1.15 * scale);
            harmonic(2.007, .28, .86 * scale, .09, .27);
            harmonic(3.034, .12 * b, .47, .37);
            harmonic(5.19, .19 * b, .27, .18, -.17);
            harmonic(8.23, .092 * b, .19, .42);
            harmonic(12.41, .077 * b, .12);
            noise(.11, .009, 2980);
        }
    }

    void bowed() {
        breathing = true;
        bool ensemble = kind == K::Strings;
        bool erhu = kind == K::Erhu;
        attack_s = ensemble ? .19 : erhu ? .067 : .084;
        vibrato = ensemble ? .0021 : erhu ? .009 : .0052;
        speed = (erhu ? 5.96 : 5.08) + .31 * rng.bipolar();
        scoop = erhu ? -.041 : -.007;
        noise(ensemble ? .043 : .094, .056, erhu ? 2630 : 1890, ensemble ? .013 : .023);
        int players = ensemble ? 5 : 1;
        for (int k = 0; k < players; ++k) {
            double pan = ensemble ? (k - 2) * .345 : 0.;
            double detune = ensemble ? 1. + .00258 * (k - 2) + .00064 * rng.bipolar() : 1.;
            double phi = .3 * rng.bipolar();
            int count = ensemble ? 18 : 35;
            for (int h = 1; h <= count; ++h) {
                double f = h * freq;
                auto peak = [&](double center, double width) {
                    double d = (f - center) / width;
                    return 1. / (1. + d * d);
                };
                double form =
                    .72 + .48 * peak(erhu ? 1030 : 460, 180) + .49 * peak(erhu ? 2760 : 2180, 475);
                double weight = form * std::pow(double(h), erhu ? -.82 : -.98);
                weight *= std::exp(-f / (2100. + 5480. * tone)) * (.92 + .18 * rng.bipolar());
                if (h == 1)
                    weight += .18;
                harmonic(h * detune, weight / std::sqrt(double(players)), 0,
                         phi * h + .054 * rng.bipolar(), pan);
            }
        }
        tremolo = ensemble ? .043 : .079;
        tremolo_speed = speed;
    }

    void gamba() {
        // A softer start than erhu, a low wooden body and a narrow
        // upper resonance. Bow friction persists through the held note.
        breathing = true;
        attack_s = .057;
        vibrato = .00275;
        speed = 4.64 + .31 * rng.bipolar();
        scoop = -.004;
        tremolo = .046;
        tremolo_speed = speed;
        for (int h = 1; h <= 45; ++h) {
            double f = h * freq;
            auto peak = [&](double center, double width) {
                double k = (f - center) / width;
                return 1. / (1. + k * k);
            };
            double weight = .51 + .74 * peak(304, 107) + .42 * peak(596, 182) + 1.41 * peak(1840, 283) +
                            .59 * peak(3150, 580);
            weight *= std::pow(double(h), -.69) * std::exp(-f / (2850. + 3140. * tone));
            harmonic(h, weight + (h == 1 ? .19 : 0.), 0, .04 * rng.bipolar());
            if (h <= 23)
                harmonic(h * (1. + .008 * rng.bipolar()), weight * .47, .052 + .009 * rng.bipolar(),
                         rng.bipolar());
            if (h < 20)
                harmonic(h * 1.00143, .068 * weight, .71, .17 * rng.bipolar(), .24 * rng.bipolar());
        }
        noise(.51, .052, 2560, .113);
        body.add(102, .081, .093, .16);
        body.add(241, .12, .071, .27);
    }

    void pipes() {
        breathing = true;
        if (kind == K::Ney) {
            attack_s = .072;
            scoop = -.055;
            vibrato = .0065;
            speed = 4.26 + .22 * rng.bipolar();
            tremolo = .109;
            tremolo_speed = speed;
            harmonic(1, .9, 0);
            harmonic(2, .38 + .23 * tone, 0, .04);
            harmonic(3, .175, .71, .09);
            harmonic(4, .075 + .065 * tone, 0, .09);
            harmonic(5, .078, .36, .02);
            harmonic(7, .054, .13, .12);
            noise(.43, .113, 1220 + tone * 960, .21);
        } else if (kind == K::Sho) {
            // A slightly detuned pair of free-reed spectra. The steady
            // pitch leaves space for beating within sustained chords.
            attack_s = .156;
            tremolo = .075;
            tremolo_speed = 1.36;
            for (int h = 1; h <= 23; ++h) {
                double f = freq * h;
                double ridge = (f - 2170.) / 730.;
                double weight = (.85 + .63 / (1. + ridge * ridge)) * std::pow(double(h), -.71);
                weight *= std::exp(-f / (3720 + 2910 * tone));
                if (h % 2 == 0)
                    weight *= .64;
                double angle = .1 * rng.bipolar();
                harmonic(h, .77 * weight, 0, angle, -.26);
                harmonic(h * 1.0023, .28 * weight, 0, angle + .19, .39);
            }
            noise(.16, .101, 2500, .027);
        } else {
            // A nearly sinusoidal cavity, with a little upper harmonic at
            // the start and a narrow breath band above the fundamental.
            attack_s = .032;
            scoop = -.017;
            vibrato = .00253;
            speed = 5.15 + .25 * rng.bipolar();
            tremolo = .029;
            tremolo_speed = speed;
            harmonic(1, 1., 0);
            harmonic(2, .054 + .047 * tone, 0, .14);
            harmonic(3, .091, .112, .31);
            harmonic(4, .013, .31, .28);
            noise(.158, .041, 1150 + freq * 1.4, .041);
        }
    }

    void wind() {
        breathing = true;
        bool flute = kind == K::Flute || kind == K::Bamboo || kind == K::Panpipe;
        bool brass = kind == K::Brass;
        bool dark = kind == K::Duduk;
        attack_s = brass ? .036 : dark ? .095 : .052;
        vibrato = dark ? .0061 : brass ? .0029 : .0041;
        speed = 4.91 + .43 * rng.bipolar();
        tremolo = .055;
        tremolo_speed = speed;
        scoop = kind == K::Bamboo ? -.032 : brass ? -.027 : -.012;
        if (flute) {
            harmonic(1, 1, 0);
            harmonic(2, .095 + .18 * tone, 0, .04);
            harmonic(3, kind == K::Bamboo ? .148 : .069, 0, .18);
            harmonic(4, .067 * tone, 0, .41);
            harmonic(5, .039 * tone, .37);
            if (kind == K::Panpipe) {
                attack_s = .027;
                harmonic(1.008, .153, .17, .19);
                noise(.31, .052, 3450, .042);
            } else if (kind == K::Bamboo)
                noise(.38, .086, 1880, .091);
            else
                noise(.116, .049, 3360, .032);
        } else {
            for (int h = 1; h <= 22; ++h) {
                double weight = brass ? std::pow(double(h), -.64)
                                      : (h % 2  ? 1.
                                         : dark ? .57
                                                : .13) /
                                            std::pow(double(h), .79);
                double cutoff = brass  ? 2700. + 3300. * tone
                                : dark ? 1320. + 1520. * tone
                                       : 2210. + 2630. * tone;
                weight *= std::exp(-(h - 1) * freq / cutoff);
                if (h == 2 && brass)
                    weight *= 1.37;
                if (h == 3 && dark)
                    weight *= 1.2;
                harmonic(h, weight, 0, .017 * rng.bipolar());
            }
            noise(.092, .044, brass ? 1780 : 972, dark ? .041 : .013);
        }
    }
    void keys(const Stroke& stroke) {
        switch (kind) {
        case K::Tines:
            harmonic(1, 1, 1.38);
            harmonic(2.001, .205, .74, .021);
            harmonic(3.016, .14 * tone, .28, .14);
            harmonic(5.84, .28 * tone, .16, .24, -.19);
            harmonic(10.28, .095 * tone, .081, .43, .31);
            tremolo = .088;
            tremolo_speed = 3.41;
            noise(.073, .013, 1380);
            break;
        case K::Organ:
            harmonic(1, .83, 0);
            harmonic(2, .52, 0, .12);
            harmonic(3, .38, 0, .19);
            harmonic(4, .24, 0, .21);
            harmonic(6, .21 * tone, 0);
            harmonic(8, .17 * tone, 0);
            harmonic(3, .28, .078, .25);
            vibrato = .0021;
            tremolo = .08;
            tremolo_speed = 5.7;
            noise(.112, .004, 3300);
            break;
        case K::Sub:
            attack_s = .007;
            harmonic(1, 1, 0);
            harmonic(2, .23 + .22 * tone, 0);
            harmonic(3, .19 * tone, .47);
            harmonic(4, .18 * tone, .15);
            scoop = .12;
            if (stroke.active) {
                // A short upper layer helps small speakers reproduce the
                // attack. Keep the sustained bottom octave centred.
                scoop *= (1. - .75 * stroke.repeat) * (.42 + .67 * velocity);
                harmonic(3, .19 * velocity, .087, .08);
                harmonic(5, .14 * velocity * tone, .043, .13);
            }
            break;
        default: {
            bool pad = kind == K::Pad, pulse = kind == K::Pulse;
            attack_s = pad ? .39 : pulse ? .003 : .013;
            if (stroke.active && pad)
                attack_s = std::min(.34, .57 * gate / rate) * (1. - .32 * stroke.repeat);
            double duty = stroke.active ? .32 + .16 * tone - .28 * stroke.tone : .37;
            int count = pad ? 16 : 27;
            for (int h = 1; h <= count; ++h) {
                double a = std::exp(-(h - 1) * freq / (1560 + tone * 4820)) / h;
                if (pulse)
                    harmonic(h, a * std::sin(duty * pi * h), 0);
                else {
                    if (pad)
                        a /= std::sqrt(double(h));
                    harmonic(h * .9971, .48 * a, 0, .15 * h, -.62);
                    harmonic(h, .67 * a, 0, .04 * h);
                    harmonic(h * 1.0041, .46 * a, 0, .31 * h, .61);
                    if (stroke.active && h > 1 && h <= 13) {
                        // A beating upper layer on pads and a short bright
                        // edge on leads, within the mode budget.
                        if (pad)
                            harmonic(h * 1.0012, a * .59, 1.45, .21 + .031 * h, .34);
                        else
                            harmonic(h, a * (.31 + .68 * velocity), .096, .04 * h);
                    }
                }
            }
            if (!pulse) {
                vibrato = pad ? .002 : .0031;
                speed = pad ? .52 : 5.1;
                tremolo = .05;
                tremolo_speed = speed;
            }
        }
        }
    }

  public:
    explicit Melodic(const Trigger& t)
        : Voice(t), kind(t.part.sound->kind), body(rate), phase(rng.bipolar()) {
        switch (kind) {
        case K::Piano:
        case K::Felt:
            piano(kind == K::Felt, t.score.acoustic() && kind == K::Piano, t.stroke.active);
            if (t.score.acoustic()) {
                acoustic_piano = true;
                board.start(rate, 224, 1245, .018, velocity * (kind == K::Felt ? .16 : .34));
                for (int h = 1; h <= 6; ++h) {
                    double ratio = h * (1. + .00019 * h);
                    harmonic(ratio, .14 / h, 2.27 / h, rng.bipolar(), rng.bipolar() * .4);
                }
            }
            break;
        case K::Vibes:
        case K::Marimba:
        case K::Celesta:
        case K::Kalimba:
        case K::Bonang:
            mallet();
            if (t.score.acoustic()) {
                if (kind == K::Marimba || kind == K::Vibes) {
                    // Bright impact modes decay before the pitched bar.
                    harmonic(3.99, .29 * velocity, .105, .17, -.2);
                    harmonic(9.92, .23 * velocity, .067, .33, .2);
                } else if (kind == K::Kalimba) {
                    harmonic(5.89, .24, .085, .31, -.17);
                    harmonic(11.8, .13 * velocity, .037, .12, .15);
                }
            }
            break;
        case K::Strings:
        case K::Cello:
        case K::Erhu:
            bowed();
            break;
        case K::Gamba:
            gamba();
            break;
        case K::Ney:
        case K::Sho:
        case K::Ocarina:
            pipes();
            break;
        case K::Flute:
        case K::Bamboo:
        case K::Panpipe:
        case K::Brass:
        case K::Clarinet:
        case K::Duduk:
            wind();
            break;
        default:
            keys(t.stroke);
        }
        if (moving_pitch()) {
            if (gesture->custom_vibrato)
                vibrato = 0;
            if (!gesture->bend.empty())
                scoop = 0;
            body.reserve_pitch(gesture->max_pitch_ratio() * (1. + 1.3 * vibrato + std::max(0., scoop)));
        }
        attack_s *= t.note.art == Art::Accent ? .68 : t.note.art == Art::Tenuto ? 1.23 : 1.;
        if (t.stroke.active) {
            // Hammer or mallet rebound changes contact time and noise.
            attack_s *= 1. - .93 * t.stroke.tone;
            dust *= 1. + 1.5 * t.stroke.tone;
            if (kind == Kind::Piano || kind == Kind::Felt)
                body.add(3270. + 430. * t.stroke.tone, .047 * velocity, .008, .12);
        }
        attack_s = std::min(attack_s, std::max(.0015, .82 * gate / rate));
    }
    void mix(Frame* dst, int frames, const Values&) override {
        for (int i = 0; i < frames; ++i, ++age) {
            double t = double(age) / rate;
            if (age % 24 == 0) {
                if (vibrato || scoop || moving_pitch()) {
                    double motion = .074 * sin_cycles(.82 * t + phase);
                    double v =
                        vibrato * smooth((t - .061) / .25) * sin_cycles(speed * t + phase + motion);
                    v += vibrato * .24 * sin_cycles(2.3 * t + .71 * phase);
                    double natural = 1. + v + scoop * std::exp(-t * (kind == K::Sub ? 107 : 34));
                    body.bend_pitch(natural * pitch_ratio());
                }
                if (tremolo)
                    gain_motion = 1. - tremolo * .5 + tremolo * sin_cycles(t * tremolo_speed + phase);
            }
            Frame x = body.next();
            if (dust || hiss || (gesture && !gesture->breath.empty())) {
                double air_flow = breath();
                double a = air.sample(rng.bipolar()) * (hiss + dust + .69 * air_flow);
                if (air_flow > 0)
                    x = x * (1. - .33 * air_flow);
                dust *= dust_decay;
                if (dust < 1e-9)
                    dust = 0;
                x.l += a;
                x.r += a;
            }
            if (acoustic_piano)
                x = board.tick(x, rng.bipolar());
            double g = smooth(t / attack_s);
            if (age >= gate) {
                double u = double(life - 1 - age) / (life - gate);
                g *= u * u * u;
            }
            if (kind == K::Gamba) {
                // Low-level friction varies over a bow stroke.
                x = x * (1. + .018 * sin_cycles(10.4 * t + phase) + .014 * sin_cycles(16.9 * t));
            }
            if (breathing) {
                double release = std::min(.135, .31 * gate / rate);
                double breath = 1. - .27 * smooth(1. - (double(gate - age) / rate) / release);
                g *= breath * (1. + .037 * sin_cycles(.93 * t + phase) +
                               .016 * sin_cycles(2.17 * t + phase * .63));
            }
            dst[i] += x * (g * level * gain_motion * pressure());
        }
    }
};
} // namespace

std::unique_ptr<Voice> source_voice(const Trigger& t) {
    auto sound = t.part.sound;
    std::string_view family(sound->family);
    if (t.score.acoustic() && (family == "wind" || family == "bowed"))
        return orchestra_voice(t);
    switch (sound->kind) {
    case K::Orchestra:
        return orchestra_voice(t);
    case K::Struck:
        return struck_voice(t);
    case K::Electric:
        return electric_voice(t);
    case K::Keyboard:
        return keyboard_voice(t);
    case K::Percussion:
        return percussion_voice(t);
    default:
        break;
    }
    if (sound->drum())
        return drum_voice(t);
    if (sound->kind == K::Harpsichord || sound->kind == K::Santur)
        return course_voice(t);
    if (std::string_view(sound->family) == "voice")
        return vocal_voice(t);
    if (sound->kind == K::Synth)
        return synth_voice(t);
    if (std::string_view(sound->family) == "plucked")
        return plucked_voice(t);
    return std::make_unique<Melodic>(t);
}
} // namespace lac

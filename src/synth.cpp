#include "wavetable.hpp"

namespace lac {
namespace {
constexpr int control_period = 16;
constexpr int oversample = 2;

// The release always starts from the instantaneous level at note-off,
// including a note that ends partway through the attack.
double envelope(const Adsr& e, double t, double gate, double release) {
    double a = std::max(.0015, e.attack), x = std::min(t, gate);
    double value;
    if (x < a)
        value = smooth(x / a);
    else {
        double d = 1. - unit((x - a) / std::max(.001, e.decay));
        value = e.sustain + (1. - e.sustain) * d * d * d;
    }
    double r = 1. - unit((t - gate) / std::max(.001, release));
    return value * r * r * r;
}
double modulator(const Lfo& l, double seconds, double spb, uint32_t seed) {
    double cycle = l.phase + seconds * (l.beats > 0 ? 1. / (l.beats * spb) : l.hz);
    double x = fract(cycle);
    double result = 0;
    switch (l.shape) {
    case Shape::Sine:
        result = sin_cycles(x);
        break;
    case Shape::Triangle:
        result = 1. - 4. * std::abs(x - .5);
        break;
    case Shape::Saw:
        result = 2. * x - 1.;
        break;
    case Shape::Square:
        result = x < .5 ? 1. : -1.;
        break;
    case Shape::Random:
        result = double(mix32(seed + uint32_t(cycle))) / 2147483648. - 1.;
        break;
    }
    return result * (l.delay ? smooth(seconds / l.delay) : 1.);
}

struct Layer {
    double phase = 0, step = 0, width = 0, gain = 0;
    Frame pan;
    WaveBank::Lookup table, alternate;
    double sample(double pm, const Oscillator& osc, double morph) {
        double x = fract(phase + pm);
        phase += step;
        if (phase >= 1.)
            phase -= 1.;
        double v = table.sample(x);
        if (osc.wave == Wave::Pulse)
            v -= table.sample(fract(x + width));
        if (osc.wave_to != osc.wave && morph > 0.) {
            double alt = alternate.sample(x);
            if (osc.wave_to == Wave::Pulse)
                alt -= alternate.sample(fract(x + width));
            v += (alt - v) * morph;
        }
        return v;
    }
};

// Three parallel resonances. Macro 1 continuously moves between vowel
// colours. These are designed timbres, not a speaker or a speech model.
struct Formants {
    std::array<Coeff, 3> band{};
    FilterState resonators[2][3]{};
    void update(double morph, double cutoff, double resonance, double rate) {
        constexpr double centers[][3] = {{790, 1190, 2630},
                                         {435, 1910, 2590},
                                         {310, 2180, 3060},
                                         {525, 880, 2450},
                                         {345, 740, 2190}};
        double v = unit(morph) * 4.;
        int j = std::min(3, int(v));
        double scale = std::clamp(cutoff / 1000., .55, 1.95);
        for (int i = 0; i < 3; ++i) {
            double c = centers[j][i] + (centers[j + 1][i] - centers[j][i]) * (v - j);
            band[i] = Coeff::make(c * scale, .23 - .158 * resonance, rate);
        }
    }
    double sample(int side, double x) {
        auto& r = resonators[side];
        return .095 * x + .32 * r[0].process(x, band[0], Mode::Band) +
               .26 * r[1].process(x, band[1], Mode::Band) + .15 * r[2].process(x, band[2], Mode::Band);
    }
};

// Symmetric 17-tap half-band FIR, with zero taps omitted. It smooths
// products of phase modulation, resonance and drive before 2:1 decimation.
struct Decimator {
    Frame ring[32]{};
    int write = 0;
    void push(Frame x) {
        ring[write] = x;
        write = (write + 1) & 31;
    }
    Frame read() const {
        auto at = [&](int d) { return ring[(write + 31 - d) & 31]; };
        return at(8) * .5 + (at(7) + at(9)) * .298858 + (at(5) + at(11)) * (-.057459) +
               (at(3) + at(13)) * .009087 + (at(1) + at(15)) * (-.000486);
    }
};

class Synth final : public Voice {
    const Patch& patch;
    double spb, key, drift, glide, random, drive, saturation, normalization, time_scale;
    uint32_t seed;
    std::array<std::array<Layer, 3>, 7> layers{};
    FilterState filter[2][2]{};
    Formants vowel;
    Decimator fir;
    Coeff coefficient;
    double amp = 0, delta = 0, fm = 0, fm_target = 0, offset = 0;
    Frame pan{1, 1}, pan_target{1, 1};
    double morph = 0, morph_target = 0, ring = 0, ring_target = 0;
    // Use the resolved settings so expanded and named patches play alike.
    double strike = 0., recovery = 0., sweep = 0., bloom = 0.;

    void update(const Values& v) {
        double t = double(age) / rate, end = double(gate) / rate;
        double e = envelope(patch.env, t, end, patch.env.release);
        double a = envelope(patch.amp, t, end, time_scale);
        double src[] = {modulator(patch.lfo[0], t, spb, seed),
                        modulator(patch.lfo[1], t, spb, seed + 19),
                        e,
                        a,
                        velocity,
                        key,
                        random,
                        v.macro1,
                        v.macro2};
        double dst[size_t(Dest::Count)]{};
        for (auto& route : patch.routes)
            dst[size_t(route.to)] += src[size_t(route.from)] * route.amount;
        auto mod = [&](Dest dest) { return dst[size_t(dest)]; };
        double next = double(age + control_period) / rate;
        // Percussive patches open on contact. Slow pads develop after the
        // attack. Both fade back towards the authored automation.
        double transient = 0., width_motion = 0.;
        if (recovery > 0.) {
            transient = strike * std::exp(-t / recovery);
            width_motion = bloom * smooth(t / recovery) * std::exp(-t / (4. * recovery));
        }
        double target =
            envelope(patch.amp, next, end, time_scale) * std::clamp(1. + mod(Dest::Level), 0., 2.);
        delta = (target - amp) / control_period;
        pan_target = balance(std::clamp(mod(Dest::Pan), -1., 1.)) * 1.41421356237;
        fm_target = std::clamp((patch.fm + mod(Dest::Fm)) * (1. + .38 * transient), 0., 6.);
        morph_target = unit(patch.morph + mod(Dest::Morph));
        ring_target = patch.osc.size() > 1 ? unit(patch.ring + mod(Dest::Ring)) : 0.;
        if (age == 0) {
            morph = morph_target;
            ring = ring_target;
        }
        double pitch = mod(Dest::Pitch) + (glide > 0 ? drift * (1. - smooth(t / glide)) : 0.);
        if (moving_pitch())
            pitch += .01 * gesture->pitch_cents(progress(), t);
        double note_hz = freq * std::exp2(std::clamp(pitch, -60., 60.) / 12.);
        double detune = std::clamp(patch.detune + mod(Dest::Detune), 0., 100.);
        if (patch.unison > 1 && recovery > 0.)
            detune = std::min(100., detune * (1. + width_motion - .18 * transient));
        const auto& tables = bank();
        for (int u = 0; u < patch.unison; ++u) {
            double side = patch.unison == 1 ? 0. : 2. * u / (patch.unison - 1) - 1.;
            for (size_t i = 0; i < patch.osc.size(); ++i) {
                auto& layer = layers[u][i];
                auto& osc = patch.osc[i];
                double semis = osc.semi + (osc.cents + side * detune) * .01;
                double f = note_hz * std::exp2(semis / 12.);
                layer.step = std::min(.48, f / (rate * oversample));
                layer.gain = osc.level * (1. - smooth((f / rate - .37) / .105));
                layer.width = std::clamp(osc.pulse + mod(Dest::Pulse) + .088 * transient
                                         + .12 * width_motion, .035, .965);
                double budget = .46 * rate / f;
                if (i == 0 && patch.osc.size() > 1)
                    budget /= (1. + fm_target);
                layer.table = tables.select(osc.wave, budget);
                if (osc.wave_to != osc.wave)
                    layer.alternate = tables.select(osc.wave_to, budget);
            }
        }
        const auto& f = patch.filter;
        double octaves = key * f.key * 2. + (velocity - .7) * f.velocity + (tone - .5) * 1.7 +
                         e * f.env + mod(Dest::Cutoff);
        if (recovery > 0.)
            octaves += sweep * (transient + width_motion);
        double cutoff =
            std::clamp(v.cutoff * std::exp2(std::clamp(octaves, -12., 12.)), 20., rate * .44);
        double resonance = std::clamp(v.resonance + mod(Dest::Resonance), 0., .98);
        if (f.mode == Mode::Vowel)
            vowel.update(v.macro1, cutoff, resonance, rate * oversample);
        double inv_q = 1.58 - (f.mode == Mode::Low24 ? 1.24 : 1.48) * resonance;
        coefficient = Coeff::make(cutoff, inv_q, rate * oversample);
        offset = 1. / (1. + resonance * resonance * (f.mode == Mode::Low24 ? 1.2 : .82));
    }

    double color(double x, int ch) {
        // The bottom tenth fades in both nonlinear stages. At zero the
        // oscillator and linear filter can be used as a clean reference.
        double input = x;
        if (saturation > 0.) {
            double driven = bend(x * drive) / std::sqrt(drive);
            input = driven * saturation + x * (1. - saturation);
        }
        if (patch.filter.mode == Mode::Vowel)
            return vowel.sample(ch, input);
        auto& filters = filter[ch];
        double y = filters[0].process(input, coefficient, patch.filter.mode);
        if (patch.filter.mode == Mode::Low24)
            y = filters[1].process(y, coefficient, Mode::Low12);
        const double linear = y * offset;
        if (saturation == 0.)
            return linear;
        return bend(linear * .66) * 1.52 * saturation + linear * (1. - saturation);
    }

    Frame oscillate() {
        Frame mix{};
        for (int u = 0; u < patch.unison; ++u) {
            double modulator_value = 0;
            // Oscillator 2 modulates oscillator 1 before its mixer fader.
            for (int i = int(patch.osc.size()) - 1; i >= 0; --i) {
                auto& l = layers[u][i];
                double v = l.sample(i == 0 ? modulator_value * fm / (2 * pi) : 0., patch.osc[i], morph);
                // Preserve the original phase-modulation path when ring depth is zero.
                if (i == 1)
                    modulator_value = v;
                if (i == 0 && ring > 0.) {
                    double at_nyquist = 1. - smooth((layers[u][1].step * oversample - .37) / .105);
                    v *= 1. + ring * at_nyquist * (modulator_value - 1.);
                }
                mix += l.pan * (v * l.gain);
            }
        }
        mix = mix * normalization;
        if (patch.noise > 0) {
            double x = rng.bipolar() * patch.noise;
            mix.l += x;
            mix.r += x;
        }
        return {color(mix.l, 0), color(mix.r, 1)};
    }

  public:
    explicit Synth(const Trigger& t)
        : Voice(t), patch(*t.part.patch), spb(t.score.period(t.note.at)), key((t.note.midi - 60.) / 24.),
          drift(t.previous - t.note.midi), glide(.001 * patch.glide_ms), random(rng.bipolar()),
          drive(1. + patch.drive * 4.), saturation(smooth(10. * patch.drive)), normalization(1.),
          time_scale(double(life - gate) / rate), seed(t.seed) {
        if (t.stroke.active) {
            double slow = smooth(patch.amp.attack / .32);
            recovery = .052 + .36 * slow + .08 * unit(patch.env.decay);
            strike = .54 * (velocity - .48) + .71 * t.stroke.edge - .09 * t.stroke.repeat;
            bloom = slow * (.24 + .29 * velocity + t.stroke.tone);
            // Keep vowel centres and sharp peaks stable.
            auto& f = patch.filter;
            sweep = f.mode == Mode::Vowel ? .08 : f.mode == Mode::High ? -.44 :
                    (f.mode == Mode::Band || f.mode == Mode::Notch) ? .22 : .84;
            sweep *= 1. - .65 * f.resonance;
        }
        double power = 0;
        for (auto& osc : patch.osc)
            power += osc.level * osc.level;
        normalization = 1. / std::sqrt(std::max(1., power) * patch.unison);
        for (int u = 0; u < patch.unison; ++u) {
            double side = patch.unison == 1 ? 0. : 2. * u / (patch.unison - 1) - 1.;
            for (size_t i = 0; i < patch.osc.size(); ++i) {
                auto& l = layers[u][i];
                auto& osc = patch.osc[i];
                l.phase = osc.phase < 0 ? .5 * (rng.bipolar() + 1.) : fract(osc.phase);
                l.pan = balance(std::clamp(osc.pan + side * patch.spread, -1., 1.)) * 1.41421356237;
            }
        }
    }
    void mix(Frame* dst, int frames, const Values& values) override {
        for (int i = 0; i < frames; ++i, ++age) {
            if (age % control_period == 0)
                update(values);
            fm += (fm_target - fm) * .102;
            morph += (morph_target - morph) * .102;
            ring += (ring_target - ring) * .102;
            pan += (pan_target - pan) * .073;
            for (int k = 0; k < oversample; ++k)
                fir.push(oscillate());
            auto y = fir.read();
            double g = amp * level * std::min(1., (life - 1 - age) / 32.) * pressure();
            dst[i] += {y.l * g * pan.l, y.r * g * pan.r};
            amp += delta;
        }
    }
};
} // namespace
std::unique_ptr<Voice> synth_voice(const Trigger& t) {
    return std::make_unique<Synth>(t);
}
} // namespace lac

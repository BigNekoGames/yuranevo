#include "library.hpp"
#include "resonance.hpp"

namespace lac {
namespace {
constexpr auto K = Kind::Keyboard;
enum Action { Hammer, Pickup, Tack, Reed, Plectrum, Tangent, Organ };
struct KeySet {
    Instrument sound;
    Action action;
    double onset, contact, spacing, cutoff, decay, tremolo;
    // Organ stops in foot order 16, 5 1/3, 8, 4, 2 2/3, 2, 1 3/5, 1 1/3, 1.
    double stops[9];
};
// clang-format off
const KeySet keys[]={
    {{"bright_grand",K,"keys",1,-1,.66,.66,"ブライトグランド"},Hammer,.0022,.074,.0019,7950,2.21,0,{}},
    {{"electric_grand",K,"keys",2,-1,.42,.71,"エレクトリックグランド"},Pickup,.0019,.189,.0024,5170,1.61,.062,{}},
    {{"saloon_piano",K,"keys",3,-1,.55,.59,"ホンキートンクピアノ"},Tack,.0014,.105,.0096,8650,1.21,.02,{}},
    {{"reed_piano",K,"keys",5,-1,.43,.75,"リード式エレピ"},Reed,.0036,.227,.0008,3160,1.32,.17,{}},
    {{"clavinet",K,"keys",7,-1,.12,.77,"クラビネット"},Plectrum,.0013,.059,.00033,3820,.424,.022,{}},
    {{"clavichord",K,"keys",7,-1,.16,.79,"クラヴィコード"},Tangent,.004,.277,.0037,3090,.87,0,{}},
    {{"percussion_organ",K,"keys",17,-1,.118,.63,"パーカッションオルガン"},Organ,.006,.26,.0002,3610,.104,.064,{5,5,8,6,0,0,0,0,0}},
    {{"rock_organ",K,"keys",18,-1,.11,.48,"ロックオルガン"},Organ,.004,.14,.0021,6230,.062,.125,{8,8,8,8,6,5,3,3,2}},
    {{"pipe_organ",K,"keys",19,-1,.82,.47,"パイプオルガン"},Organ,.083,.049,.0013,4330,.38,.008,{7,1,8,8,6,6,3,4,4}},
    {{"portative",K,"keys",19,-1,.32,.74,"ポルタティーフ"},Organ,.032,.073,.0006,2280,.23,.042,{0,0,8,4,0,2,0,2,0}},
    {{"flute_stop",K,"keys",19,-1,.59,.78,"フルート管"},Organ,.119,.088,.0004,1770,.21,.014,{0,0,8,2,1,0,0,0,0}},
    {{"theatre_organ",K,"keys",18,-1,.41,.59,"シアターオルガン"},Organ,.049,.17,.0062,5110,.11,.181,{6,5,8,3,5,7,6,3,1}},
    {{"drawbar_soul",K,"keys",16,-1,.19,.57,"ソウルオルガン"},Organ,.009,.23,.0018,3050,.09,.21,{8,5,8,7,0,0,4,0,0}},
    {{"vox_humana",K,"keys",20,-1,.35,.66,"人声リード管"},Organ,.081,.083,.0038,2840,.168,.096,{0,0,7,3,6,2,5,4,0}},
    {{"celeste_stop",K,"keys",19,-1,1.05,.68,"うなりの弦楽器管"},Organ,.193,.044,.0078,2560,.32,.06,{0,0,8,4,2,3,2,0,0}}
};
// clang-format on

class Keyboard final : public Voice {
    const KeySet& spec;
    Modes modes;
    Air noise;
    double hit = 1., loss, attack, spin = 0, phase;

    void organ() {
        constexpr double ratios[] = {.5, 1.5, 1, 2, 3, 4, 5, 6, 8};
        for (size_t i = 0; i < 9; ++i) {
            if (!spec.stops[i])
                continue;
            double f = ratios[i] * freq;
            double gain = std::exp2((spec.stops[i] - 8.) * .5) * std::exp(-f / spec.cutoff);
            double offset = rng.bipolar();
            modes.add(f, gain, 0, offset, -.16);
            modes.add(f * (1. + spec.spacing), gain * .33, 0, offset + .064, .49);
        }
        modes.add(freq * 3., spec.contact * 2.67, spec.decay, .14);
        modes.add(freq * 2., spec.contact, .57 * spec.decay, .39);
        noise.tune(spec.cutoff, .77, rate);
    }
    void wires() {
        double brightness = spec.cutoff * (.54 + tone);
        double stiffness = spec.action == Reed ? .00043 : spec.action == Tangent ? .000024 : .000111;
        double sustain = spec.decay * std::pow(305. / freq, .29);
        for (int h = 1; h <= 24; ++h) {
            double f = freq * h * std::sqrt(1. + stiffness * (h * h - 1));
            double node = std::abs(sin_cycles(spec.contact * h * .5)) / sin_cycles(spec.contact * .5);
            double weight = node * std::pow(double(h), spec.action == Plectrum ? -1.04 : -1.29);
            weight *= std::exp(-(h - 1) * freq / brightness);
            if (spec.action == Reed)
                weight *= h == 1 ? 1.16 : h % 2 ? .72 : .35;
            if (spec.action == Pickup && h % 3 == 0)
                weight *= 1.67;
            double life_s = sustain / (1. + .128 * std::pow(double(h), 1.47));
            double start = .023 * rng.bipolar();
            modes.add(f, weight * .76, life_s, start, -.14);
            modes.add(f * (1. + spec.spacing), weight * .45, life_s * 1.17, start + .027, .24);
            if (spec.action == Tack || spec.action == Hammer)
                modes.add(f * (1. - spec.spacing * .76), weight * .26, life_s * .86, start - .053, .06);
            if (h < 15)
                modes.add(f * 1.007, weight * .37, .029 + .026 * rng.bipolar(), rng.bipolar(),
                          .27 * rng.bipolar());
        }
        if (spec.action == Reed)
            modes.add(freq * 6.68, .29, .052, .05, .24);
        if (spec.action == Tack)
            modes.add(2350, .21, .036, .07);
        modes.add(186, .16, .039, .14);
        modes.add(264, .077, .024, .05);
        noise.tune(.57 * brightness, 1.03, rate);
    }

  public:
    explicit Keyboard(const Trigger& t)
        : Voice(t), spec(keys[t.part.sound->variant]), modes(rate),
          loss(exp_decay(spec.action == Organ ? .015 : .0081, rate)),
          attack(std::min(spec.onset, std::max(.0015, .81 * gate / rate))), phase(rng.bipolar()) {
        if (spec.action == Organ)
            organ();
        else
            wires();
        if (moving_pitch())
            modes.reserve_pitch(gesture->max_pitch_ratio());
    }
    void mix(Frame* dst, int count, const Values&) override {
        for (int i = 0; i < count; ++i, ++age) {
            if (age % 16 == 0) {
                if (moving_pitch())
                    modes.bend_pitch(pitch_ratio());
                spin = spec.tremolo *
                       sin_cycles(phase + double(age) / rate * (spec.action == Organ ? 5.81 : 4.22));
            }
            Frame x = modes.next();
            double mechanical = noise.sample(rng.bipolar()) * hit;
            hit *= loss;
            mechanical *= spec.action == Organ ? spec.contact : spec.action == Tack ? .59 : .27;
            if (spec.action == Pickup || spec.action == Reed || spec.sound.program == 18) {
                x = {bend(1.45 * x.l) * .83, bend(1.45 * x.r) * .83};
            }
            double amplitude = smooth(age / (attack * rate));
            if (age >= gate) {
                double r = double(life - 1 - age) / (life - gate);
                amplitude *= r * r * r;
            }
            double right = spec.action == Organ ? -spin : spin;
            dst[i] += Frame{x.l * (1. + spin) + mechanical, x.r * (1. + right) + mechanical} *
                      (amplitude * pressure() * level);
        }
    }
};
} // namespace
void append_keys(std::vector<Instrument>& out) {
    append_family(out, keys);
}
std::unique_ptr<Voice> keyboard_voice(const Trigger& t) {
    return std::make_unique<Keyboard>(t);
}
} // namespace lac

#include "library.hpp"
#include "resonance.hpp"

namespace lac {
namespace {
struct Partial {
    double ratio, weight, decay;
};
struct Resonator {
    Instrument sound;
    double attack_ms, ring, knock, contact, split, noise, drop;
    Partial modes[6];
};
constexpr auto S = Kind::Struck;
// Each triple is a frequency multiple, strength and relative decay time.
// Long attacks excite glass and rubbed bowls continuously for the note.
// clang-format off
const Resonator struck[]={
 {{"glockenspiel",S,"mallet",9,-1,1.64,.68,"グロッケン"},1.5,1.8,2680,6620,.001,.17,0,
  {{2.74,.23,.21},{5.41,.22,.09},{8.96,.25,.061},{13.37,.081,.048},{18.09,.05,.02}}},
 {{"music_box",S,"mallet",10,-1,.66,.8,"オルゴール"},1.6,.54,726,4910,.0002,.3,.003,
  {{2.012,.19,.47},{5.76,.34,.27},{11.64,.13,.13},{16.72,.09,.09},{21.7,.05,.06}}},
 {{"xylophone",S,"mallet",13,-1,.17,.92,"シロフォン"},.84,.161,516,3390,0,.38,.036,
  {{3.012,.51,.34},{5.92,.35,.19},{9.22,.21,.17},{12.5,.08,.083}}},
 {{"tubular_bell",S,"mallet",14,-1,2.4,.61,"チューブラーベル"},3.7,2.41,772,3910,.0021,.2,0,
  {{.51,.24,1.21},{1.237,.41,.51},{1.966,.56,.77},{2.51,.38,.37},{3.15,.24,.16},{5.43,.22,.16}}},
 {{"timpani",S,"mallet",47,-1,.89,1.02,"ティンパニ"},4.1,.76,143,1120,.0017,.63,.109,
  {{.73,.28,.45},{1.499,.73,.69},{2.007,.43,.43},{2.47,.32,.34},{3.007,.27,.29},{4.73,.22,.13}}},
 {{"agogo",S,"mallet",113,-1,.24,.83,"アゴゴ"},1.6,.21,1310,3740,.005,.18,.018,
  {{1.336,.4,.56},{1.98,.62,.69},{3.412,.46,.22},{4.77,.25,.26},{7.8,.15,.18}}},
 {{"steel_pan",S,"mallet",114,-1,.54,.71,"スティールパン"},2.1,.61,438,2440,.0041,.29,.021,
  {{1.995,.47,.66},{2.988,.47,.58},{4.037,.24,.37},{5.06,.12,.148},{6.715,.11,.22}}},
 {{"temple_bell",S,"mallet",112,-1,2.7,.61,"梵鐘"},8.2,3.4,234,1740,.0061,.11,.005,
  {{.53,.6,1.1},{1.172,.58,.79},{1.612,.31,.55},{2.16,.32,.39},{2.731,.23,.34},{3.19,.093,.21}}},
 {{"singing_bowl",S,"mallet",14,-1,2.12,.64,"シンギングボウル"},132,.91,782,2690,.0074,.065,0,
  {{1.024,.21,.96},{2.736,.25,.82},{5.138,.11,.53},{8.234,.032,.31}}},
 {{"gender",S,"mallet",14,-1,1.27,.77,"グンデル"},4.2,1.38,305,1860,.008,.19,.002,
  {{1.948,.22,.63},{2.18,.21,.35},{3.92,.14,.51},{5.87,.115,.31},{9.06,.055,.16}}},
 {{"balafon",S,"mallet",12,-1,.44,.79,"バラフォン"},2.8,.39,242,2530,.0014,.43,.023,
  {{1.995,.16,.44},{3.952,.33,.46},{5.89,.28,.25},{9.17,.24,.18},{12.7,.094,.13}}},
 {{"ranat",S,"mallet",13,-1,.33,.79,"ラナート"},1.1,.295,671,4310,.0007,.34,.009,
  {{2.075,.34,.44},{3.93,.59,.31},{6.56,.26,.19},{11.42,.19,.142},{14.27,.071,.08}}},
 {{"saron",S,"mallet",14,-1,.94,.68,"サロン"},1.9,.93,492,2790,.005,.31,.006,
  {{1.122,.51,.51},{2.622,.31,.64},{4.094,.29,.44},{6.156,.18,.35},{10.612,.08,.15}}},
 {{"glass_harp",S,"mallet",98,-1,.96,.86,"グラスハープ"},211,1.2,1800,4810,.0022,.037,0,
  {{2.772,.132,1.},{5.247,.092,1.},{8.166,.032,.6},{12.59,.012,.49}}},
 {{"handpan",S,"mallet",114,-1,.81,.75,"ハンドパン"},3.8,.84,218,1770,.0018,.32,.019,
  {{2.003,.61,.89},{2.994,.37,.65},{3.13,.071,.25},{4.02,.09,.21},{5.86,.039,.14}}},
 {{"log_drum",S,"mallet",115,-1,.27,.98,"スリットドラム"},1.1,.23,187,1190,0,.4,.081,
  {{1.32,.41,.52},{2.79,.26,.31},{4.421,.14,.26},{7.9,.093,.14}}},
 {{"yangqin",S,"mallet",15,-1,1.15,.72,"揚琴"},1.7,1.41,301,4470,.0031,.32,.004,
  {{2.002,.67,.86},{3.006,.52,.59},{4.021,.25,.55},{5.033,.44,.33},{7.09,.19,.17},{9.21,.22,.11}}},
 {{"khim",S,"mallet",15,-1,.64,.82,"キム"},2.9,.84,631,2690,.0067,.24,.008,
  {{2.01,.36,.53},{3.017,.49,.71},{4.05,.18,.27},{6.13,.31,.19},{8.25,.15,.09}}},
 {{"cimbalom",S,"mallet",15,-1,1.62,.72,"ツィンバロン"},4.4,1.84,158,2240,.0022,.29,.002,
  {{2.001,.59,.79},{3.004,.62,.71},{4.008,.23,.41},{5.023,.15,.24},{6.031,.21,.11},{8.08,.13,.09}}},
 {{"kulintang",S,"mallet",14,-1,.78,.74,"クリンタン"},3.1,.78,382,1940,.009,.26,.021,
  {{1.32,.48,.45},{1.897,.38,.41},{2.576,.26,.37},{3.44,.31,.24},{4.83,.16,.1},{7.14,.08,.14}}}
};
// clang-format on
class Struck final : public Voice {
    const Resonator& spec;
    Modes body;
    Air contact;
    const bool rubbed, buzz;
    double attack, loss, noise = 1., drop, flutter = 1.;

  public:
    explicit Struck(const Trigger& t)
        : Voice(t), spec(struck[t.part.sound->variant]), body(rate), rubbed(spec.attack_ms > 100),
          buzz(std::string_view(spec.sound.name) == "balafon"),
          attack(std::min(spec.attack_ms * .001, std::max(.001, .71 * gate / rate))),
          loss(exp_decay(rubbed ? .17 : .009 + .01 * spec.noise, rate)), drop(spec.drop) {
        double sustain = spec.ring * std::clamp(std::pow(420. / freq, .31), .43, 1.8);
        if (t.score.acoustic()) {
            std::string_view id(spec.sound.name);
            if (buzz)
                sustain *= .47;
            else if (id == "log_drum" || id == "timpani" || id == "agogo")
                sustain *= .58;
            else if (id == "glockenspiel")
                sustain *= .42;
            else if (id == "xylophone")
                sustain *= 1.5;
            // Only the measured bars, bells and drums use the extra
            // mallet modes. Preserve unrelated voices sharing this engine.
            if (buzz || id == "log_drum" || id == "timpani" || id == "agogo" ||
                id == "glockenspiel" || id == "xylophone" || id == "tubular_bell") {
                double force = .48 + .73 * velocity;
                body.add(freq * 6.47, .14 * spec.noise * force, .027, .14, .18);
                body.add(spec.contact * 1.27, .19 * spec.noise * force, .013, .2, -.16);
            }
        }
        if (t.stroke.active && !rubbed) {
            attack *= 1. - 1.12 * t.stroke.tone;
            noise *= 1. + 1.63 * t.stroke.tone;
            sustain *= 1. - .11 * t.stroke.repeat;
        }
        auto add = [&](double ratio, double gain, double time) {
            double hz = freq * ratio;
            double pan = .27 * rng.bipolar(), phi = .14 * rng.bipolar();
            double tau = rubbed ? 0. : sustain * time;
            body.add(hz, gain, tau, phi, pan);
            if (spec.split)
                body.add(hz * (1. + spec.split), gain * .29, tau * 1.37, phi + .07, -pan);
        };
        add(1., .87, 1.);
        for (auto mode : spec.modes)
            if (mode.weight > 0)
                add(mode.ratio, mode.weight * (.51 + tone), mode.decay);
        if (!rubbed) {
            body.add(spec.knock, spec.noise * .65, .027, .26);
            body.add(spec.knock * 1.63, spec.noise * .45, .017, .11);
        }
        contact.tune(spec.contact, .99, rate);
        body.reserve_pitch((moving_pitch() ? gesture->max_pitch_ratio() : 1.) * (1. + drop));
    }
    void mix(Frame* dst, int count, const Values&) override {
        for (int i = 0; i < count; ++i, ++age) {
            if (age % 16 == 0) {
                double t = double(age) / rate;
                body.bend_pitch(pitch_ratio() * (1. + drop * std::exp(-52. * t)));
                if (rubbed)
                    flutter = .92 + .08 * sin_cycles(3.22 * t + .38 * sin_cycles(.5 * t));
            }
            Frame x = body.next();
            double edge = contact.sample(rng.bipolar()) * spec.noise * (noise + (rubbed ? .24 : 0.));
            noise *= loss;
            if (buzz)
                edge += .087 * bend((x.l + x.r) * 2.4) * sin_cycles(age * freq * 3.03 / rate);
            double gain = smooth(age / (attack * rate));
            if (age >= gate) {
                double k = double(life - 1 - age) / (life - gate);
                gain *= k * k;
            }
            dst[i] += Frame{x.l + edge, x.r + edge} * (level * gain * pressure() * flutter);
        }
    }
};
} // namespace
void append_metals(std::vector<Instrument>& out) {
    append_family(out, struck);
}
std::unique_ptr<Voice> struck_voice(const Trigger& t) {
    return std::make_unique<Struck>(t);
}
} // namespace lac

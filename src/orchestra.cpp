#include "library.hpp"
#include "resonance.hpp"
#include "waveguide.hpp"

namespace lac {
namespace {
enum Source { Bow, Single, Double, Lip, Flue, Free };
struct Section {
    Instrument sound;
    Source source;
    double onset_ms, body_hz, edge_hz, cutoff, even, air, vibrato_cents, speed;
    int players;
};
// Spectral peaks are the fixed resonances of the instrument. The harmonic
// carrier passes through them as the note changes. Values are sound designs.
constexpr auto O = Kind::Orchestra;
// clang-format off
const Section sections[]={
    // ID, family, program, release, trim, name | source | attack, body, edge, cutoff, even, air, vibrato, Hz, players
    {{"violin",O,"bowed",40,-1,.34,.57,"ヴァイオリン"}, Bow,53, 510,2770,6900,1.07,.087,13,5.7,1},
    {{"viola",O,"bowed",41,-1,.39,.64,"ヴィオラ"}, Bow,92, 351,2260,5780,.78,.133,17,5.3,1},
    {{"contrabass",O,"bowed",43,-1,.45,.62,"コントラバス"}, Bow,115,144,1030,2350,.79,.135,7,4.1,1},
    {{"tremolo_strings",O,"bowed",44,-1,.41,.55,"弦のトレモロ"}, Bow,51,400,2520,5890,.93,.14,9,9.3,3},
    {{"muted_strings",O,"bowed",49,-1,.98,.71,"弱音器付き弦"}, Bow,256,460,1250,2140,.78,.029,6,4.2,4},
    {{"chamber_strings",O,"bowed",48,-1,.61,.64,"室内弦楽"}, Bow,102,346,2860,4870,1.2,.056,8,5.75,3},
    {{"hardanger",O,"bowed",40,-1,.86,.58,"ハーディングフェーレ"}, Bow,37,730,3230,6600,1.2,.112,3,5.4,1},
    {{"soprano_sax",O,"wind",64,-1,.28,.56,"ソプラノサックス"}, Single,31,1080,2460,4660,.66,.084,19,5.5,1},
    {{"alto_sax",O,"wind",65,-1,.25,.62,"アルトサックス"}, Single,54,608,1720,4110,1.36,.114,16,5.08,1},
    {{"tenor_sax",O,"wind",66,-1,.32,.6,"テナーサックス"}, Single,84,371,1550,3020,1.09,.202,14,4.87,1},
    {{"baritone_sax",O,"wind",67,-1,.29,.58,"バリトンサックス"}, Single,72,219,912,2430,1.23,.117,6,4.7,1},
    {{"oboe",O,"wind",68,-1,.22,.55,"オーボエ"}, Double,37,1330,2650,5010,.7,.076,8,5.3,1},
    {{"english_horn",O,"wind",69,-1,.37,.65,"イングリッシュホルン"}, Double,73,697,1610,2870,.91,.091,12,4.92,1},
    {{"bassoon",O,"wind",70,-1,.28,.65,"ファゴット"}, Double,62,480,1250,2040,.69,.057,4,4.4,1},
    {{"bass_clarinet",O,"wind",71,-1,.34,.75,"バスクラリネット"}, Single,84,293,1270,1920,.123,.084,4,4.9,1},
    {{"trumpet",O,"wind",56,-1,.24,.46,"トランペット"}, Lip,25,950,2730,7140,1.14,.063,11,5.99,1},
    {{"trombone",O,"wind",57,-1,.33,.59,"トロンボーン"}, Lip,57,530,1680,4140,1.21,.069,7,4.9,1},
    {{"tuba",O,"wind",58,-1,.39,.62,"チューバ"}, Lip,103,158,673,1670,.68,.058,4,4.2,1},
    {{"muted_trumpet",O,"wind",59,-1,.18,.54,"ミュートトランペット"}, Lip,26,1760,3320,5210,.93,.072,17,6.1,1},
    {{"horn",O,"wind",60,-1,.44,.58,"ホルン"}, Lip,122,536,1030,2060,.85,.04,5,5.06,1},
    {{"brass_section",O,"wind",61,-1,.34,.51,"ブラスセクション"}, Lip,42,802,2310,5980,1.15,.045,6,5.3,4},
    {{"piccolo",O,"wind",72,-1,.14,.83,"ピッコロ"}, Flue,28,1320,3260,5830,.61,.058,5,6.1,1},
    {{"recorder",O,"wind",74,-1,.17,.82,"リコーダー"}, Flue,19,741,1810,2980,.23,.084,3,4.5,1},
    {{"shakuhachi",O,"wind",77,-1,.53,.82,"尺八"}, Flue,89,586,2380,3160,.74,.42,12,4.1,1},
    {{"tin_whistle",O,"wind",78,-1,.23,.79,"ティンホイッスル"}, Flue,32,1033,2370,4540,.43,.162,10,5.55,1},
    {{"bansuri",O,"wind",73,-1,.42,.8,"バーンスリー"}, Flue,108,464,1560,2460,.81,.17,16,4.6,1},
    {{"xiao",O,"wind",75,-1,.41,.87,"簫"}, Flue,135,382,1910,1970,.38,.246,7,4.37,1},
    {{"hulusi",O,"wind",111,-1,.24,.71,"フルス"}, Free,69,528,1430,2310,.35,.123,26,5.44,1},
    {{"accordion",O,"wind",21,-1,.29,.57,"アコーディオン"}, Free,57,829,2540,4180,1.06,.079,2,3.3,3},
    {{"harmonica",O,"wind",22,-1,.22,.67,"ハーモニカ"}, Free,48,1020,2880,5390,.63,.18,18,5.9,1},
    {{"bandoneon",O,"wind",23,-1,.32,.61,"バンドネオン"}, Free,37,469,2140,3510,1.21,.136,6,4.75,2},
    {{"harmonium",O,"wind",20,-1,.54,.55,"ハルモニウム"}, Free,168,351,1340,2550,.94,.052,3,2.7,3}
};
// clang-format on

double resonance(double hz, double center, double width) {
    double u = (hz - center) / width;
    return 1. / (1. + u * u);
}
class Orchestra final : public Voice {
    const Section& spec;
    Modes modes;
    Air turbulence;
    FilterState low[2];
    Coeff cutoff;
    double attack, initial, excitation, level_drift = 1., drift = 0, grain = 0;
    bool tremolo, hardanger, muted;
    Waveguide resonator;
    double flow = 1., lip_state = 0., air_level = 0.;

    double weight(int h) const {
        double f = freq * h;
        double body = resonance(f, spec.body_hz, .34 * spec.body_hz);
        double edge = resonance(f, spec.edge_hz, .22 * spec.edge_hz);
        double slope = 1., shape = 1.;
        switch (spec.source) {
        case Bow:
            slope = .68;
            shape = .67 + 1.12 * body + 1.7 * edge;
            // Bridge and body resonances with a notch near the sound post.
            shape *= 1. - .58 * resonance(f, spec.body_hz * 2.1, 145);
            shape *= .86 + .52 * resonance(f, 3350., 390.);
            break;
        case Single:
            slope = .82;
            shape = .64 + 1.49 * body + .86 * edge;
            if (spec.sound.program == 64)
                shape *= .67 + 1.28 * edge;
            if (spec.sound.program == 65)
                shape *= .88 + .84 * body;
            if (spec.sound.program == 66) {
                slope = 1.04;
                shape *= 1. + 1.7 * resonance(f, 780., 146.);
            }
            break;
        case Double:
            slope = .55;
            shape = .35 + 2.2 * body + 1.51 * edge;
            if (spec.sound.program == 68)
                shape *= .67 + 1.77 * resonance(f, 1310, 340);
            if (spec.sound.program == 70)
                shape *= .69 + 1.29 * resonance(f, 513, 149);
            break;
        case Lip:
            slope = .91 - .57 * velocity;
            shape = .63 + 1.19 * body + 1.36 * edge;
            if (spec.sound.program == 56)
                shape *= .76 + .92 * resonance(f, 2350., 920.);
            if (spec.sound.program == 57)
                shape *= .79 + 1.41 * resonance(f, 1070., 274.);
            if (muted)
                shape *= .13 + 1.73 * body + .64 * edge;
            break;
        case Flue:
            slope = 1.68;
            shape = .67 + .35 * body + .53 * edge;
            break;
        case Free:
            slope = .78;
            shape = .7 + .81 * body + .92 * edge;
            if (spec.sound.program == 111) {
                slope = 1.34;
                shape = h == 1 ? 1.36 : .52 + 1.44 * body + .42 * edge;
            }
            if (spec.sound.program == 22)
                shape *= .78 + 1.32 * edge;
            break;
        }
        double v = shape * std::pow(double(h), -slope) * (h % 2 == 0 ? spec.even : 1.);
        if (h == 1)
            v += spec.source == Flue ? .35 : muted ? .085 : .135;
        return v * std::exp(-(h - 1) * freq / (spec.cutoff * (.53 + tone)));
    }

    void player(int i) {
        int n = spec.players;
        double side = n == 1 ? 0. : 2. * i / (n - 1) - 1.;
        double detune = side * (spec.source == Free ? .0049 : .0032) + .00043 * rng.bipolar();
        double offset = rng.bipolar();
        for (int h = 1; h <= std::min(42, 88 / n); ++h) {
            double phi = h * offset + .024 * rng.bipolar();
            double strength = weight(h) * (1. + .079 * rng.bipolar()) / std::sqrt(double(n));
            modes.add(freq * h * (1 + detune), strength, 0, phi, .49 * side);
            if (n == 1 && h <= 16 && spec.source != Flue)
                modes.add(freq * h * (1. + rng.bipolar() * .009), strength * .32, .039, phi + .31,
                          side);
        }
    }
    void update() {
        double time = double(age) / rate;
        double v = gesture && gesture->custom_vibrato ? 0 : spec.vibrato_cents;
        double wobble = v * smooth((time - .05) / .31) *
                        sin_cycles(time * spec.speed + initial + .031 * sin_cycles(.86 * time));
        double scoop = spec.source == Lip      ? -57.
                       : spec.source == Flue   ? -29.
                       : spec.source == Single ? -48.
                       : spec.source == Double ? 13.
                       : spec.source == Free   ? -16.
                                               : -23.;
        if (gesture && !gesture->bend.empty())
            scoop = 0;
        drift += (rng.bipolar() - drift) * (288. / rate);
        if (!moving_pitch())
            wobble += drift * (spec.source == Bow ? 49. : 33.);
        double pitch = pitch_ratio() * std::exp2((wobble + scoop * std::exp(-time * 32.)) / 1200.);
        modes.bend_pitch(pitch);
        double strength = smooth(time / (attack * 1.38));
        double color = spec.cutoff * (.61 + 1.11 * tone);
        if (spec.source == Lip)
            color *= (.13 + .92 * strength) * (.43 + .88 * velocity);
        if (spec.source == Bow)
            color *= .65 + .36 * strength + .17 * sin_cycles(spec.speed * time + initial + .13);
        if (spec.source == Free)
            color *= .35 + .73 * strength;
        if (spec.source == Single || spec.source == Double)
            color *= .56 + .54 * strength;
        if (tremolo) {
            double pulse = sin_cycles(spec.speed * time + initial);
            level_drift = .69 + .31 * pulse;
            color *= .77 + .23 * pulse;
        } else
            level_drift =
                1. + .032 * sin_cycles(1.13 * time + initial) + .014 * sin_cycles(3.32 * time);
        if (resonator.active()) {
            resonator.tune(pitch);
            // Faster pressure rise on accented notes, a gentler release
            // just before the gate, and a second colour ramp for brass.
            double relax = smooth((gate - age) / (.084 * rate));
            flow = (.68 + .32 * strength) * (.81 + .19 * relax);
            air_level = .12 + .78 * (1. - strength) + .32 * (1. - relax);
            if (spec.source == Lip)
                color *= (.48 + .57 * smooth(time / (.19 - .085 * velocity))) * flow;
            else if (spec.source == Bow)
                color *= (.86 + .16 * strength) * flow;
            else
                color *= flow;
        }
        cutoff = Coeff::make(std::max(color, 1.34 * freq * pitch), 1.37, rate);
    }

  public:
    explicit Orchestra(const Trigger& t)
        : Voice(t), spec(sections[t.part.sound->variant]), modes(rate), initial(rng.bipolar()),
          excitation(1) {
        std::string_view name = spec.sound.name;
        if (t.score.live)
            resonator.start(rate, freq, spec.source == Bow ? .099 : spec.source == Lip ? .042 : .028);
        tremolo = name == "tremolo_strings";
        hardanger = name == "hardanger";
        muted = name == "muted_trumpet";
        attack = std::min(spec.onset_ms * .001 *
                              (t.note.art == Art::Accent   ? .59
                               : t.note.art == Art::Tenuto ? 1.38
                                                           : 1.),
                          std::max(.0016, .79 * gate / rate));
        for (int i = 0; i < spec.players; ++i)
            player(i);
        if (hardanger)
            for (double ratio : {1.002, 1.499, 2.004, 2.991, 4.012, 5.003})
                modes.add(freq * ratio, .135 / std::sqrt(ratio), 1.27, rng.bipolar(),
                          .47 * rng.bipolar());
        if (spec.source == Free && spec.sound.program == 23)
            modes.add(freq * .5, .22, 0, .1, .17);
        turbulence.tune(spec.edge_hz, 1.04, rate);
        modes.reserve_pitch((moving_pitch() ? gesture->max_pitch_ratio() : 1.) * 1.018);
    }
    void mix(Frame* out, int count, const Values&) override {
        double dust_loss = exp_decay(.035, rate);
        for (int i = 0; i < count; ++i, ++age) {
            if (age % 16 == 0)
                update();
            auto body = modes.next();
            double air = breath();
            double noise =
                turbulence.sample(rng.bipolar()) * (spec.air * (1. + 2.8 * excitation) + .81 * air);
            excitation *= dust_loss;
            if (tremolo)
                noise *= 1. + 1.47 * std::abs(level_drift - .48);
            // Couple the noisy excitation to the carrier, avoiding a uniform hiss.
            grain += (rng.bipolar() - grain) * (740. / rate);
            if (spec.source == Bow)
                noise *= 1.05 + 1.32 * std::abs(body.l);
            if (spec.source == Single)
                noise *= 1.5 + std::abs(body.l);
            double g = smooth(age / (attack * rate));
            if (age >= gate) {
                double u = double(life - 1 - age) / (life - gate);
                g *= u * u * u;
            }
            Frame wave{low[0].process(body.l, cutoff, Mode::Low12),
                       low[1].process(body.r, cutoff, Mode::Low12)};
            double flutter = (spec.source == Bow ? .36 : spec.source == Single ? .27 : .09) * grain;
            double bloom = spec.source == Lip ? .13 * std::exp(-double(age) / (.12 * rate)) : 0.;
            wave = wave * ((1. - .4 * air) * (level_drift + flutter + bloom));
            if (resonator.active()) {
                // The bridge is driven by bow grain. In a pipe, input air
                // also excites the bore; a lip transient opens with pressure.
                double input = .5 * (wave.l + wave.r);
                if (spec.source == Bow) {
                    double ring = resonator.tick(input + .34 * grain);
                    wave = wave * .81 + Frame{.38, .32} * ring;
                    noise *= .58 + air_level;
                } else {
                    double force = input + noise * (.62 + air_level);
                    if (spec.source == Lip) {
                        lip_state += (force - lip_state) * std::min(.95, 9500. / rate);
                        force = .7 * force + .3 * lip_state;
                    }
                    double bore = resonator.tick(force);
                    wave = wave * (spec.source == Lip ? .69 : .78) + Frame{.45, .46} * bore;
                    noise *= .49 + 1.25 * air_level + air;
                }
                g *= flow;
            }
            out[i] += Frame{wave.l + noise, wave.r + noise} * (g * level * pressure());
        }
    }
};
} // namespace
void append_orchestra(std::vector<Instrument>& out) {
    append_family(out, sections);
}
std::unique_ptr<Voice> orchestra_voice(const Trigger& t) {
    return std::make_unique<Orchestra>(t);
}
} // namespace lac

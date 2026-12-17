#include "library.hpp"
#include "resonance.hpp"
#include "waveguide.hpp"
#include "acoustic.hpp"
#include "acoustic_profile.hpp"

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
    {{"harmonium",O,"wind",20,-1,.54,.55,"ハルモニウム"}, Free,168,351,1340,2550,.94,.052,3,2.7,3},
    {{"hichiriki",O,"wind",68,-1,.32,.54,"篳篥"}, Double,78,982,2360,3920,1.28,.069,7,4.84,1},
    {{"ryuteki",O,"wind",73,-1,.28,.76,"龍笛"}, Flue,48,1230,2870,5320,1.47,.185,9,5.49,1},
    {{"dizi",O,"wind",73,-1,.21,.72,"笛子"}, Flue,29,942,3190,5920,1.32,.117,15,5.96,1},
    {{"suona",O,"wind",68,-1,.18,.47,"嗩吶"}, Double,24,1515,3150,6320,1.42,.11,31,6.22,1},
    {{"khaen",O,"wind",20,-1,.46,.62,"ケーン"}, Free,114,647,1942,3340,.74,.107,2,3.91,2},
    {{"quena",O,"wind",77,-1,.35,.78,"ケーナ"}, Flue,75,781,2560,3770,.99,.29,21,5.65,1},
    {{"shehnai",O,"wind",69,-1,.33,.55,"シャハナーイー"}, Double,91,847,2070,3580,.95,.143,25,5.1,1},
    {{"zurna",O,"wind",68,-1,.25,.47,"ズルナ"}, Double,41,1124,2460,5640,.84,.053,12,5.01,1},
    {{"shawm",O,"wind",69,-1,.24,.56,"ショーム"}, Double,48,812,2163,4870,1.14,.082,4,5.24,1},
    {{"crumhorn",O,"wind",70,-1,.19,.62,"クルムホルン"}, Double,33,546,1470,3720,.19,.069,2,3.9,1},
    {{"morin_khuur",O,"bowed",42,-1,.56,.61,"馬頭琴"}, Bow,131,287,1568,3160,1.16,.162,19,4.24,1},
    {{"kokyu",O,"bowed",110,-1,.29,.56,"胡弓"}, Bow,81,718,2402,3860,.58,.14,22,5.8,1},
    {{"kamancheh",O,"bowed",110,-1,.38,.57,"カマンチェ"}, Bow,64,594,1953,4810,1.36,.114,24,5.97,1},
    {{"sarangi",O,"bowed",110,-1,.87,.53,"サーランギー"}, Bow,109,451,1782,4010,1.06,.093,26,4.13,1},
    {{"nyckelharpa",O,"bowed",40,-1,.73,.58,"ニッケルハルパ"}, Bow,49,475,2942,5930,.92,.123,4,5.41,1},
    {{"rebec",O,"bowed",40,-1,.27,.61,"レベック"}, Bow,35,811,2190,5040,.71,.16,7,5.32,1}
};
// clang-format on

// Map the original compact voices into the same pressure-driven model
// when requested. Their public names and MIDI programs stay unchanged.
Section voice_profile(const Instrument& s) {
    switch (s.kind) {
    case Kind::Strings: return {s, Bow, 158, 433, 2810, 4680, .93, .059, 5, 5.1, 5};
    case Kind::Cello: return {s, Bow, 87, 236, 1540, 3840, 1.04, .101, 13, 4.85, 1};
    case Kind::Gamba: return {s, Bow, 113, 317, 1270, 2580, .79, .136, 6, 4.36, 1};
    case Kind::Erhu: return {s, Bow, 72, 926, 2700, 4330, .75, .089, 21, 5.93, 1};
    case Kind::Flute: return {s, Flue, 55, 840, 2730, 3680, .73, .106, 13, 5.3, 1};
    case Kind::Bamboo: return {s, Flue, 64, 614, 1960, 3200, .92, .232, 11, 4.67, 1};
    case Kind::Ney: return {s, Flue, 131, 571, 2220, 2710, .83, .31, 19, 4.89, 1};
    case Kind::Panpipe: return {s, Flue, 52, 933, 1820, 2450, .52, .313, 8, 4.63, 1};
    case Kind::Ocarina: return {s, Flue, 44, 631, 1590, 1460, .21, .051, 6, 4.51, 1};
    case Kind::Duduk: return {s, Double, 123, 489, 1390, 1740, .45, .134, 17, 4.37, 1};
    case Kind::Clarinet: return {s, Single, 59, 682, 1680, 3560, .17, .063, 4, 4.57, 1};
    case Kind::Brass: return {s, Lip, 73, 588, 1810, 3930, .92, .056, 7, 4.86, 3};
    case Kind::Sho: return {s, Free, 204, 916, 2480, 3980, 1.18, .038, 2, 2.2, 1};
    default: return sections[s.variant];
    }
}

double resonance(double hz, double center, double width) {
    double u = (hz - center) / width;
    return 1. / (1. + u * u);
}
class Orchestra final : public Voice {
    Section spec;
    const bool acoustic, expressive;
    AcousticColour colour;
    double joined = 0., stroke = 0.;
    double light_bow = 0., firm_bow = 0.;
    double motion = 0., lip_mix = 0., flutter_depth = 0.;
    double turbulent_flow = 0., jet = 0., jet_slew = 0.;
    AcousticBody shell;
    std::unique_ptr<Modes> upper;
    double brilliance = 0., high_target = 0., high_slew = 0.;
    double speed_offset = 0., pressure_drift = 0.;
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
            if (spec.sound.program == 22) {
                shape *= .78 + 1.32 * edge;
                if (acoustic && std::string_view(spec.sound.name) == "harmonica")
                    slope = .48;
            }
            break;
        }
        if (acoustic && spec.source == Bow) {
            // A bridge has narrow peaks as well as a broad body response.
            // Keep the low end round and give the bow a separate edge.
            slope = .89;
            shape = .89 + .93 * body + .84 * edge;
            shape *= .86 + .8 * resonance(f, 2.63 * spec.body_hz, 92.)
                     + 1.72 * resonance(f, spec.edge_hz * 1.12, 421.);
        } else if (acoustic && spec.source == Lip) {
            slope = 1.19 - .61 * velocity;
            shape *= .76 + .59 * body + 1.41 * velocity * edge;
            if (h == 1)
                shape *= 1.45;
        }
        double v = shape * std::pow(double(h), -slope) * (h % 2 == 0 ? spec.even : 1.);
        if (h == 1)
            v += spec.source == Flue ? .35 : muted ? .085 : .135;
        return v * std::exp(-(h - 1) * freq / (spec.cutoff * (.53 + tone)));
    }

    // Small register and strength corrections before normalizing the bank.
    // Keep these at note-on so bends remain continuous across registers.
    double contact_balance(int h) const {
        const std::string_view id = spec.sound.name;
        double force = smooth((velocity - .42) / .46);
        double upper_band = smooth((h * freq - 1050.) / 1800.);
        if (id == "violin") {
            double middle = smooth((freq - 294.) / 267.) * (1. - smooth((freq - 817.) / 235.));
            return 1. + (-.28 + (.27 + .24 * force) * middle) * upper_band;
        }
        if (id == "strings")
            return 1. + (.32 - .47 * force) * upper_band;
        if (id == "viola" && h >= 4 && h <= 6)
            return 1.16 - .14 * force;
        if (id == "cello")
            return 1. - (.04 + .10 * force) * upper_band;
        if (id == "clarinet" && h == 2)
            return .51 + .43 * smooth((freq - 430.) / 280.);
        if (id == "flute" && h >= 2 && h <= 4)
            return h == 2 ? .89 + .54 * force : 1.12 + .15 * force;
        if (id == "muted_trumpet")
            return (h <= 2 ? .82 : 1.) * (1. + (.55 - .35 * force) * upper_band);
        return 1.;
    }

    // Match the balance between partials without changing the nominal
    // energy of the note. Reuse the calculated spectrum across players.
    using Spectrum = std::array<double, 43>;
    Spectrum spectrum(int last) const {
        Spectrum result{};
        double base = 0., shifted = 0.;
        for (int h = 1; h <= last; ++h) {
            double value = weight(h);
            result[h] = colour.active() ? value * colour.gain(freq, h) : value;
            if (expressive && colour.active())
                result[h] *= 1. + colour.mix() * (contact_balance(h) - 1.);
            if (freq * h < .38 * rate) {
                base += value * value;
                shifted += result[h] * result[h];
            }
        }
        if (colour.active() && shifted > 0.) {
            double normal = std::sqrt(base / shifted);
            for (int h = 1; h <= last; ++h)
                result[h] *= normal;
        }
        return result;
    }

    void player(int i, const Spectrum& amplitudes, int last) {
        int n = spec.players;
        double side = n == 1 ? 0. : 2. * i / (n - 1) - 1.;
        double detune = side * (spec.source == Free ? .0049 : .0032) + .00043 * rng.bipolar();
        double offset = rng.bipolar();
        for (int h = 1; h <= last; ++h) {
            double phi = h * offset + .024 * rng.bipolar();
            double strength = amplitudes[h] * (1. + .079 * rng.bipolar()) / std::sqrt(double(n));
            bool bright = upper && h >= (spec.source == Lip ? 3 : spec.source == Flue ? 2 : 4);
            if (bright) {
                double skew = spec.source == Bow ? .00056 : .00013;
                upper->add(freq * h * (1 + detune + skew * rng.bipolar()), strength, 0, phi, .49 * side);
            } else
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
                        sin_cycles(time * (spec.speed + speed_offset) + initial + .031 * sin_cycles(.86 * time));
        if (acoustic && spec.source == Bow) {
            double vibrancy = .83 + .21 * sin_cycles(1.61 * time + initial);
            wobble *= spec.players > 1 ? .72 : 1.59 * vibrancy;
        }
        double scoop = spec.source == Lip      ? -57.
                       : spec.source == Flue   ? -29.
                       : spec.source == Single ? -48.
                       : spec.source == Double ? 13.
                       : spec.source == Free   ? -16.
                                               : -23.;
        if (gesture && !gesture->bend.empty())
            scoop = 0;
        // A held column of air or moving bow needs less pitch settling
        // than a fresh attack. Written bends still take precedence.
        scoop *= 1. - .79 * joined;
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
            if (spec.source == Lip) {
                double ramp = (.19 - .085 * velocity) * (1. - lip_mix) + .048 * lip_mix;
                color *= (.48 + .57 * smooth(time / ramp)) * flow;
            } else if (spec.source == Bow)
                color *= (.86 + .16 * strength) * flow;
            else
                color *= flow;
        }
        if (acoustic) {
            // Change the pressure and brightness together. A bowed string
            // develops in the middle of the stroke, a reed speaks earlier.
            pressure_drift += (rng.bipolar() - pressure_drift) * (580. / rate);
            double rise = smooth(time / (attack * (spec.source == Bow ? 2.6 : 1.6)));
            double sustain = smooth((gate - age) / (.13 * rate));
            double weight = .63 + .21 * rise + .16 * sustain + .18 * pressure_drift;
            // A firm bow grips promptly; a light stroke takes longer to
            // fully load the string. Pitch, bow speed and pressure are
            // deliberately not locked to a single modulation oscillator.
            if (light_bow > 0.) {
                double arc = .59 * sin_cycles(time * .83 + initial)
                           + .41 * sin_cycles(time * 2.07 - initial);
                weight *= 1. + light_bow * (.17 * arc - .18 * (1. - rise));
            }
            // Upper modes lock into pitch later. The low partials keep
            // sounding as pressure falls, leaving a softer end to the note.
            double edge = smooth((time - .28 * attack) / (attack * 1.43));
            if (lip_mix > 0.)
                edge += lip_mix * (smooth(time / (attack * 1.16)) - edge);
            double accent = sin_cycles(time * (spec.speed + speed_offset) + initial + .19);
            double detail = pressure_drift * .61 + (spec.source == Bow ? .19 : .07) * accent;
            if (motion > 0.) {
                // The bow or breath changes direction on a slower time
                // scale than vibrato. Follow pressure with a brighter edge.
                double arc = .78 * sin_cycles(time * 1.24 + initial)
                           + .47 * sin_cycles(time * 2.61 + initial * 1.82)
                           + .38 * sin_cycles(time * 4.53 + speed_offset);
                double movement = smooth((time - .125) / .31) * motion * arc;
                weight *= 1. + movement;
                detail += 1.37 * movement;
            }
            double power = (spec.source == Lip ? .24 + velocity * velocity * 1.56
                                              : .59 + .74 * velocity);
            if (stroke != 0.) {
                // Pressure changes more at the start of the stroke than in
                // sustained bowing. It is independent of pitch vibrato.
                double contact = stroke * (1. - rise);
                detail += (spec.source == Bow ? 2.1 : 1.3) * contact;
                weight *= 1. + .64 * contact;
            }
            double load = std::clamp(pressure_level, .15, 1.4);
            detail *= 1. - .61 * lip_mix;
            high_target = (.09 + edge * (.24 + .77 * sustain)) *
                          std::clamp(power + detail, .16, 1.95) * load;
            if (light_bow > 0. || firm_bow > 0.) {
                double bridge = spec.players > 1 || spec.body_hz < 300 ? .025 : .18;
                high_target *= 1. + bridge * light_bow + .44 * firm_bow * (1. - rise);
            }
            // A lip buzz takes a fraction longer to settle than its
            // fundamental. Vary the edge without moving the written pitch.
            double rasp = flutter_depth * (.52 + .64 * velocity + .57 * (1. - edge));
            double slip = rasp * (.28 * jet + .47 * pressure_drift);
            high_target *= 1. + slip;
            upper->bend_pitch(pitch * (1. + .0017 * pressure_drift + .006 * (1. - edge) + .016 * slip));
            color *= weight * (.61 + .52 * velocity) * (.47 + .58 * load);
            level_drift *= weight;
        }
        cutoff = Coeff::make(std::max(color, 1.34 * freq * pitch), 1.37, rate);
    }

  public:
    explicit Orchestra(const Trigger& t)
        : Voice(t), spec(voice_profile(*t.part.sound)), acoustic(t.score.acoustic()),
          expressive(t.stroke.active),
          colour(*t.part.sound, freq, velocity, acoustic), modes(rate), initial(rng.bipolar()),
          excitation(1) {
        colour.adjust(spec.onset_ms, spec.vibrato_cents, spec.air);
        motion = colour.motion();
        if (colour.active() && spec.source == Lip) {
            lip_mix = colour.mix();
            double lower_register = unit((300. - freq) / 220.);
            flutter_depth = lip_mix * (.35 + .43 * lower_register);
            jet_slew = pole(184., rate);
            turbulent_flow = lip_mix * (.021 + .031 * velocity + .03 * lower_register);
        }
        std::string_view name = spec.sound.name;
        if (t.score.performance != "classic")
            resonator.start(rate, freq, spec.source == Bow ? .099 : spec.source == Lip ? .042 : .028);
        tremolo = name == "tremolo_strings";
        hardanger = name == "hardanger" || name == "nyckelharpa" || name == "sarangi";
        if (acoustic) {
            upper = std::make_unique<Modes>(rate);
            high_slew = pole(39., rate);
            speed_offset = .39 * rng.bipolar();
            shell.start(rate, spec.body_hz, spec.edge_hz, spec.onset_ms * .00084,
                        spec.source == Bow ? .29 : .12);
        }
        muted = name == "muted_trumpet";
        attack = std::min(spec.onset_ms * .001 *
                              (t.note.art == Art::Accent   ? .59
                               : t.note.art == Art::Tenuto ? 1.38
                                                           : 1.),
                          std::max(.0016, .79 * gate / rate));
        if (colour.active())
            attack = std::min(attack, std::max(.0016, (.79 - .41 * colour.mix()) * gate / rate));
        if (t.stroke.active) {
            joined = t.stroke.join;
            stroke = t.stroke.tone;
            if (spec.source == Bow) {
                double separate = (1. - joined) * (1. - t.stroke.repeat);
                double soft = 1. - smooth((velocity - .4) / .4);
                light_bow = soft * colour.mix();
                firm_bow = (1. - soft) * colour.mix();
                double headroom = smooth((double(gate) / rate - .32) / .65);
                // A section speaks over a wider window than a single
                // soloist. Low strings respond more slowly under load.
                double soft_time = name == "viola" ? .88 : .61;
                double firm_time = -.29;
                if (spec.players > 1) {
                    soft_time = .72;
                    firm_time = .38;
                } else if (name == "contrabass") {
                    soft_time = .06;
                    firm_time = .25;
                }
                attack *= 1. + separate * headroom *
                                   (soft_time * light_bow + firm_time * firm_bow);
                // Keep some friction in the quiet range, where a pure
                // periodic oscillator is particularly conspicuous.
                spec.air *= 1. + .53 * light_bow;
            }
            // Drive the lip and bore together. A low brass bell needs
            // more turbulent excitation than a treble reed at equal RMS.
            if (spec.source == Lip && lip_mix > 0.) {
                double lower = smooth((370. - freq) / 260.);
                double turbulence_gain = name == "tuba" ? 4.8 : name == "trumpet" ? 3.3 : 2.45;
                turbulent_flow *= turbulence_gain * (.84 + .39 * velocity + .15 * lower);
                spec.air *= 1. + lip_mix * (.35 + .46 * velocity);
            }
            if (name == "oboe")
                spec.air *= 1. + 1.17 * (1. - smooth((velocity - .42) / .46));
            if (name == "flute")
                spec.air *= 1. + .64 * smooth((velocity - .42) / .46);
            // Approach the new pitch while the previous note still rings.
            double speed = 1. - .19 * t.stroke.repeat - .52 * joined - .81 * stroke;
            if (t.note.art == Art::Short)
                speed *= .66;
            attack *= std::clamp(speed, .28, 1.22);
            attack = std::min(attack, std::max(.0016, .61 * gate / rate));
            spec.air *= std::clamp(1. + 1.8 * stroke - .37 * joined, .48, 1.5);
        }
        int last = std::min(42, 88 / spec.players);
        auto amplitudes = spectrum(last);
        for (int i = 0; i < spec.players; ++i)
            player(i, amplitudes, last);
        if (hardanger)
            for (double ratio : {1.002, 1.499, 2.004, 2.991, 4.012, 5.003})
                modes.add(freq * ratio, .135 / std::sqrt(ratio), 1.27, rng.bipolar(),
                          .47 * rng.bipolar());
        if (name == "dizi")
            for (int h = 3; h <= 12; ++h)
                modes.add(freq * h * 1.0008, .29 / h, .57, rng.bipolar());
        if (spec.source == Free && spec.sound.program == 23)
            modes.add(freq * .5, .22, 0, .1, .17);
        turbulence.tune(spec.edge_hz, 1.04, rate);
        if (upper)
            upper->reserve_pitch((moving_pitch() ? gesture->max_pitch_ratio() : 1.) * 1.072);
        modes.reserve_pitch((moving_pitch() ? gesture->max_pitch_ratio() : 1.) * 1.018);
    }
    void mix(Frame* out, int count, const Values&) override {
        double dust_loss = exp_decay(.035, rate);
        for (int i = 0; i < count; ++i, ++age) {
            if (age % 16 == 0)
                update();
            auto body = modes.next();
            if (upper) {
                brilliance += (high_target - brilliance) * high_slew;
                body += upper->next() * brilliance;
            }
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
                        if (lip_mix > 0.) {
                            // Filter the turbulence before coupling it to the
                            // bore. The pitched component carries the noise.
                            jet += jet_slew * (rng.bipolar() - jet);
                            double breath_noise = jet * turbulent_flow * (.43 + std::abs(input));
                            noise += breath_noise;
                            force += 2. * breath_noise;
                        }
                        lip_state += (force - lip_state) * std::min(.95, 9500. / rate);
                        force = .7 * force + .3 * lip_state;
                    }
                    double bore = resonator.tick(force);
                    wave = wave * (spec.source == Lip ? .69 : .78) + Frame{.45, .46} * bore;
                    noise *= .49 + 1.25 * air_level + air;
                }
                g *= flow;
            }
            if (acoustic) {
                double friction = spec.source == Bow ? .127 : .021;
                wave = shell.tick(wave, rng.bipolar(), friction);
                noise *= .71;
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

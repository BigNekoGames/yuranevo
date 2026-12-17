#include "library.hpp"
#include "resonance.hpp"
#include "waveguide.hpp"
#include "acoustic.hpp"

namespace lac {
namespace {
constexpr auto G = Kind::Electric;
struct StringSet {
    Instrument sound;
    double pick, pickup, body, damping, seconds, stiffness, edge;
    double drive, partner, cents, scoop;
};
// A partner string can be in unison, an octave higher or absent. Stiffness
// is in millionths. A zero pickup selects an acoustic soundboard.
// clang-format off
const StringSet strings[]={
    //                                               pick pickup body damp  sec stiff edge drive pair cent scoop
    {{"steel_guitar",G,"plucked",25,-1,.68,.81,"スチール弦ギター"},.159,0,186,.081,1.67,91,.31,0,0,0,9},
    {{"jazz_guitar",G,"plucked",26,-1,.48,.89,"ジャズギター"},.249,.211,620,.12,1.32,49,.11,.75,0,0,4},
    {{"clean_guitar",G,"plucked",27,-1,.58,.72,"クリーンギター"},.129,.109,2350,.068,1.61,82,.14,1.1,0,0,10},
    {{"muted_guitar",G,"plucked",28,-1,.14,.82,"パームミュート"},.073,.154,1860,.194,.146,137,.47,1.35,0,0,33},
    {{"drive_guitar",G,"plucked",29,-1,.43,.64,"オーバードライブ"},.138,.07,2560,.053,2.47,74,.19,3.3,0,0,14},
    {{"fuzz_guitar",G,"plucked",30,-1,.57,.54,"ファズギター"},.069,.092,1840,.044,3.28,68,.23,6.8,1.,-5,21},
    {{"pinch_harmonic",G,"plucked",31,-1,.73,.89,"ハーモニクス"},.121,.232,3170,.063,2.3,83,.091,.91,0,0,3},
    {{"round_bass",G,"bass",33,-1,.29,.97,"指弾きベース"},.235,.196,704,.18,1.01,129,.19,.74,0,0,7},
    {{"pick_bass",G,"bass",34,-1,.25,.87,"ピックベース"},.107,.121,1180,.094,.94,163,.67,1.52,0,0,21},
    {{"fretless",G,"bass",35,-1,.32,.92,"フレットレスベース"},.18,.151,824,.079,1.38,103,.078,.97,0,0,-57},
    {{"slap_bass",G,"bass",36,-1,.19,.78,"スラップベース"},.085,.176,1490,.147,.59,172,.88,1.17,0,0,86},
    {{"pop_bass",G,"bass",37,-1,.24,.74,"プル奏法ベース"},.041,.086,2310,.067,.48,238,.79,1.72,0,0,58},
    {{"banjo",G,"plucked",105,-1,.32,.74,"バンジョー"},.084,0,452,.16,.42,141,.56,0,0,0,31},
    {{"mandolin",G,"plucked",25,-1,.41,.73,"マンドリン"},.113,0,328,.089,.71,92,.51,0,1.,5.6,11},
    {{"ukulele",G,"plucked",24,-1,.26,.83,"ウクレレ"},.22,0,406,.29,.46,32,.35,0,0,0,22},
    {{"twelve_string",G,"plucked",25,-1,.79,.68,"12弦ギター"},.148,0,179,.063,1.86,67,.31,0,2.,4.1,8},
    {{"bouzouki",G,"plucked",25,-1,.61,.72,"ブズーキ"},.056,0,272,.066,1.36,114,.4,0,1.,-6.5,16},
    {{"pipa",G,"plucked",105,-1,.29,.72,"琵琶"},.066,0,389,.114,.49,176,.73,0,0,0,53},
    {{"guzheng",G,"plucked",107,-1,1.25,.8,"古箏"},.119,0,207,.051,2.04,168,.25,0,0,0,33},
    {{"veena",G,"plucked",104,-1,.92,.75,"ヴィーナ"},.064,0,198,.087,1.32,72,.37,.58,0,0,-25},
    {{"charango",G,"plucked",24,-1,.37,.74,"チャランゴ"},.214,0,546,.153,.54,48,.48,0,2.,-6.7,25},
    {{"balalaika",G,"plucked",105,-1,.25,.81,"バラライカ"},.196,0,381,.18,.39,142,.54,0,1.,8.3,7},
    {{"qanun",G,"plucked",15,-1,1.04,.73,"カーヌーン"},.097,0,309,.058,1.78,105,.42,0,1.,3.6,11},
    {{"biwa",G,"plucked",105,-1,.38,.75,"琵琶（日本）"},.054,0,247,.095,.53,194,.85,0,0,0,46},
    {{"sanshin",G,"plucked",106,-1,.27,.87,"三線"},.154,0,572,.233,.41,58,.41,0,0,0,27},
    {{"guqin",G,"plucked",107,-1,1.2,.84,"古琴"},.187,0,143,.17,1.74,64,.12,0,0,0,-16},
    {{"ruan",G,"plucked",24,-1,.45,.89,"阮"},.246,0,283,.128,.84,88,.36,0,0,0,18},
    {{"sarod",G,"plucked",104,-1,.82,.71,"サロード"},.078,0,317,.059,1.46,126,.51,0,0,0,-47},
    {{"tanpura",G,"plucked",104,-1,1.81,.69,"タンプーラ"},.146,0,128,.038,3.21,28,.12,0,0,0,7},
    {{"theorbo",G,"plucked",24,-1,1.06,.84,"テオルボ"},.232,0,103,.124,1.91,48,.16,0,0,0,6},
    {{"vihuela",G,"plucked",24,-1,.42,.75,"ビウエラ"},.178,0,253,.18,.74,68,.32,0,1.,-4.3,13},
    {{"baglama",G,"plucked",25,-1,.57,.68,"バーラマ"},.092,0,241,.068,1.13,103,.48,0,2.,3.6,23},
    {{"ngoni",G,"plucked",105,-1,.28,.84,"ンゴニ"},.125,0,354,.207,.35,182,.63,0,0,0,58},
    {{"valiha",G,"plucked",46,-1,.69,.73,"ヴァリハ"},.098,0,468,.083,1.09,316,.31,0,0,0,14},
    {{"kantele",G,"plucked",46,-1,1.34,.76,"カンテレ"},.133,0,321,.048,2.31,81,.29,0,0,0,5}
};
// clang-format on

class StringVoice final : public Voice {
    const StringSet& model;
    Modes wire;
    Air pick;
    Coeff cabinet;
    FilterState speaker[2];
    double transient = 1, loss, angle;
    bool bass;
    Waveguide string;
    AcousticBody board;
    bool acoustic = false;
    bool palm = false;
    double damping = 1., loss_palm = 1.;
    void excite(double stroke) {
        double location = model.pick * (1. + .045 * rng.bipolar());
        double attack_spectrum = std::pow(.32, 1. - tone);
        bool steel = acoustic && std::string_view(model.sound.name) == "steel_guitar";
        double edge = steel ? smooth((velocity - .37) / .55) : 0.;
        location *= 1. - .28 * edge - .86 * stroke;
        double decay = model.seconds * std::pow(310. / freq, .24);
        for (int h = 1; h <= 31; ++h) {
            double tension =
                std::sqrt((1. + 1.e-6 * model.stiffness * h * h) / (1. + 1.e-6 * model.stiffness));
            double f = h * freq * tension;
            double shape = sin_cycles(.5 * location * h) / sin_cycles(.5 * location);
            double strength = shape * std::pow(double(h), -1.42 + .21 * attack_spectrum);
            strength *= std::exp(-model.damping * (h - 1) * (.67 + 1. - tone));
            if (steel)
                strength *= 1. + 1.05 * edge * smooth((h - 1.) / 3.);
            if (model.pickup > 0) {
                double coil = sin_cycles(.5 * model.pickup * h) / sin_cycles(.5 * model.pickup);
                strength *= coil * std::pow(double(h), -.67);
            }
            if (model.sound.program == 31)
                strength *= h % 3 == 0 ? 2.84 : .17;
            double tau = decay / (1. + h * h * model.damping * .59);
            double a = .21 + .018 * rng.bipolar();
            wire.add(f, .88 * strength, tau, a, -.09);
            if (model.partner > 0)
                wire.add(f * model.partner * std::exp2(model.cents / 1200.), .61 * strength, tau * .88,
                         a + .054, .36);
            if (h <= 11)
                wire.add(f * 1.008, .35 * strength, .022 + .016 * attack_spectrum, rng.bipolar(),
                         .27 * rng.bipolar());
        }
        std::string_view name = model.sound.name;
        if (name == "tanpura" || name == "biwa") {
            // Close partial pairs beat against the main course. A wide
            // bridge holds the upper modes, a plectrum releases them early.
            double life_s = name == "tanpura" ? 3.8 : .26;
            for (int h = 3; h <= 18; ++h)
                wire.add(freq * h * 1.0017, .47 / std::sqrt(double(h)), life_s / std::sqrt(double(h)),
                         .16 * rng.bipolar(), .3 * rng.bipolar());
        }
        double knock = model.pickup ? .08 : .17;
        wire.add(model.body, knock, .068, .22);
        wire.add(model.body * 1.71, knock * .7, .041, .39);
        wire.add(model.body * 2.94, knock * .45, .024, .08);
        if (model.sound.program == 104 || model.sound.program == 107)
            for (double ratio : {1.501, 2.006, 2.992, 4.013})
                wire.add(freq * ratio, .144, 1.13, .24 * rng.bipolar(), .68 * rng.bipolar());
        if (model.sound.program == 15)
            for (int h = 1; h <= 8; ++h)
                wire.add(h * freq * .997, .24 / h, decay / h, .31, -.43);
        if (model.sound.program == 36 || model.sound.program == 37) {
            wire.add(1060, .31, .031, .19);
            wire.add(3980, .26, .016, .36);
        }
    }
    double amplify(double x, int channel) {
        if (model.drive == 0)
            return x;
        double input = (x + .074) * model.drive;
        if (model.drive > 4.)
            input += .6 * std::abs(x);
        double distorted = (bend(input) - bend(.074 * model.drive)) / std::sqrt(model.drive);
        return speaker[channel].process(distorted, cabinet, Mode::Low12);
    }

  public:
    explicit StringVoice(const Trigger& t)
        : Voice(t), model(strings[t.part.sound->variant]), wire(rate),
          loss(exp_decay(.009 + .008 * model.edge, rate)), angle(rng.bipolar()),
          bass(std::string_view(model.sound.family) == "bass") {
        acoustic = t.score.acoustic() && !model.pickup;
        excite(t.stroke.tone);
        if (acoustic)
            board.start(rate, model.body, model.body * 4.29, .014, model.edge * velocity);
        if (t.score.performance != "classic") {
            palm = t.note.art == Art::Mute || model.sound.program == 28;
            loss_palm = exp_decay(palm ? .086 : .52, rate);
            string.start(rate, freq, palm ? .018 : bass ? .12 : .16);
        }
        wire.reserve_pitch(1.064 * (moving_pitch() ? gesture->max_pitch_ratio() : 1.));
        pick.tune((bass ? 1230. : 2150.) + tone * 2640, .96, rate);
        cabinet = Coeff::make(std::max(1.43 * freq, model.body * (1.1 + 1.45 * tone)), 1.12, rate);
    }
    void mix(Frame* dst, int count, const Values&) override {
        for (int i = 0; i < count; ++i, ++age) {
            if (age % 16 == 0) {
                double t = double(age) / rate;
                double drift = (gesture && !gesture->bend.empty())
                                   ? 0.
                                   : model.scoop * std::exp(-t * (model.scoop < 0 ? 21. : 48.));
                if (model.drive > 2. && (!gesture || !gesture->custom_vibrato))
                    drift += 14. * smooth(t / .31) * sin_cycles(5.17 * t + angle);
                double ratio = pitch_ratio() * std::exp2(drift / 1200.);
                wire.bend_pitch(ratio);
                if (string.active())
                    string.tune(ratio);
            }
            Frame y = wire.next();
            double attack = transient * pick.sample(rng.bipolar()) * model.edge;
            if (string.active()) {
                // Pick force excites the return path. Palm contact damps
                // both the upper partials and the travelling wave.
                double return_wave = string.tick(.5 * (y.l + y.r) + attack * 2.);
                y = y * (palm ? damping : .83) + Frame{.47, .42} * (return_wave * damping);
                attack *= palm ? 1.17 : .85;
                damping *= loss_palm;
            }
            if (acoustic)
                y = board.tick(y, rng.bipolar());
            transient *= loss;
            double a = smooth(age / ((bass ? .0021 : .0013) * rate));
            if (age >= gate) {
                double r = double(life - 1 - age) / (life - gate);
                a *= r * r * r;
            }
            dst[i] +=
                Frame{amplify(y.l + attack, 0), amplify(y.r + attack, 1)} * (a * level * pressure());
        }
    }
};
} // namespace
void append_guitars(std::vector<Instrument>& out) {
    append_family(out, strings);
}
std::unique_ptr<Voice> electric_voice(const Trigger& t) {
    return std::make_unique<StringVoice>(t);
}
} // namespace lac

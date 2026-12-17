#include "library.hpp"
#include "resonance.hpp"

namespace lac {
namespace {
constexpr auto D = Kind::Percussion;
enum Surface {
    Head,
    Snare,
    Bronze,
    Jingle,
    Bell,
    Shell,
    Wood,
    Shaker,
    Scrape,
    Whistle,
    Triangle,
    Electronic
};
struct Design {
    Instrument sound;
    Surface surface;
    double body, ring, bend, attack_ms, noise_hz, noise, noise_s;
    int strikes;
};
// The body frequency, overtone decay, impact sweep, noise colour and
// number of micro-impacts are independent. Keys are suggestions for MIDI.
// clang-format off
const Design kit[]={
    {{"concert_kick",D,"drums",0,35,.74,1.23,"バスドラム"},Head,59,.206,.92,1.57,1080,.48,.029,1},
    {{"floor_tom",D,"drums",0,43,.51,1.04,"フロアタム"},Head,96,.168,.18,1.9,1580,.39,.022,1},
    {{"pedal_hat",D,"drums",0,44,.103,.75,"ペダルハット"},Bronze,3160,.023,0,2.7,7650,1.13,.033,2},
    {{"mid_tom",D,"drums",0,47,.38,1.02,"ミッドタム"},Head,146,.115,.24,.92,2370,.33,.018,1},
    {{"rack_tom",D,"drums",0,48,.36,.99,"ラックタム"},Head,173,.098,.15,.73,2560,.44,.021,1},
    {{"crash",D,"drums",0,49,1.74,.59,"クラッシュ"},Bronze,1570,.46,0,5.8,7130,1.4,.35,1},
    {{"high_tom",D,"drums",0,50,.32,.98,"ハイタム"},Head,198,.093,.28,1.22,3410,.35,.014,1},
    {{"china",D,"drums",0,52,1.18,.63,"チャイナシンバル"},Bronze,738,.334,0,3.15,5540,1.33,.234,1},
    {{"ride_bell",D,"drums",0,53,1.17,.74,"ライドベル"},Bell,1141,.31,.012,1.1,7200,.51,.052,1},
    {{"tambourine",D,"drums",0,54,.39,.78,"タンバリン"},Jingle,1330,.106,.032,2.9,6270,.97,.076,6},
    {{"splash",D,"drums",0,55,.71,.65,"スプラッシュ"},Bronze,3020,.171,0,2.1,9980,1.35,.138,1},
    {{"cowbell",D,"drums",0,56,.35,.81,"カウベル"},Bell,561,.091,.013,.92,2860,.28,.017,1},
    {{"dark_crash",D,"drums",0,57,2.04,.57,"ダーククラッシュ"},Bronze,980,.586,0,7.2,5260,1.28,.41,1},
    {{"vibraslap",D,"drums",0,58,.62,.79,"ヴィブラスラップ"},Scrape,728,.17,-.23,1.7,2390,.61,.23,22},
    {{"flat_ride",D,"drums",0,59,1.48,.65,"フラットライド"},Bronze,2050,.396,0,.88,8410,.69,.22,1},
    {{"low_bongo",D,"drums",0,61,.27,1.02,"低音ボンゴ"},Shell,238,.07,.24,1.1,1470,.53,.023,1},
    {{"mute_conga",D,"drums",0,62,.14,1.04,"ミュートコンガ"},Shell,302,.031,.32,.7,3020,.92,.012,1},
    {{"open_conga",D,"drums",0,63,.39,1.04,"オープンコンガ"},Shell,187,.109,.16,1.46,2030,.38,.026,1},
    {{"high_timbale",D,"drums",0,65,.43,.88,"高音ティンバレス"},Shell,342,.133,.12,.81,4390,.57,.029,1},
    {{"low_timbale",D,"drums",0,66,.51,.89,"低音ティンバレス"},Shell,222,.155,.086,.71,3540,.61,.033,1},
    {{"agogo_high",D,"drums",0,67,.279,.82,"高音アゴゴ"},Bell,898,.088,.023,.63,4530,.27,.018,1},
    {{"agogo_low",D,"drums",0,68,.36,.86,"低音アゴゴ"},Bell,648,.119,.009,1.08,3290,.33,.024,1},
    {{"cabasa",D,"drums",0,69,.227,.61,"カバサ"},Scrape,2680,.058,.09,8.9,7650,1.26,.049,11},
    {{"maracas",D,"drums",0,70,.197,.67,"マラカス"},Shaker,710,.062,-.041,11.8,6330,1.39,.048,9},
    {{"whistle_short",D,"drums",0,71,.193,.64,"短いホイッスル"},Whistle,2190,.071,-.13,4.1,4740,.11,.063,1},
    {{"whistle_long",D,"drums",0,72,.493,.56,"長いホイッスル"},Whistle,1850,.194,-.084,16.2,3080,.15,.178,1},
    {{"guiro_short",D,"drums",0,73,.294,.93,"ギロ・ショート"},Scrape,1320,.066,.21,2.3,3310,.97,.082,8},
    {{"guiro_long",D,"drums",0,74,.628,.78,"ギロ・ロング"},Scrape,944,.21,-.16,18.9,2880,1.02,.207,31},
    {{"claves",D,"drums",0,75,.13,.82,"クラベス"},Wood,2230,.026,.028,.82,5800,.17,.009,1},
    {{"wood_high",D,"drums",0,76,.159,.87,"高音ウッドブロック"},Wood,864,.042,.081,1.04,3910,.35,.017,1},
    {{"wood_low",D,"drums",0,77,.201,.89,"低音ウッドブロック"},Wood,564,.059,.066,1.32,2690,.43,.025,1},
    {{"cuica_mute",D,"drums",0,78,.219,.77,"クイーカ・ミュート"},Whistle,824,.072,.72,2.76,1470,.18,.036,1},
    {{"cuica_open",D,"drums",0,79,.38,.75,"クイーカ・オープン"},Whistle,562,.147,-.52,7.5,921,.23,.061,1},
    {{"triangle_mute",D,"drums",0,80,.176,.57,"トライアングル・ミュート"},Triangle,3420,.034,0,.75,7830,.16,.013,1},
    {{"triangle_open",D,"drums",0,81,1.41,.49,"トライアングル・オープン"},Triangle,2960,.518,0,1.34,9310,.083,.031,1},
    {{"electro_snare",D,"drums",0,40,.29,.89,"電子スネア"},Snare,248,.081,.56,.82,6710,1.27,.058,1},
    {{"deep_tom",D,"drums",0,41,.68,1.19,"ロータム"},Head,76,.202,.48,2.13,1270,.41,.034,1},
    {{"high_bongo",D,"drums",0,60,.211,.96,"高音ボンゴ"},Shell,363,.052,.4,.74,2890,.63,.018,1},
    {{"low_conga",D,"drums",0,64,.45,1.07,"低音コンガ"},Shell,143,.136,.11,1.61,1140,.6,.037,1},
    {{"sub_kick",D,"drums",0,36,.98,1.23,"サブキック"},Electronic,43,.31,3.04,.77,4380,.26,.008,1},
    {{"analog_snare",D,"drums",0,38,.42,.87,"アナログスネア"},Snare,161,.096,.35,.96,3690,1.69,.106,2},
    {{"metal_hat",D,"drums",0,42,.181,.63,"メタルハット"},Jingle,4630,.042,0,.59,9740,1.42,.018,4},
    {{"glitch_tick",D,"drums",0,37,.126,.64,"デジタルクリック"},Electronic,1150,.019,1.93,.54,7170,.57,.01,3},
    {{"surdo",D,"drums",0,35,.91,1.15,"スルド"},Head,68,.257,.096,5.46,840,.52,.042,1},
    {{"riq",D,"drums",0,54,.44,.79,"リク"},Jingle,810,.118,.074,1.94,4710,.81,.046,4},
    {{"djembe",D,"drums",0,63,.45,.96,"ジャンベ"},Shell,142,.116,.54,.95,1620,1.03,.024,1},
    {{"tapan",D,"drums",0,41,.96,1.18,"タパン"},Head,82,.198,.072,2.83,3110,.93,.022,2},
    {{"castanets",D,"drums",0,85,.187,.82,"カスタネット"},Wood,1520,.032,.06,1.03,4760,.78,.023,2},
    {{"cajon",D,"drums",0,38,.34,.89,"カホン"},Snare,123,.096,.13,1.62,2330,1.23,.047,1}
};
// clang-format on
class Percussion final : public Voice {
    const Design& spec;
    Modes shell;
    Air dust;
    double ring, impact = 1, impact_loss, slide, slide_loss, bend_span;
    double next_contact = 0, click = 0;
    int strikes = 0;

    // The skin or bar sets the initial pitch. Set the ring time before
    // adding any modes so that all partials share the same damping change.
    double acoustic_body(std::string_view id) {
        struct Body {
            std::string_view name;
            double hz, seconds;
        };
        static constexpr Body measured[] = {
            {"concert_kick", 81, .154}, {"rack_tom", 112, .124}, {"floor_tom", 91, .153},
            {"low_bongo", 252, .077}, {"high_bongo", 302, .076}, {"open_conga", 166, .099},
            {"low_conga", 140, .12}, {"mute_conga", 176, .055}, {"cajon", 84, .052},
            {"agogo_low", 997, .14}, {"agogo_high", 1960, .08}, {"cowbell", 460, .061},
            {"wood_low", 1225, .064}, {"wood_high", 1680, .049}, {"claves", 2160, .044},
            {"tambourine", 2710, .15}, {"triangle_open", 3890, .335},
            {"triangle_mute", 3560, .049}, {"vibraslap", 926, .18}, {"crash", 2010, .39},
        };
        for (auto& body : measured) {
            if (id == body.name) {
                ring = body.seconds * (.93 + velocity * .11);
                return body.hz;
            }
        }
        return spec.body;
    }

    void excite(double f) {
        auto hit = [&](double ratio, double gain, double decay) {
            shell.add(ratio * f, gain, ring * decay, rng.bipolar() * .5, .23 * rng.bipolar());
        };
        switch (spec.surface) {
        case Head:
            hit(1, 1., 1.);
            hit(1.61, .32, .51);
            hit(2.12, .23, .37);
            hit(2.94, .145, .19);
            hit(3.54, .119, .24);
            hit(5.16, .061, .25);
            break;
        case Snare:
            hit(1, .74, 1.);
            hit(1.43, .52, .58);
            hit(2.19, .25, .46);
            hit(3.73, .14, .31);
            for (int i = 0; i < 8; ++i)
                hit(6.1 + i * 1.44, .041, .42 + .29 * rng.bipolar());
            break;
        case Bronze:
        case Jingle: {
            int n = spec.surface == Bronze ? 43 : 19;
            for (int i = 0; i < n; ++i) {
                double ratio = 1. + (double(i) + .31 * rng.bipolar()) * (13700. - f) / (n * f);
                hit(ratio, .25 / std::sqrt(ratio), (.74 + .53 * rng.bipolar()) / std::sqrt(ratio));
            }
            if (spec.surface == Jingle && f < 1700)
                hit(.23, .47, .86);
            break;
        }
        case Bell:
            hit(1, .82, 1);
            hit(1.49, .66, .91);
            hit(2.6, .29, .48);
            hit(3.39, .37, .37);
            hit(5.17, .21, .23);
            hit(7.08, .09, .28);
            break;
        case Shell:
            hit(1, .92, 1);
            hit(1.54, .29, .71);
            hit(1.96, .26, .57);
            hit(2.42, .18, .31);
            hit(3.29, .16, .14);
            hit(4.83, .13, .23);
            shell.add(spec.noise_hz * .71, .17, ring * .33, .13);
            break;
        case Wood:
            hit(1, .83, 1);
            hit(2.34, .46, .53);
            hit(3.52, .27, .41);
            hit(5.13, .155, .31);
            break;
        case Shaker:
        case Scrape:
            hit(1, .18, .94);
            hit(1.83, .16, .94);
            hit(2.73, .11, .91);
            hit(3.17, .094, .87);
            hit(4.72, .12, .82);
            break;
        case Whistle:
            hit(1, .91, 1.);
            hit(2.017, .181, .73);
            hit(3.088, .069, .51);
            break;
        case Triangle:
            for (double ratio : {1., 1.04, 1.69, 2.11, 2.39, 3.14, 4.22, 4.43})
                hit(ratio, .52 / std::sqrt(ratio), 1.44 / ratio);
            break;
        case Electronic:
            hit(1, 1., 1.);
            hit(2, .15, .78);
            hit(3, .085, .34);
            break;
        }
    }

  public:
    explicit Percussion(const Trigger& t)
        : Voice(t), spec(kit[t.part.sound->variant]), shell(rate),
          ring(spec.ring * (.93 + velocity * .11)), impact_loss(exp_decay(spec.noise_s, rate)),
          slide(spec.bend), slide_loss(exp_decay(spec.bend > 1 ? .013 : .034, rate)),
          bend_span(1. + std::max(0., spec.bend)) {
        double center = t.score.acoustic() ? acoustic_body(spec.sound.name) : spec.body;
        if (t.stroke.active)
            ring *= 1. - .13 * t.stroke.repeat + .19 * t.stroke.tone;
        excite(center * (.91 + .18 * tone));
        shell.reserve_pitch(bend_span + .013);
        dust.tune(spec.noise_hz * (1. + .49 * t.stroke.tone), .88, rate);
        if (spec.strikes > 1)
            impact_loss = exp_decay(spec.noise_s / std::sqrt(double(spec.strikes)), rate);
    }
    void mix(Frame* dst, int count, const Values&) override {
        for (int i = 0; i < count; ++i, ++age) {
            if (strikes < spec.strikes && age >= next_contact) {
                impact = strikes == 0 ? 1. : .64 + .29 * rng.bipolar();
                click = 1.;
                ++strikes;
                next_contact +=
                    rate * (.011 + spec.noise_s * .81 / spec.strikes) * (.81 + .44 * rng.bipolar());
            }
            if (slide != 0 || spec.surface == Whistle) {
                double flutter = spec.surface == Whistle ? .012 * sin_cycles(22. * age / rate) : 0.;
                shell.bend_pitch(1. + slide + flutter);
                slide *= slide_loss;
                if (std::abs(slide) < 1.e-6)
                    slide = 0;
            }
            Frame x = shell.next();
            double noise = dust.sample(rng.bipolar()) * spec.noise * (impact + .17 * click);
            if (spec.surface == Scrape || spec.surface == Wood || spec.surface == Shaker)
                x = x * (.41 + .57 * impact + .29 * click);
            if (spec.surface == Electronic)
                x = {bend(1.36 * x.l), bend(1.36 * x.r)};
            click *= .981;
            impact *= impact_loss;
            double gain = smooth(age / (rate * spec.attack_ms * .001));
            gain *= smooth((life - 1 - age) / (.024 * rate));
            if (age >= gate)
                gain *= smooth(double(life - 1 - age) / (life - gate));
            dst[i] += Frame{x.l + noise, x.r + noise} * (gain * level * pressure());
        }
    }
};
} // namespace
void append_drums(std::vector<Instrument>& out) {
    append_family(out, kit);
}
std::unique_ptr<Voice> percussion_voice(const Trigger& t) {
    return std::make_unique<Percussion>(t);
}
} // namespace lac

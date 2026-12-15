#include "factory.hpp"
#include "designs.hpp"
#include <algorithm>
#include <string_view>

namespace lac {
namespace factory {
constexpr const char* groups[] = {"keys",  "bass",     "lead", "pad",     "pluck",  "motion", "bell",
                                  "choir", "ensemble", "folk", "texture", "effect", "scene"};

Obj adsr(double a, double d, double s, double r) {
    return {{"attack", a}, {"decay", d}, {"sustain", s}, {"release", r}};
}
struct PatchBuilder {
    const Design& d;
    Obj options, amp, env, lfo1, lfo2;
    const char* mode = "lp12";
    double resonance = .2, level = .86, noise = 0;
    Arr routes;
    bool named(std::string_view id) const { return d.name == id; }
    void route(const char* from, const char* to, double amount) {
        routes.emplace_back(Obj{{"from", from}, {"to", to}, {"amount", amount}});
    }
    void spread(int voices, double detune, double chorus) {
        options["unison"] = voices;
        options["detune"] = detune;
        options["chorus"] = chorus;
    }
    void oscillator_bus() {
        double width = named("chip_flute") ? .25 : .36;
        double octave = named("impact")        ? -24
                        : named("sunbird")     ? 24
                        : named("call_signal") ? 12
                        : named("pulse_taiko") ? -12
                                               : 0;
        options["osc"] = Arr{Obj{{"wave", d.wave},
                                 {"semi", octave},
                                 {"wave_to", d.target},
                                 {"level", level},
                                 {"pulse", width}},
                             Obj{{"wave", d.modulator},
                                 {"level", d.mix},
                                 {"semi", std::clamp(d.semitones + octave, -36., 36.)},
                                 {"pulse", .22}}};
        options["ring"] = d.ring;
        options["fm"] = d.fm;
        options["amp"] = amp;
        options["env"] = env;
        options["noise"] = noise;
        options["filter"] =
            Obj{{"mode", mode}, {"cutoff", d.cutoff}, {"env", d.sweep}, {"resonance", resonance}};
        options["lfo1"] = lfo1;
        options["lfo2"] = lfo2;
        options["routes"] = std::move(routes);
    }
    void scenery() {
        // The two modulator paths give pitched cues a contour, and shape
        // the noise bed independently for the environmental sounds.
        amp = adsr(d.time, .54, .79, 1.3);
        env = adsr(d.time * 1.3, .8, .4, 1.3);
        lfo1 = {{"shape", "random"}, {"hz", 23}, {"delay", 0}};
        lfo2 = {{"hz", .36}};
        mode = "bp";
        level = .06;
        noise = .74;
        route("lfo1", "level", .16);
        route("lfo2", "cutoff", .47);
        switch (d.program) {
        case 121:
            route("lfo1", "cutoff", .06);
            break;
        case 122:
            mode = "lp24";
            route("lfo2", "level", .72);
            break;
        case 123:
            mode = "lp12";
            level = .83;
            noise = .014;
            lfo1 = {{"shape", "sine"}, {"hz", 7.6}, {"delay", 0}};
            route("lfo1", "pitch", 4.3);
            route("lfo1", "level", .72);
            route("env", "pitch", 11);
            route("lfo2", "pitch", 6);
            break;
        case 124:
            level = .85;
            noise = .007;
            lfo1 = {{"shape", "square"}, {"hz", 11.4}, {"delay", 0}};
            lfo2 = {{"shape", "square"}, {"hz", 1.25}};
            route("lfo2", "level", 1);
            route("lfo1", "pitch", .87);
            break;
        case 125:
            mode = "lp12";
            level = .53;
            lfo1 = {{"shape", "saw"}, {"hz", 13}, {"delay", 0}};
            route("lfo1", "level", .79);
            route("lfo1", "cutoff", 1.4);
            break;
        case 126:
            lfo2 = {{"shape", "random"}, {"hz", 39}};
            route("lfo2", "level", .76);
            route("lfo1", "pan", .63);
            break;
        case 127:
            mode = "lp24";
            level = .89;
            amp = adsr(.002, .98, 0, .67);
            env = adsr(.002, .18, 0, .1);
            route("env", "pitch", 5);
            options["drive"] = .68;
            break;
        case 96:
            mode = "hp";
            route("lfo1", "pan", .49);
            route("lfo1", "ring", .54);
            break;
        default:
            resonance = .82;
            route("lfo2", "pan", .86);
            route("lfo2", "pitch", 1.8);
            break;
        }
    }
    void strike() {
        mode = "lp12";
        amp = adsr(.003, d.time, 0, d.time * .72);
        env = adsr(.002, d.time * .55, 0, .14);
        route("env", "fm", .92);
        if (named("inverse_metal")) {
            amp = adsr(d.time, .25, .17, .11);
            env = adsr(d.time, .3, .19, .16);
            noise = .77;
            mode = "hp";
            route("env", "morph", .78);
        } else if (named("fret_scrape")) {
            noise = .48;
            mode = "bp";
            route("env", "pitch", -11);
        } else {
            double fall = named("water_drop") ? -14 : named("ray") ? 34 : named("pulse_taiko") ? 8 : 17;
            route("env", "pitch", fall);
            noise = named("relay_click") ? .37 : named("pulse_taiko") ? .13 : .014;
        }
    }
    void held() {
        const double t = d.time;
        amp = adsr(t, 1.4, .84, 1.94);
        env = adsr(t * 2.7, 1.6, .43, 1.2);
        spread(3, 9, .27);
        options["morph"] = .31;
        route("lfo2", "morph", .32);
        route("env", "morph", .26);
        route("lfo1", "pitch", .052);
        route("lfo2", "pan", .21);
        if (d.section == Choir) {
            mode = "vowel";
            resonance = .61;
            noise = .028;
            options["macro1"] = named("ee_duo")        ? .51
                                : named("crystal_eh")  ? .24
                                : named("velvet_oh")   ? .76
                                : named("oo_cloud")    ? .98
                                : named("radio_mouth") ? .4
                                                       : 0.;
            spread(named("robot_call") ? 1 : 3, 5, .2);
            amp = adsr(t, .65, .86, .72);
            if (named("radio_mouth"))
                route("lfo1", "ring", .43);
        } else if (d.section == Texture) {
            mode = named("star_map") ? "notch" : named("mica") ? "hp" : "bp";
            lfo2 = {{"beats", named("long_echo") ? .75 : 5.}};
            noise = named("reed_dust") ? .14 : .027;
            resonance = .55;
            route("lfo2", "cutoff", 1.21);
            route("lfo2", "level", named("long_echo") ? .87 : .27);
            route("random", "pan", .32);
            route("lfo1", "ring", .15);
        } else if (d.section == Ensemble) {
            spread(5, 11, .19);
            amp = named("hit_section") ? adsr(t, .41, .04, .17) : adsr(t, .51, .71, .59);
            env = adsr(t * 1.25, .49, .28, .5);
            route("env", "detune", 8);
        } else {
            route("lfo2", "pulse", .13);
            if (named("slow_sweep")) {
                mode = "lp24";
                resonance = .59;
            }
        }
    }
    void wire() {
        double t = d.time;
        env = adsr(.003, .29, .07, .18);
        route("macro1", "cutoff", d.section == Choir ? .15 : 1.64);
        route("macro2", "morph", .92);
        route("velocity", "ring", .05);
        switch (d.section) {
        case Keys:
            amp = adsr(.006, t, named("glass_organ") ? .83 : .31, .29);
            env = adsr(.004, t * .46, .1, .14);
            route("env", "morph", .64);
            route("env", "fm", .49);
            route("lfo2", "pitch", named("worn_tape") ? .21 : .022);
            route("lfo1", "level", .08);
            options["chorus"] = .23;
            break;
        case Bass:
            amp = adsr(named("bowed_sub") ? .13 : .004, t, .64, .16);
            env = adsr(.005, t, .13, .12);
            mode = "lp24";
            resonance = named("acid_line") ? .89 : .39;
            options["drive"] = named("fuzz_cube") ? .88 : .35;
            options["glide_ms"] = named("wire_fret") ? 94 : 26;
            route("env", "morph", .74);
            route("lfo2", "pulse", .13);
            route("env", "pitch", named("piston") ? 2.1 : .13);
            break;
        case Lead:
            amp = adsr(.012, t, .82, .26);
            env = adsr(.024, t, .33, .22);
            options["glide_ms"] = named("copper_slide") ? 162 : 49;
            options["morph"] = .14;
            route("lfo1", "pitch", named("chip_flute") ? .035 : .16);
            route("lfo2", "morph", .37);
            route("env", "morph", .51);
            route("lfo1", "pulse", .093);
            if (named("night_whistle"))
                noise = .009;
            if (named("blue_neon"))
                spread(3, 13, .36);
            break;
        case Motion:
            amp = adsr(.012, .34, .89, .24);
            lfo1 = {{"beats", t},
                    {"shape", named("spark_grid")   ? "random"
                              : named("relay_gate") ? "square"
                              : named("drop_gate")  ? "saw"
                                                    : "sine"},
                    {"delay", 0}};
            lfo2 = {{"beats", t * 3}, {"shape", "triangle"}};
            route("lfo1", "level", .86);
            route("lfo1", "cutoff", 1.68);
            route("lfo2", "pan", .58);
            route("lfo2", "morph", .74);
            route("lfo1", "ring", .19);
            resonance = .57;
            break;
        case Folk:
            if (d.program == 109 || d.program == 111 || d.program == 77 || d.program == 69) {
                amp = adsr(t * .34, .33, .81, .38);
                env = adsr(t, .27, .23, .39);
                noise = .04;
                route("lfo1", "pitch", .19);
                route("env", "morph", .76);
                route("lfo2", "pulse", .13);
                route("lfo1", "level", .08);
                break;
            }
            [[fallthrough]];
        case Pluck:
        case Bell:
            amp = adsr(.002, t, d.section == Pluck ? .064 : .024, t * .79);
            env = adsr(.002, t * .31, 0, .31);
            route("env", "morph", d.section == Bell ? .36 : .83);
            route("env", "fm", d.section == Bell ? .88 : .46);
            route("env", "pitch", d.section == Pluck ? .22 : .027);
            route("lfo1", "level", d.section == Bell ? .095 : .022);
            if (d.section == Bell)
                options["chorus"] = .16;
            break;
        case Pad:
        case Choir:
        case Texture:
        case Ensemble:
            held();
            break;
        case Scene:
            scenery();
            break;
        case Effect:
            strike();
            break;
        }
        oscillator_bus();
    }
    explicit PatchBuilder(const Design& design) : d(design) { wire(); }
};
} // namespace factory

const std::map<std::string, PatchLabel>& patch_labels() {
    static const auto labels = [] {
        // Keep the original MIDI program for the first bank.
        std::map<std::string, PatchLabel> table = {{"init", {"初期パッチ", "lead", 81}},
                                                   {"atlas_pad", {"大地のパッド", "pad", 81}},
                                                   {"aurora", {"オーロラ", "texture", 81}},
                                                   {"bass_round", {"丸いベース", "bass", 81}},
                                                   {"bass_wire", {"硬いベース", "bass", 81}},
                                                   {"bit_lead", {"ビットリード", "lead", 81}},
                                                   {"brass_stab", {"ブラススタブ", "ensemble", 81}},
                                                   {"choir", {"合唱パッド", "choir", 81}},
                                                   {"clockwork", {"時計仕掛け", "motion", 81}},
                                                   {"fm_glass", {"FMグラス", "bell", 81}},
                                                   {"fm_keys", {"FM鍵盤", "keys", 81}},
                                                   {"mist", {"霧", "texture", 81}},
                                                   {"ribbon", {"リボンリード", "lead", 81}},
                                                   {"soft_pluck", {"柔らかな撥弦", "pluck", 81}},
                                                   {"tremolo", {"トレモロ", "motion", 81}}};
        for (const auto& d : factory::designs)
            table.emplace(d.name, PatchLabel{d.label, factory::groups[d.section], d.program});
        return table;
    }();
    return labels;
}
void add_designs(Obj& bank) {
    for (const auto& d : factory::designs)
        bank.emplace(d.name, factory::PatchBuilder(d).options);
}
} // namespace lac

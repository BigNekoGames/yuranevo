#include "library.hpp"
#include "composition.hpp"

namespace lac {
const std::vector<Instrument>& instruments() {
    using K = Kind;
    static const std::vector<Instrument> all = [] {
        std::vector<Instrument> base = {
            {"piano", K::Piano, "keys", 0, -1, .61, .74, "ピアノ"},
            {"felt", K::Felt, "keys", 0, -1, .82, .79, "フェルトピアノ"},
            {"tines", K::Tines, "keys", 4, -1, .56, .80, "エレピ"},
            {"organ", K::Organ, "keys", 16, -1, .14, .61, "オルガン"},
            {"vibes", K::Vibes, "mallet", 11, -1, 1.25, .74, "ビブラフォン"},
            {"marimba", K::Marimba, "mallet", 12, -1, .36, .87, "マリンバ"},
            {"celesta", K::Celesta, "mallet", 8, -1, 1.16, .62, "チェレスタ"},
            {"nylon", K::Nylon, "plucked", 24, -1, .44, .88, "ナイロンギター"},
            {"harp", K::Harp, "plucked", 46, -1, 1.12, .77, "ハープ"},
            {"upright", K::Upright, "plucked", 32, -1, .26, .97, "ウッドベース"},
            {"pizzicato", K::Pizz, "plucked", 45, -1, .32, .84, "ピチカート"},
            {"strings", K::Strings, "bowed", 48, -1, .81, .60, "弦楽合奏"},
            {"cello", K::Cello, "bowed", 42, -1, .39, .62, "チェロ"},
            {"flute", K::Flute, "wind", 73, -1, .23, .72, "フルート"},
            {"clarinet", K::Clarinet, "wind", 71, -1, .20, .66, "クラリネット"},
            {"brass", K::Brass, "wind", 60, -1, .29, .55, "ブラス"},
            {"pad", K::Pad, "synth", 89, -1, 1.8, .64, "ソフトパッド"},
            {"lead", K::Lead, "synth", 81, -1, .24, .55, "リード"},
            {"pulse", K::Pulse, "synth", 80, -1, .10, .58, "パルス"},
            {"sub", K::Sub, "synth", 38, -1, .16, .99, "サブベース"},
            {"synth", K::Synth, "patch", 81, -1, .33, .82, "シンセサイザー"},
            {"koto", K::Koto, "plucked", 107, -1, .82, .79, "箏"},
            {"oud", K::Oud, "plucked", 24, -1, .30, .87, "ウード"},
            {"sitar", K::Sitar, "plucked", 104, -1, 1.17, .76, "シタール"},
            {"erhu", K::Erhu, "bowed", 110, -1, .30, .59, "二胡"},
            {"bamboo", K::Bamboo, "wind", 77, -1, .38, .79, "竹笛"},
            {"panpipe", K::Panpipe, "wind", 75, -1, .26, .73, "パンパイプ"},
            {"duduk", K::Duduk, "wind", 68, -1, .36, .69, "ドゥドゥク"},
            {"kalimba", K::Kalimba, "mallet", 10, -1, .61, .81, "カリンバ"},
            {"bonang", K::Bonang, "mallet", 14, -1, 1.41, .70, "ボナン"},
            {"kick", K::Kick, "drums", 0, 36, .49, 1.42, "キック"},
            {"snare", K::Snare, "drums", 0, 38, .36, 1.02, "スネア"},
            {"hat", K::Hat, "drums", 0, 42, .14, .63, "ハイハット"},
            {"open_hat", K::OpenHat, "drums", 0, 46, .53, .58, "オープンハット"},
            {"shaker", K::Shaker, "drums", 0, 82, .17, .56, "シェイカー"},
            {"rim", K::Rim, "drums", 0, 37, .14, .77, "リム"},
            {"clap", K::Clap, "drums", 0, 39, .29, .89, "クラップ"},
            {"ride", K::Ride, "drums", 0, 51, 1.25, .55, "ライド"},
            {"tom", K::Tom, "drums", 0, 45, .49, 1.05, "タム"},
            {"brush", K::Brush, "drums", 0, 40, .33, .84, "ブラシ"},
            {"taiko", K::Taiko, "drums", 0, 41, 1.00, 1.19, "太鼓"},
            {"tabla", K::Tabla, "drums", 0, 60, .51, 1.02, "タブラ"},
            {"frame_drum", K::FrameDrum, "drums", 0, 64, .47, 1.04, "フレームドラム"},
            {"lute", K::Lute, "plucked", 24, -1, 0.4, 0.78, "リュート"},
            {"lyre", K::Lyre, "plucked", 46, -1, 0.95, 0.8, "リラ"},
            {"shamisen", K::Shamisen, "plucked", 106, -1, 0.38, 0.74, "三味線"},
            {"kora", K::Kora, "plucked", 46, -1, 0.86, 0.83, "コラ"},
            {"harpsichord", K::Harpsichord, "keys", 6, -1, 0.19, 0.54, "チェンバロ"},
            {"santur", K::Santur, "mallet", 15, -1, 1.28, 0.74, "サントゥール"},
            {"gamba", K::Gamba, "bowed", 42, -1, 0.44, 0.67, "ヴィオラ・ダ・ガンバ"},
            {"ney", K::Ney, "wind", 77, -1, 0.31, 0.77, "ネイ"},
            {"sho", K::Sho, "wind", 22, -1, 0.55, 0.55, "笙"},
            {"ocarina", K::Ocarina, "wind", 79, -1, 0.21, 0.86, "オカリナ"},
            {"udu", K::Udu, "drums", 0, 64, 0.65, 1.18, "ウドゥ"},
            {"darbuka", K::Darbuka, "drums", 0, 60, 0.36, 1.03, "ダルブッカ"},
            {"vox_solo", K::VoxSolo, "voice", 53, -1, 0.29, 0.91, "合成声・独唱"},
            {"vox_air", K::VoxAir, "voice", 54, -1, 0.68, 0.84, "合成声・息声"},
            {"vox_machine", K::VoxMachine, "voice", 85, -1, 0.19, 0.76, "合成声・機械声"}};
        append_orchestra(base);
        append_metals(base);
        append_guitars(base);
        append_keys(base);
        append_drums(base);
        return base;
    }();
    return all;
}

const std::vector<Pattern>& patterns() {
    static const std::vector<Pattern> all = {
        {"hold", "harmony", "Sustained, close voice-led chords"},
        {"shuffle", "harmony", "Swung eighth chords"},
        {"chops", "harmony", "Short sixteenth-note cuts"},
        {"skank", "harmony", "Clipped offbeat chords"},
        {"partido", "harmony", "Syncopated two-bar guitar"},
        {"montuno", "harmony", "Alternating two-bar piano accents"},
        {"tresillo", "harmony", "Three plus three plus two eighths"},
        {"jig_step", "harmony", "Two dotted quarter pulses in 6/8"},
        {"rasgueo", "harmony", "Rolled chords with a rapid upstroke"},
        {"interlock", "harmony", "Interlocking offbeat guitar"},
        {"comp", "harmony", "Syncopated piano stabs, four beats"},
        {"bossa", "harmony", "Anticipated chord rhythm, eight beats"},
        {"waltz", "harmony", "Beats two and three, three beats"},
        {"arp", "harmony", "Alternating eighth-note arpeggio"},
        {"ripple", "harmony", "Sixteenth-note broken chords"},
        {"strum", "harmony", "Staggered down and up strokes"},
        {"power", "harmony", "Root and fifth with muted syncopations"},
        {"stabs", "harmony", "Short chord answers on a 3+3+2 grid"},
        {"root", "bass", "Held root or slash bass"},
        {"bass", "bass", "Root and fifth with a pickup"},
        {"walk", "bass", "Quarter notes with a chromatic approach"},
        {"ostinato", "bass", "Pulsating octave and fifth figure"},
        {"pedal", "bass", "Repeated low note with a fifth pickup"},
        {"push", "bass", "Anticipated root, fifth and octave"},
        {"four", "drums", "On each quarter"},
        {"backbeat", "drums", "Beats two and four"},
        {"offbeat", "drums", "On each upbeat eighth"},
        {"eighths", "drums", "Alternating accented eighths"},
        {"sixteenths", "drums", "Graded sixteenths"},
        {"skip", "drums", "Syncopated kick, four beats"},
        {"clave", "drums", "Five strokes, eight beats"},
        {"swing_ride", "drums", "Jazz ride, four beats; set score swing to 1 for triplets"},
        {"brushes", "drums", "Backbeat with ghost strokes"}};
    return all;
}
Json catalog() {
    Arr sounds, rhythms;
    for (const auto& s : instruments()) {
        Obj entry{{"id", s.name},
                  {"label_ja", s.label},
                  {"family", s.family},
                  {"drum", s.drum()},
                  {"release_s", s.release}};
        entry[s.drum() ? "midi_key" : "gm_program_0"] = s.drum() ? s.key : s.program;
        entry["expression"] = expression_keys(s);
        sounds.emplace_back(std::move(entry));
    }
    for (const auto& p : patterns())
        rhythms.emplace_back(Obj{{"id", p.name}, {"type", p.type}, {"description", p.description}});
    return Obj{{"instruments", std::move(sounds)},
               {"patterns", std::move(rhythms)},
               {"articulations", Arr{"normal", "short", "accent", "mute", "tenuto"}},
               {"sample_rates", Arr{44100, 48000, 96000}},
               {"score_version", 1},
               {"composer", composer_catalog()},
               {"inserts", insert_catalog()},
               {"expression", expression_catalog()},
               {"temperament", tuning_catalog()},
               {"synth", patch_catalog()}};
}
} // namespace lac

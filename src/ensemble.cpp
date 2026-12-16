#include "writing.hpp"

namespace lac::writer {
namespace {
struct Trio {
    const char *lead, *chords, *bass;
};
// The base trio is listed in styles.hpp. Keep the registers and roles
// compatible across swaps, especially the voice and plucked-string styles.
// clang-format off
const std::map<std::string_view, std::pair<Trio, Trio>> alternatives = {
    {"chamber", {{"oboe","harp","cello"}, {"viola","piano","contrabass"}}},
    {"waltz",   {{"accordion","nylon","upright"}, {"violin","harp","cello"}}},
    {"silk",    {{"xiao","guzheng","gamba"}, {"erhu","koto","pizzicato"}}},
    {"sand",    {{"duduk","santur","lute"}, {"ney","qanun","cello"}}},
    {"river",   {{"panpipe","kalimba","fretless"}, {"bamboo","balafon","round_bass"}}},
    {"folk",    {{"tin_whistle","mandolin","upright"}, {"violin","twelve_string","round_bass"}}},
    {"jazz",    {{"muted_trumpet","piano","upright"}, {"alto_sax","jazz_guitar","fretless"}}},
    {"bossa",   {{"soprano_sax","nylon","fretless"}, {"flute","tines","round_bass"}}},
    {"odd",     {{"soprano_sax","tines","upright"}, {"marimba","clavinet","round_bass"}}},
    {"rock",    {{"fuzz_guitar","muted_guitar","round_bass"}, {"drive_guitar","rock_organ","pick_bass"}}},
    {"lofi",    {{"jazz_guitar","felt","upright"}, {"vibes","radio_tines","fretless"}}},
    {"electro", {{"edge_sync","mist","acid_line"}, {"bit_lead","fm_keys","bass_wire"}}},
    {"club",    {{"beacon","poly_cloud","rubber"}, {"blue_neon","velvet_ep","bass_round"}}},
    {"chip",    {{"bit_lead","pulse","sub"}, {"pulse","pixel_bell","rubber"}}},
    {"ambient", {{"glass_harp","aurora","hush_bass"}, {"ocarina","rain_veil","bowed_sub"}}},
    {"vocal",   {{"vox_air","felt","upright"}, {"vox_machine","fm_keys","bass_round"}}},
};
// clang-format on
} // namespace

void choose_band(Brief& b) {
    auto rng = stream(b.arrangement_seed, 431, 0);
    b.band = b.fields.has("ensemble") ? int(b.fields.num("ensemble", 0, 0, 2, true))
                                     : b.arrangement_heat.ordered(rng, 3);
    if (!b.band)
        return;
    const auto& pair = alternatives.at(b.style.id);
    const auto& trio = b.band == 1 ? pair.first : pair.second;
    if (!b.fields.has("lead"))
        b.lead = find_sound(trio.lead, "/ensemble");
    b.style.harmony = trio.chords;
    b.style.bass = trio.bass;
}

// Select a two-bar texture, then vary the answer without losing the pulse.
// The cues remain symbolic so a chord edit still rewrites the accompaniment.
void texture(const Brief& b, int bar, double energy, std::string& chords, std::string& bass) {
    if (energy < .28)
        return;
    auto rng = stream(b.arrangement_seed, 443, bar / 2);
    int phrase = b.arrangement_heat.pick(rng, {0, 1, 1, 2, 2, 2});
    bool answer = bar % 2 != 0;
    std::string_view style = b.style.id;
    bool latin = style == "bossa", triple = style == "waltz";
    bool slow = style == "ambient" || style == "silk" || style == "chamber";
    bool walking = style == "jazz" || style == "odd";
    if (style == "rock" && (bar == 0 || phrase == 0 || phrase == 3 || phrase == 5)) {
        chords = "power";
        bass = "pedal";
        return;
    }
    if (phrase == 0)
        return;
    if (phrase == 1) {
        chords = answer ? "arp" : "hold";
        bass = answer && !slow ? "bass" : "root";
    } else if (phrase == 2) {
        chords = "base";
        bass = walking ? "walk" : slow || triple ? "root" : "bass";
    } else if (phrase == 3) {
        bass = answer ? "root" : walking ? "walk" : "bass";
        if (!latin && !triple)
            chords = answer ? "base" : "arp";
    } else if (phrase == 4) {
        if (!latin && !triple && !slow)
            chords = energy > .55 && !walking ? "strum" : "comp";
        bass = walking ? "walk" : slow || energy < .5 ? "root" : "ostinato";
    } else {
        chords = answer || latin || triple ? "base" : slow || walking ? "hold" : "ripple";
        if (!slow && !triple)
            bass = answer ? "bass" : "root";
    }
    if (b.style.bar == 4 && !slow && !walking) {
        if (phrase == 3 && answer)
            bass = "push";
        if (phrase == 4 && !answer && !latin)
            chords = "stabs";
    }
    if (slow && energy < .45)
        bass = "root";
    if (triple)
        bass = "root";
}
} // namespace lac::writer

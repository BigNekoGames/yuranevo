#pragma once
#include <map>
#include <string>
#include <vector>

namespace lac::writer {
// A palette supplies the melody. Harmony uses a compatible progression and
// can be replaced in full by the brief. Scale steps are semitones from root.
struct Palette {
    std::vector<int> steps;
    bool minor;
};
// clang-format off
inline const std::map<std::string,Palette> palettes={
    {"major",           {{0,2,4,5,7,9,11},false}},
    {"minor",           {{0,2,3,5,7,8,10},true}},
    {"dorian",          {{0,2,3,5,7,9,10},true}},
    {"phrygian",        {{0,1,3,5,7,8,10},true}},
    {"lydian",          {{0,2,4,6,7,9,11},false}},
    {"mixolydian",      {{0,2,4,5,7,9,10},false}},
    {"harmonic_minor",  {{0,2,3,5,7,8,11},true}},
    {"melodic_minor",   {{0,2,3,5,7,9,11},true}},
    {"pentatonic",      {{0,2,4,7,9},false}},
    {"minor_pentatonic",{{0,3,5,7,10},true}},
    {"blues",           {{0,3,5,6,7,10},true}},
    {"whole_tone",      {{0,2,4,6,8,10},false}},
    {"octatonic",       {{0,2,3,5,6,8,9,11},true}},
    {"lantern",         {{0,1,5,7,10},true}},
    {"dusk",            {{0,2,3,7,8},true}},
    {"oasis",           {{0,1,4,5,7,8,10},false}},
};

struct Style {
    const char *id,*label,*scale;
    double bpm,bar,swing;
    const char *lead,*harmony,*pattern,*bass,*line,*low,*mid,*high;
    int pulses; // High percussion hits per bar
};
inline constexpr Style styles[]={
    // id           label             scale      bpm  bar  swing       melody          chords            pattern   bass          bass line  drums
    {"chamber",  "小室内楽",     "harmonic_minor", 94, 4,   0, "violin",       "harpsichord",    "arp",    "gamba",        "root",    "",          "",             "",           0},
    {"waltz",    "古いワルツ",   "major",         131, 3,   0, "clarinet",     "felt",           "waltz",  "pizzicato",    "root",    "brush",     "",             "shaker",     3},
    {"silk",     "風と撥弦",     "dusk",           84, 4,   0, "shakuhachi",   "koto",           "arp",    "lyre",         "root",    "taiko",     "wood_high",    "shaker",     5},
    {"sand",     "砂の七拍子",   "oasis",         108, 3.5, 0, "ney",          "oud",            "arp",    "gamba",        "root",    "udu",       "darbuka",      "riq",        5},
    {"river",    "川辺の合奏",   "pentatonic",    112, 4, .17, "bansuri",      "kora",           "ripple", "upright",      "bass",    "djembe",    "high_bongo",   "cabasa",     7},
    {"folk",     "アコースティック","mixolydian", 104, 4, .12, "harmonica",    "steel_guitar",   "strum",  "fretless",     "bass",    "cajon",     "clap",         "tambourine", 4},
    {"jazz",     "夜のスイング", "dorian",        128, 4, .83, "tenor_sax",    "tines",          "comp",   "upright",      "walk",    "concert_kick","brush",       "ride",       6},
    {"bossa",    "海辺のボサ",   "major",         124, 4, .08, "flute",        "nylon",          "bossa",  "upright",      "bass",    "kick",      "rim",          "shaker",     8},
    {"odd",      "五拍子の散歩", "lydian",        119, 5,   0, "vibes",        "reed_piano",     "arp",    "fretless",     "walk",    "floor_tom", "rim",          "ride_bell",  7},
    {"rock",     "ガレージ",     "blues",         137, 4, .03, "drive_guitar", "clean_guitar",   "strum",  "pick_bass",    "ostinato","kick",      "snare",        "hat",        8},
    {"lofi",     "深夜の鍵盤",   "minor_pentatonic",79,4, .44, "felt",         "velvet_ep",      "comp",   "round_bass",   "bass",    "sub_kick",  "analog_snare", "pedal_hat",  7},
    {"electro",  "エレクトロ",   "minor",         116, 4,   0, "blue_neon",    "poly_cloud",     "hold",   "rubber",       "ostinato","kick",      "electro_snare","metal_hat",  6},
    {"club",     "四つ打ち",     "dorian",        126, 4,   0, "edge_sync",    "dawn_mist",      "comp",   "acid_line",    "ostinato","sub_kick",  "clap",         "open_hat",   4},
    {"chip",     "チップチューン","major",        152, 4,   0, "chip_flute",   "paper_harp",     "ripple", "two_floors",   "bass",    "kick",      "glitch_tick",  "hat",        8},
    {"ambient",  "遠景",         "pentatonic",     68, 4,   0, "wine_glass",   "amber",          "hold",   "bowed_sub",    "root",    "",          "",             "",           0},
    {"vocal",    "ことばのない歌","minor",         98, 4, .09, "vox_solo",     "river_keys",     "arp",    "hush_bass",    "bass",    "kick",      "brush",        "cabasa",     5},
};
// Suggested attacks in sixteenth notes. Even bars answer the first bar.
// The density control keeps the first and central notes, then opens space.
struct Rhythm { std::vector<int> call,answer; };
inline const std::map<std::string,Rhythm> phrases={
    {"chamber", {{0,2,4,7,8,10,12,14},   {0,3,4,6,8,12,14}}},
    {"waltz",   {{0,3,4,6,8,10},         {0,2,4,6,9,10}}},
    {"silk",    {{0,3,6,8,12,13},        {2,4,7,8,12}}},
    {"sand",    {{0,2,3,4,7,8,10,12},    {0,2,4,5,6,8,11,12}}},
    {"river",   {{0,3,4,6,8,10,12,15},   {0,2,5,6,8,11,14}}},
    {"folk",    {{0,2,4,6,10,12,14},     {0,4,6,8,12,14}}},
    {"jazz",    {{2,4,6,8,10,12,14},     {0,2,6,8,10,14}}},
    {"bossa",   {{0,3,6,8,10,11,14},     {0,3,4,7,9,12,14}}},
    {"odd",     {{0,3,4,6,9,12,14,16,18},{0,2,4,6,8,10,14,16}}},
    {"rock",    {{0,2,3,6,8,10,12,15},   {0,2,4,7,8,11,14}}},
    {"lofi",    {{0,2,5,6,9,10,14},      {2,4,6,10,12,13}}},
    {"electro", {{0,2,3,5,8,10,11,14},   {0,3,6,8,10,12,15}}},
    {"club",    {{2,3,6,7,10,11,14,15},  {0,2,4,6,9,10,12,14}}},
    {"chip",    {{0,1,2,4,6,7,8,10,12,14},{0,1,2,3,4,6,8,9,11,12,15}}},
    {"ambient", {{0,4,6,10},             {2,6,8,12}}},
    {"vocal",   {{0,3,4,6,8,10,14},      {0,2,4,6,9,12}}},
};
// clang-format on
} // namespace lac::writer

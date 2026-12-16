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
    {"blues",     {{"tenor_sax", "saloon_piano", "pick_bass"}, {"drive_guitar", "jazz_guitar", "round_bass"}}},
    {"funk",      {{"muted_guitar", "drawbar_soul", "pop_bass"}, {"trumpet", "clean_guitar", "slap_bass"}}},
    {"reggae",    {{"harmonica", "organ", "fretless"}, {"trumpet", "muted_guitar", "round_bass"}}},
    {"ska",       {{"trumpet", "organ", "upright"}, {"tenor_sax", "clean_guitar", "fretless"}}},
    {"samba",     {{"alto_sax", "steel_guitar", "fretless"}, {"bandoneon", "piano", "round_bass"}}},
    {"salsa",     {{"trombone", "bright_grand", "fretless"}, {"flute", "tines", "round_bass"}}},
    {"tango",     {{"violin", "accordion", "upright"}, {"cello", "bright_grand", "pizzicato"}}},
    {"jig",       {{"violin", "mandolin", "cello"}, {"accordion", "nylon", "contrabass"}}},
    {"baroque",   {{"oboe", "lute", "cello"}, {"recorder", "clavichord", "contrabass"}}},
    {"gospel",    {{"tenor_sax", "drawbar_soul", "fretless"}, {"piano", "organ", "upright"}}},
    {"flamenco",  {{"violin", "nylon", "upright"}, {"flute", "twelve_string", "pizzicato"}}},
    {"highlife",  {{"trumpet", "clean_guitar", "fretless"}, {"alto_sax", "jazz_guitar", "pick_bass"}}},
    {"dnb",       {{"blue_neon", "fm_keys", "acid_line"}, {"bit_lead", "dawn_mist", "bass_wire"}}},
    {"trap",      {{"soft_pluck", "fm_keys", "sub"}, {"hollow_prayer", "river_keys", "hush_bass"}}},
    {"metal",     {{"pinch_harmonic", "drive_guitar", "pick_bass"}, {"fuzz_guitar", "clean_guitar", "round_bass"}}},
    {"minimal",   {{"vibes", "harp", "pizzicato"}, {"clarinet", "felt", "gamba"}}},
    {"gagaku",        {{"duduk", "sho", "koto"}, {"ney", "sho", "gamba"}}},
    {"minyo",         {{"shamisen", "koto", "gamba"}, {"shakuhachi", "shamisen", "upright"}}},
    {"okinawa",       {{"shamisen", "koto", "gamba"}, {"shakuhachi", "shamisen", "upright"}}},
    {"gamelan",       {{"saron", "bonang", "gender"}, {"ranat", "gender", "saron"}}},
    {"hindustani",    {{"sitar", "veena", "gamba"}, {"veena", "sitar", "upright"}}},
    {"arabesque",     {{"duduk", "qanun", "lute"}, {"ney", "qanun", "cello"}}},
    {"klezmer",       {{"duduk", "accordion", "lute"}, {"clarinet", "qanun", "cello"}}},
    {"balkan",        {{"duduk", "bouzouki", "lute"}, {"clarinet", "qanun", "cello"}}},
    {"bluegrass",     {{"tin_whistle", "mandolin", "upright"}, {"banjo", "twelve_string", "round_bass"}}},
    {"country",       {{"tin_whistle", "nylon", "upright"}, {"steel_guitar", "twelve_string", "round_bass"}}},
    {"celtic_reel",   {{"accordion", "bouzouki", "cello"}, {"violin", "nylon", "contrabass"}}},
    {"calypso",       {{"harmonica", "ukulele", "fretless"}, {"steel_pan", "muted_guitar", "round_bass"}}},
    {"cumbia",        {{"trombone", "nylon", "fretless"}, {"accordion", "tines", "round_bass"}}},
    {"merengue",      {{"trombone", "bright_grand", "fretless"}, {"accordion", "tines", "round_bass"}}},
    {"afrobeat",      {{"trumpet", "clean_guitar", "fretless"}, {"tenor_sax", "jazz_guitar", "pick_bass"}}},
    {"afro_cuban",    {{"muted_trumpet", "tines", "upright"}, {"trumpet", "jazz_guitar", "fretless"}}},
    {"ragtime",       {{"muted_trumpet", "bright_grand", "upright"}, {"saloon_piano", "jazz_guitar", "fretless"}}},
    {"bebop",         {{"muted_trumpet", "piano", "upright"}, {"alto_sax", "jazz_guitar", "fretless"}}},
    {"cool_jazz",     {{"alto_sax", "vibes", "upright"}, {"muted_trumpet", "jazz_guitar", "fretless"}}},
    {"jazz_fusion",   {{"muted_guitar", "tines", "pop_bass"}, {"soprano_sax", "clean_guitar", "slap_bass"}}},
    {"acid_jazz",     {{"muted_guitar", "drawbar_soul", "pop_bass"}, {"tenor_sax", "clean_guitar", "slap_bass"}}},
    {"soul",          {{"tenor_sax", "reed_piano", "fretless"}, {"tenor_sax", "organ", "upright"}}},
    {"neo_soul",      {{"jazz_guitar", "jazz_guitar", "upright"}, {"tines", "radio_tines", "fretless"}}},
    {"disco",         {{"muted_guitar", "muted_guitar", "pop_bass"}, {"violin", "clean_guitar", "slap_bass"}}},
    {"punk",          {{"fuzz_guitar", "fuzz_guitar", "round_bass"}, {"drive_guitar", "rock_organ", "pick_bass"}}},
    {"prog_rock",     {{"fuzz_guitar", "rock_organ", "round_bass"}, {"drive_guitar", "muted_guitar", "pick_bass"}}},
    {"surf_rock",     {{"fuzz_guitar", "jazz_guitar", "round_bass"}, {"clean_guitar", "rock_organ", "pick_bass"}}},
    {"shoegaze",      {{"drive_guitar", "twelve_string", "round_bass"}, {"fuzz_guitar", "rock_organ", "pick_bass"}}},
    {"post_rock",     {{"fuzz_guitar", "piano", "round_bass"}, {"clean_guitar", "rock_organ", "pick_bass"}}},
    {"grunge",        {{"fuzz_guitar", "drive_guitar", "round_bass"}, {"fuzz_guitar", "rock_organ", "pick_bass"}}},
    {"rockabilly",    {{"tenor_sax", "steel_guitar", "pick_bass"}, {"clean_guitar", "jazz_guitar", "round_bass"}}},
    {"city_pop",      {{"muted_guitar", "tines", "pop_bass"}, {"alto_sax", "clean_guitar", "slap_bass"}}},
    {"jpop",          {{"tin_whistle", "clean_guitar", "upright"}, {"bright_grand", "twelve_string", "round_bass"}}},
    {"synthpop",      {{"edge_sync", "fm_keys", "acid_line"}, {"blue_neon", "mist", "bass_wire"}}},
    {"hiphop",        {{"jazz_guitar", "felt", "upright"}, {"jazz_guitar", "radio_tines", "fretless"}}},
    {"trip_hop",      {{"jazz_guitar", "velvet_ep", "upright"}, {"crystal_eh", "radio_tines", "fretless"}}},
    {"deep_house",    {{"beacon", "poly_cloud", "rubber"}, {"fm_keys", "velvet_ep", "bass_round"}}},
    {"acid_house",    {{"beacon", "poly_cloud", "rubber"}, {"acid_line", "velvet_ep", "bass_round"}}},
    {"techno",        {{"beacon", "edge_sync", "rubber"}, {"piston", "velvet_ep", "bass_round"}}},
    {"trance",        {{"beacon", "dawn_mist", "rubber"}, {"beacon", "velvet_ep", "bass_round"}}},
    {"dubstep",       {{"edge_sync", "edge_sync", "acid_line"}, {"fuzz_cube", "fm_keys", "bass_wire"}}},
    {"uk_garage",     {{"beacon", "velvet_ep", "rubber"}, {"fm_keys", "velvet_ep", "bass_round"}}},
    {"synthwave",     {{"edge_sync", "dawn_mist", "acid_line"}, {"lighthouse", "fm_keys", "bass_wire"}}},
    {"idm",           {{"edge_sync", "soft_pluck", "acid_line"}, {"fm_glass", "fm_keys", "bass_wire"}}},
    {"nocturne",      {{"accordion", "felt", "upright"}, {"piano", "harp", "cello"}}},
    {"sarabande",     {{"oboe", "harpsichord", "cello"}, {"viola", "clavichord", "contrabass"}}},
    {"chamber_canon", {{"oboe", "harp", "cello"}, {"violin", "clavichord", "contrabass"}}},
    {"cinematic",     {{"oboe", "chamber_strings", "cello"}, {"horn", "piano", "contrabass"}}},
    {"chaconne",        {{"violin", "lute", "cello"}, {"oboe", "clavichord", "contrabass"}}},
    {"passacaglia",     {{"violin", "lute", "cello"}, {"recorder", "clavichord", "contrabass"}}},
    {"minuet",          {{"clarinet", "nylon", "upright"}, {"accordion", "harp", "cello"}}},
    {"mazurka",         {{"clarinet", "nylon", "upright"}, {"accordion", "harp", "cello"}}},
    {"polonaise",       {{"viola", "harpsichord", "cello"}, {"oboe", "clavichord", "contrabass"}}},
    {"musette",         {{"clarinet", "nylon", "upright"}, {"violin", "harp", "cello"}}},
    {"siciliana",       {{"tin_whistle", "mandolin", "cello"}, {"violin", "nylon", "contrabass"}}},
    {"pavane",          {{"violin", "lute", "cello"}, {"oboe", "clavichord", "contrabass"}}},
    {"march",           {{"horn", "chamber_strings", "cello"}, {"oboe", "piano", "contrabass"}}},
    {"bolero",          {{"bandoneon", "accordion", "upright"}, {"violin", "bright_grand", "pizzicato"}}},
    {"milonga",         {{"bandoneon", "accordion", "upright"}, {"violin", "bright_grand", "pizzicato"}}},
    {"fado",            {{"nylon", "nylon", "upright"}, {"violin", "twelve_string", "pizzicato"}}},
    {"swing_musette",   {{"tenor_sax", "piano", "upright"}, {"muted_trumpet", "jazz_guitar", "fretless"}}},
    {"stride",          {{"muted_trumpet", "bright_grand", "upright"}, {"vibes", "jazz_guitar", "fretless"}}},
    {"boogie",          {{"harmonica", "saloon_piano", "pick_bass"}, {"tenor_sax", "jazz_guitar", "round_bass"}}},
    {"hard_bop",        {{"tenor_sax", "piano", "upright"}, {"muted_trumpet", "jazz_guitar", "fretless"}}},
    {"modal_jazz",      {{"tenor_sax", "piano", "upright"}, {"muted_trumpet", "jazz_guitar", "fretless"}}},
    {"jazz_waltz",      {{"clarinet", "nylon", "upright"}, {"accordion", "harp", "cello"}}},
    {"big_band",        {{"tenor_sax", "piano", "upright"}, {"muted_trumpet", "jazz_guitar", "fretless"}}},
    {"smooth_jazz",     {{"muted_guitar", "tines", "pop_bass"}, {"trumpet", "clean_guitar", "slap_bass"}}},
    {"delta_blues",     {{"harmonica", "saloon_piano", "pick_bass"}, {"tenor_sax", "jazz_guitar", "round_bass"}}},
    {"electric_blues",  {{"harmonica", "saloon_piano", "pick_bass"}, {"tenor_sax", "jazz_guitar", "round_bass"}}},
    {"swing_revival",   {{"tenor_sax", "piano", "upright"}, {"muted_trumpet", "jazz_guitar", "fretless"}}},
    {"latin_jazz",      {{"trumpet", "bright_grand", "fretless"}, {"trombone", "tines", "round_bass"}}},
    {"hard_rock",       {{"fuzz_guitar", "muted_guitar", "round_bass"}, {"muted_guitar", "rock_organ", "pick_bass"}}},
    {"thrash",          {{"pinch_harmonic", "drive_guitar", "pick_bass"}, {"fuzz_guitar", "clean_guitar", "round_bass"}}},
    {"doom",            {{"drive_guitar", "drive_guitar", "pick_bass"}, {"pinch_harmonic", "clean_guitar", "round_bass"}}},
    {"power_metal",     {{"pinch_harmonic", "drive_guitar", "pick_bass"}, {"fuzz_guitar", "clean_guitar", "round_bass"}}},
    {"funk_rock",       {{"drive_guitar", "muted_guitar", "round_bass"}, {"fuzz_guitar", "rock_organ", "pick_bass"}}},
    {"math_rock",       {{"drive_guitar", "rock_organ", "round_bass"}, {"fuzz_guitar", "muted_guitar", "pick_bass"}}},
    {"dream_pop",       {{"fuzz_guitar", "twelve_string", "round_bass"}, {"drive_guitar", "rock_organ", "pick_bass"}}},
    {"tremolo_surf",    {{"fuzz_guitar", "jazz_guitar", "round_bass"}, {"muted_guitar", "rock_organ", "pick_bass"}}},
    {"honky_tonk",      {{"steel_guitar", "nylon", "upright"}, {"tin_whistle", "twelve_string", "round_bass"}}},
    {"western_swing",   {{"steel_guitar", "nylon", "upright"}, {"tin_whistle", "twelve_string", "round_bass"}}},
    {"hawaiian",        {{"steel_pan", "ukulele", "fretless"}, {"harmonica", "muted_guitar", "round_bass"}}},
    {"choro",           {{"alto_sax", "steel_guitar", "fretless"}, {"bandoneon", "piano", "round_bass"}}},
    {"mambo",           {{"trombone", "bright_grand", "fretless"}, {"flute", "tines", "round_bass"}}},
    {"cha_cha",         {{"trumpet", "bright_grand", "fretless"}, {"trombone", "tines", "round_bass"}}},
    {"bachata",         {{"accordion", "nylon", "fretless"}, {"trombone", "tines", "round_bass"}}},
    {"reggaeton",       {{"jazz_guitar", "felt", "upright"}, {"music_box", "radio_tines", "fretless"}}},
    {"dub",             {{"tenor_sax", "organ", "fretless"}, {"trumpet", "muted_guitar", "round_bass"}}},
    {"dancehall",       {{"tenor_sax", "organ", "fretless"}, {"harmonica", "muted_guitar", "round_bass"}}},
    {"drill",           {{"fm_glass", "fm_keys", "sub"}, {"soft_pluck", "river_keys", "hush_bass"}}},
    {"breakbeat",       {{"blue_neon", "fm_keys", "acid_line"}, {"bit_lead", "dawn_mist", "bass_wire"}}},
    {"jungle",          {{"edge_sync", "fm_keys", "acid_line"}, {"blue_neon", "dawn_mist", "bass_wire"}}},
    {"electro_swing",   {{"tenor_sax", "piano", "upright"}, {"muted_trumpet", "jazz_guitar", "fretless"}}},
    {"minimal_techno",  {{"piston", "edge_sync", "rubber"}, {"beacon", "velvet_ep", "bass_round"}}},
    {"ambient_house",   {{"fm_keys", "poly_cloud", "rubber"}, {"beacon", "velvet_ep", "bass_round"}}},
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

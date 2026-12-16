#include "writing.hpp"

namespace lac::writer {
namespace {
// Positions in sixteenth notes. Each row is a coordinated kick / snare
// figure. We hold a groove over a phrase, not a fresh roll at every hit.
struct Beat {
    std::vector<int> low, mid;
};
using Book = std::vector<Beat>;
// clang-format off
const Book backbeat = {
    {{0,6,8,11}, {4,12}}, {{0,3,8,10,14}, {4,12}},
    {{0,7,10}, {4,11,12}}, {{0,3,6,10}, {8}},
    {{0,6,9,11,14}, {4,12,15}}, {{0,2,7,8,14}, {4,10,12}},
};
const Book swing = {
    {{0,10}, {4,12}}, {{0,8}, {4,10,12}}, {{0,6}, {4,12,14}},
    {{0,14}, {6,12}}, {{0,4,8,12}, {4,10}}, {{0,8,14}, {2,6,12}},
};
const Book dance = {
    {{0,4,8,12}, {4,12}}, {{0,4,8,12}, {4,11,12}},
    {{0,4,8,12}, {4,12,15}}, {{0,4,8,12}, {4,7,12}},
};
const Book latin = {
    {{0,6,8,14}, {0,6,12}}, {{0,6,8}, {4,10,14}},
    {{0,8,14}, {2,6,12}}, {{0,6,8,14}, {4,8,14}},
};
const Book hand = {
    {{0,8}, {3,6,12}}, {{0,6,10}, {3,8,14}}, {{0,10}, {4,7,12}},
    {{0,6,12}, {2,8,11}}, {{0,8,14}, {3,7,10}},
};
const Book seven = {
    {{0,8}, {4,10}}, {{0,6}, {3,8,12}}, {{0,4,8}, {6,12}}, {{0,6,10}, {4,8,12}},
};
const Book five = {
    {{0,12}, {4,10,16}}, {{0,8,16}, {4,12,18}}, {{0,6,12}, {4,10,16}},
    {{0,8,12}, {6,14,18}},
};
const Book three = {{{0},{}}, {{0,10},{}}, {{0,8},{}}, {{0,6},{}}};
// clang-format on

const Book& groove_book(std::string_view style) {
    static const std::map<std::string_view,Book> extra = {
        {"blues",     {{{0,8}, {4,12}}, {{0,6,8,14}, {4,10,12}}, {{0,2,8,10}, {4,12}}}},
        {"funk",      {{{0,3,6,10}, {4,12}}, {{0,6,9,11}, {4,7,12}}, {{0,3,8,11}, {4,12,14}}}},
        {"reggae",    {{{8}, {8}}, {{8}, {8,14}}, {{8}, {6,8}}}},
        {"ska",       {{{0,8}, {4,12}}, {{0,6,8}, {4,12,14}}, {{0,4,8,12}, {4,12}}}},
        {"samba",     {{{4,8,12}, {0,3,6,11}}, {{4,12}, {3,6,9,14}}, {{0,4,10,12}, {0,3,6,10,14}}}},
        {"salsa",     {{{6,7,14}, {0,6,12}}, {{3,6,11,14}, {4,8}}, {{6,12,14}, {4,8}}}},
        {"tango",     {{{0,6,12}, {3,10}}, {{0,6,12}, {8,14}}, {{0,6,8,12}, {3,11,14}}}},
        {"jig",       {{{0,6}, {4,8}}, {{0,6,8}, {4,10}}, {{0,4,6}, {2,10}}}},
        {"gospel",    {{{0,8,11}, {4,12}}, {{0,6,8,10}, {4,12,14}}, {{0,3,8,14}, {4,12}}}},
        {"flamenco",  {{{0,6,8,12}, {3,10}}, {{0,6,12}, {3,8,14}}, {{0,8,12}, {3,6,10}}}},
        {"highlife",  {{{0,8,10}, {3,6,9,12}}, {{0,6,8,14}, {3,9,11}}, {{0,3,8}, {6,10,13}}}},
        {"dnb",       {{{0,10}, {4,12}}, {{0,3,10}, {4,11,12}}, {{0,6,10}, {4,7,12}}}},
        {"trap",      {{{0,6,11}, {8}}, {{0,3,10,15}, {8}}, {{0,7,10,13}, {8}}}},
        {"metal",     {{{0,1,2,6,8,9,10}, {4,12}}, {{0,2,3,7,8,9,10,14}, {4,12}}, {{0,1,2,3,8,10,11,15}, {4,12}}}},
        {"gagaku",        {{{0}, {8}}, {{0,8}, {4}}}},
        {"minyo",         {{{0,8}, {4,12}}, {{0,6,12}, {2,8}}}},
        {"okinawa",       {{{0,6,8}, {4,14}}, {{0,8,12}, {4,10}}}},
        {"gamelan",       {{{0,8}, {4,12}}, {{0,12}, {4,8}}}},
        {"hindustani",    {{{0,6,10}, {4,9,12}}, {{0,3,8}, {6,11,14}}}},
        {"arabesque",     {{{0,8}, {2,6,12}}, {{0,6,8}, {2,4,14}}}},
        {"klezmer",       {{{0,8}, {4,12}}, {{0,6,8,10}, {4,12,14}}}},
        {"balkan",        {{{0,4,8}, {2,6,10}}, {{0,8}, {4,6,10,12}}}},
        {"bluegrass",     {{{0,8}, {4,12}}, {{0,8,14}, {4,6,12}}}},
        {"country",       {{{0,8,10}, {4,12}}, {{0,6,8}, {4,12,14}}}},
        {"celtic_reel",   {{{0,8}, {4,12}}, {{0,6,8,12}, {4,10}}}},
        {"calypso",       {{{0,6,10}, {4,8,12}}, {{0,8,14}, {2,6,9}}}},
        {"cumbia",        {{{0,8}, {2,6,10,14}}, {{0,6,8}, {2,10,12,14}}}},
        {"merengue",      {{{0,4,8,12}, {2,6,10,14}}, {{0,4,8,12}, {2,7,11,14}}}},
        {"afrobeat",      {{{0,3,8,11}, {6,9,14}}, {{0,6,10}, {3,7,12,14}}}},
        {"afro_cuban",    {{{0,6,14}, {4,8}}, {{6,7,14}, {0,6,12}}}},
        {"ragtime",       {{{0,8}, {4,12}}, {{0,4,8,12}, {6,14}}}},
        {"bebop",         {{{0,10}, {4,12}}, {{0,6,14}, {4,10,12}}}},
        {"cool_jazz",     {{{0,10}, {4,12}}, {{0,8}, {6,14}}}},
        {"jazz_fusion",   {{{0,3,6,10}, {4,12}}, {{0,7,8,11,14}, {4,10,12}}}},
        {"acid_jazz",     {{{0,3,6,10}, {4,12}}, {{0,6,11}, {4,9,12,14}}}},
        {"soul",          {{{0,8,11}, {4,12}}, {{0,3,8,10}, {4,12,14}}}},
        {"neo_soul",      {{{0,7,11}, {4,12}}, {{0,3,9,11}, {4,12}}}},
        {"disco",         {{{0,4,8,12}, {4,12}}, {{0,4,8,12}, {4,12,14}}}},
        {"punk",          {{{0,2,6,8,10}, {4,12}}, {{0,3,8,10}, {4,12,14}}}},
        {"prog_rock",     {{{0,6,9,14}, {4,12,16}}, {{0,3,7,10,13,16}, {4,8,14}}}},
        {"surf_rock",     {{{0,6,8}, {4,12}}, {{0,8,11,14}, {4,12}}}},
        {"shoegaze",      {{{0,8}, {4,12}}, {{0,3,8}, {4,10,12}}}},
        {"post_rock",     {{{0,8,10}, {4,14}}, {{0,6,11}, {4,12}}}},
        {"grunge",        {{{0,3,7,8}, {4,12}}, {{0,6,9,14}, {4,12}}}},
        {"rockabilly",    {{{0,8}, {4,12}}, {{0,4,8,12}, {4,10,12}}}},
        {"city_pop",      {{{0,6,8,11}, {4,12}}, {{0,3,6,8,14}, {4,10,12}}}},
        {"jpop",          {{{0,6,8,10}, {4,12}}, {{0,3,7,8,14}, {4,12}}}},
        {"synthpop",      {{{0,4,8,12}, {4,12}}, {{0,6,8,12}, {4,12,14}}}},
        {"hiphop",        {{{0,3,8,11}, {4,12}}, {{0,6,9,10}, {4,12,14}}}},
        {"trip_hop",      {{{0,6,9}, {4,12}}, {{0,3,8,11}, {4,12}}}},
        {"deep_house",    {{{0,4,8,12}, {4,12}}, {{0,4,8,12}, {4,11,12}}}},
        {"acid_house",    {{{0,4,8,12}, {4,12}}, {{0,4,8,12}, {4,7,12}}}},
        {"techno",        {{{0,4,8,12}, {4,12}}, {{0,4,8,12}, {4,12,15}}}},
        {"trance",        {{{0,4,8,12}, {4,12}}, {{0,4,8,12}, {4,12,14}}}},
        {"dubstep",       {{{0,6,11}, {8}}, {{0,3,9,13}, {8}}}},
        {"uk_garage",     {{{0,10}, {4,12}}, {{0,6,9,14}, {4,11,12}}}},
        {"synthwave",     {{{0,8,10}, {4,12}}, {{0,6,8,14}, {4,12}}}},
        {"idm",           {{{0,7,10,13}, {4,9,14}}, {{0,3,6,11,15}, {5,8,12}}}},
        {"cinematic",     {{{0,8}, {14}}, {{0,6,12}, {10,14}}}},
        {"minuet",          {{{0}, {8}}}},
        {"mazurka",         {{{0,4}, {8}}}},
        {"musette",         {{{0,8}, {4}}}},
        {"siciliana",       {{{0,6}, {4,10}}}},
        {"march",           {{{0,8}, {4,12}}}},
        {"bolero",          {{{0,8}, {4,5,6,12,13,14}}}},
        {"milonga",         {{{0,6,12}, {3,9,14}}}},
        {"fado",            {{{0,8}, {4,12}}}},
        {"swing_musette",   {{{0,4,8,12}, {4,12}}}},
        {"stride",          {{{0,8}, {4,12}}}},
        {"boogie",          {{{0,4,8,12}, {4,12}}}},
        {"hard_bop",        {{{0,6,10}, {4,12,14}}}},
        {"modal_jazz",      {{{0,10}, {6,12}}}},
        {"jazz_waltz",      {{{0,6}, {4,10}}}},
        {"big_band",        {{{0,4,8,12}, {4,12,14}}}},
        {"smooth_jazz",     {{{0,6,8,10}, {4,12}}}},
        {"delta_blues",     {{{0,8}, {4,12}}}},
        {"electric_blues",  {{{0,8,10}, {4,12,14}}}},
        {"swing_revival",   {{{0,8}, {4,12}}}},
        {"latin_jazz",      {{{0,6,7,14}, {0,6,12}}}},
        {"hard_rock",       {{{0,6,8,11}, {4,12}}}},
        {"thrash",          {{{0,1,2,3,6,8,9,10,11,14}, {4,12}}}},
        {"doom",            {{{0,8}, {4,12}}}},
        {"power_metal",     {{{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15}, {4,12}}}},
        {"funk_rock",       {{{0,3,6,10}, {4,11,12}}}},
        {"math_rock",       {{{0,3,9,14}, {6,12,16}}}},
        {"dream_pop",       {{{0,8}, {4,12}}}},
        {"tremolo_surf",    {{{0,6,8,10}, {4,12}}}},
        {"honky_tonk",      {{{0,8}, {4,12}}}},
        {"western_swing",   {{{0,8,10}, {4,12}}}},
        {"hawaiian",        {{{0,8}, {4,14}}}},
        {"choro",           {{{0,4,8,12}, {3,6,11}}}},
        {"mambo",           {{{6,7,14}, {0,6,12}}}},
        {"cha_cha",         {{{0,6,8,14}, {4,8}}}},
        {"bachata",         {{{0,4,8,12}, {2,6,10,14}}}},
        {"reggaeton",       {{{0,4,8,12}, {6,14}}}},
        {"dub",             {{{8}, {8}}}},
        {"dancehall",       {{{0,6,12}, {3,8,14}}}},
        {"drill",           {{{0,6,9,14}, {8}}}},
        {"breakbeat",       {{{0,3,6,10}, {4,7,12}}}},
        {"jungle",          {{{0,3,6,10,11}, {4,7,12,13}}}},
        {"electro_swing",   {{{0,4,8,12}, {4,11,12}}}},
        {"minimal_techno",  {{{0,4,8,12}, {4,12}}}},
        {"ambient_house",   {{{0,4,8,12}, {4,12}}}},
    };
    if (auto it = extra.find(style); it != extra.end()) return it->second;
    if (style == "club") return dance;
    if (style == "jazz") return swing;
    if (style == "bossa") return latin;
    if (style == "silk" || style == "river") return hand;
    if (style == "sand") return seven;
    if (style == "odd") return five;
    if (style == "waltz") return three;
    return backbeat;
}
} // namespace

Arr groove(const Brief& b, int lane) {
    Arr notes;
    const std::string_view style = b.style.id;
    const auto& book = groove_book(style);
    int width = int(b.style.bar * 4);
    const char* lanes[] = {"low", "mid", "high"};
    auto custom = b.grid.find(lanes[lane]);
    auto pulse = stream(b.rhythm_seed, 449, 0);
    int hat = b.rhythm_heat.ordered(pulse, 4);
    for (const auto& section : b.sections) {
        for (int local = 0; local < section.bars; ++local) {
            int bar = section.first + local;
            bool close = bar == b.bars - 1 && !b.loop;
            auto pick = stream(b.rhythm_seed, 457, section.family * 64 + local / 4);
            auto& beat = book[b.rhythm_heat.ordered(pick, int(book.size()))];
            auto& hits = lane == 0 ? beat.low : beat.mid;
            auto rng = stream(b.rhythm_seed, 461 + lane, bar);
            int pickup = width - (unit_random(rng) < .45 ? 2 : 1);
            bool add = unit_random(rng) < b.rhythm_heat.rate(bar % 2 ? .48 : .14);
            for (int k = 0; k < width; ++k) {
                bool play = std::find(hits.begin(), hits.end(), k) != hits.end();
                if (lane == 2) {
                    int rotation = style == "club" ? 2 : hat == 2 ? 1 : 0;
                    play = ((k + width - rotation) * b.style.pulses) % width < b.style.pulses;
                    if (style == "jazz")
                        play = k % 4 == 0 || k % 8 == (hat == 1 ? 2 : 6);
                    if (hat == 3 && k % 4 == 0 && style != "club")
                        play = true;
                }
                if (style == "salsa" && lane == 1)
                    play = bar % 2 ? k == 4 || k == 8 : k == 0 || k == 6 || k == 12;
                if (style == "ska" && lane == 2)
                    play = k % 4 == 2;
                if (style == "trap" && lane == 2 && bar % 2 && k >= 12)
                    play = true;
                bool ghost = !play && !(style == "salsa" && lane == 1) && add && k == pickup && !(lane == 0 && style == "club");
                if (custom != b.grid.end()) {
                    const auto& positions = custom->second;
                    play = std::binary_search(positions.begin(), positions.end(), k);
                    ghost = false;
                }
                if (close) {
                    play = (lane == 0 && k == 0) || (b.ending == "stop" && k == 2 && lane != 2);
                    ghost = false;
                }
                if (!play && !ghost)
                    continue;
                double v = ghost ? .34 : lane == 0 ? .84 : lane == 1 ? .71 : k % 4 ? .42 : .63;
                notes.emplace_back(Arr{bar * b.style.bar + k * .25, "x", .17, v});
            }
        }
    }
    return notes;
}
} // namespace lac::writer

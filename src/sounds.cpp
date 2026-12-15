#include "sounds.hpp"
#include "factory.hpp"

namespace lac {
Obj Sound::fields() const {
    if (patch)
        return {{"instrument", "synth"}, {"patch", id}};
    return {{"instrument", id}};
}

const std::vector<Sound>& sounds() {
    static const auto bank = []() {
        std::vector<Sound> list;
        for (const auto& s : instruments())
            if (s.kind != Kind::Synth)
                list.push_back(
                    {s.name, s.label, s.family, s.drum(), false, s.drum() ? s.key : s.program});
        for (const auto& [id, label] : patch_labels())
            list.push_back({id, label.label, label.family, false, true, label.program});
        return list;
    }();
    return bank;
}

const Sound& find_sound(const std::string& id, const std::string& path) {
    for (const auto& s : sounds())
        if (s.id == id)
            return s;
    throw Error("sound", path, "Unknown sound. Run lac sounds to list identifiers.");
}
const Sound* midi_sound(bool drum, int address) {
    // Several timbres share an export address. Choose the closest GM
    // family on import, independent of the order of the world instruments.
    static const std::map<int, std::string> kits = {
        {40, "electro_snare"}, {41, "deep_tom"}, {60, "high_bongo"}, {64, "low_conga"}};
    static const std::map<int, std::string> melodic = {
        {10, "music_box"},  {14, "tubular_bell"}, {22, "harmonica"},    {39, "rubber"},
        {60, "horn"},       {62, "sun_brass"},    {63, "mellow_horns"}, {68, "oboe"},
        {77, "shakuhachi"}, {82, "sky_pipe"},     {88, "dawn_mist"},    {91, "velour"},
        {94, "shard"},      {108, "kalimba"},     {111, "double_pipe"}};
    const auto& choices = drum ? kits : melodic;
    if (auto match = choices.find(address); match != choices.end())
        return &find_sound(match->second, "");
    for (const auto& s : sounds())
        if (s.drum == drum && s.address == address)
            return &s;
    return nullptr;
}

namespace {
std::string lower(std::string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z')
            c = char(c + 'a' - 'A');
    return s;
}
} // namespace
Obj search_sounds(const std::string& word) {
    Arr matches;
    auto query = lower(word);
    for (const auto& s : sounds()) {
        const char* kind = s.drum ? "drum" : s.patch ? "patch" : "instrument";
        if (lower(s.id + " " + s.label + " " + s.family + " " + kind).find(query) == std::string::npos)
            continue;
        matches.emplace_back(Obj{{"id", s.id},
                                 {"label_ja", s.label},
                                 {"family", s.family},
                                 {"kind", kind},
                                 {s.drum ? "midi_key" : "gm_program_0", s.address},
                                 {"part", s.fields()}});
    }
    return {{"count", int(matches.size())}, {"sounds", std::move(matches)}};
}
Json audition(const std::string& id) {
    const auto& s = find_sound(id, "/sound");
    auto part = s.fields();
    part["id"] = "solo";
    int root = s.family == "bass" ? 38 : 62;
    part["notes"] =
        s.drum
            ? Arr{Arr{0, "x", .16, .95}, Arr{1, "x", .16, .45},    Arr{1.5, "x", .16, .76},
                  Arr{2, "x", .16, .9},  Arr{2.75, "x", .16, .48}, Arr{3, "x", .16, .83}}
            : Arr{Arr{0, root, .87, .72},      Arr{1, root + 3, .46, .51}, Arr{1.5, root + 7, .43, .75},
                  Arr{2, root + 10, .75, .82}, Arr{3, root + 5, .43, .61}, Arr{3.5, root, 2.37, .88}};
    return Obj{{"version", 1},
               {"title", id},
               {"bpm", 108},
               {"beats", s.drum ? 4 : 6},
               {"tail", 1.2},
               {"seed", 21},
               {"parts", Arr{std::move(part)}}};
}
} // namespace lac

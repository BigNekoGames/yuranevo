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
                bool ghost = !play && add && k == pickup && !(lane == 0 && style == "club");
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

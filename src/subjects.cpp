#include "writing.hpp"

namespace lac::writer {
// A motif is a short cell and a response. Choose the contour before the
// notes are fitted to chords. All motion is measured in scale steps.
std::vector<int> subject_shape(const Brief& b, int family) {
    auto rng = stream(b.melody_seed, 211, family);
    auto draw = [&](int count) { return int(unit_random(rng) * count); };
    std::string_view id = b.style.id;
    bool lyrical = id == "vocal" || id == "silk" || id == "ambient";
    bool riff = id == "rock" || id == "chip" || id == "club";
    int centre = draw(5) - 1 + (family == 1);
    int direction = draw(2) ? 1 : -1;
    int leap = 2 + b.melody_heat.ordered(rng, lyrical ? 2 : 3);
    int neighbor = draw(2) ? 1 : -1;
    // The pedal and hammer-on cells occur more often in riff-based styles.
    // Stepwise cells and a repeated tone are the low-temperature anchors.
    int shape = b.melody_heat.pick(rng, {0, 1, 1, 0, 2, 1, 2, 2});
    if (riff && draw(3) == 0)
        shape = 5 + draw(2);
    std::vector<int> cell;
    switch (shape) {
    case 0: cell = {0, 1, leap, leap - 1}; break;
    case 1: cell = {0, leap, leap - 1, leap - 2}; break;
    case 2: cell = {0, -1, 1, 2, 1}; break;
    case 3: cell = {0, 1, 2, 3, 3 + neighbor}; break;
    case 4: cell = {0, -leap, -1, 0, neighbor}; break;
    case 5: cell = {0, 0, leap, 0, leap + neighbor}; break;
    case 6: cell = {0, neighbor, 0, leap}; break;
    default: cell = {0, 2, 1, 3, 2}; break;
    }
    int pivot = cell.back();
    int step = pivot > 0 ? -1 : pivot < 0 ? 1 : neighbor;
    switch (b.melody_heat.pick(rng, {0, 1, 2, 1, 2})) {
    case 0: cell.insert(cell.end(), {pivot + step, pivot, 0}); break;
    case 1: cell.insert(cell.end(), {pivot, pivot + step, pivot + 2 * step, 0}); break;
    case 2: cell.insert(cell.end(), {1, 1 + neighbor, 1, -1}); break;
    case 3: cell.insert(cell.end(), {pivot + neighbor, 1, 0, -1, 0}); break;
    default: cell.insert(cell.end(), {0, cell[1], cell[2] + neighbor, 0}); break;
    }
    for (int& note : cell)
        note = std::clamp(centre + direction * note, -4, 7);
    return cell;
}

// Draw a rhythmic figure once per family, not once per occurrence. Retain
// the style's accents and vary pickups, pairs and the gap before the reply.
std::vector<int> pulse_grid(const Brief& b, int family, bool answer) {
    const auto& pair = phrases.at(b.style.id);
    auto grid = answer ? pair.answer : pair.call;
    auto rng = stream(b.rhythm_seed, 151, 2 * family + int(answer));
    int width = int(b.style.bar * 4);
    int figure = b.rhythm_heat.pick(rng, {0, 1, 1, 1, 2, 2});
    int step = b.swing > .4 || std::string_view(b.style.id) == "ambient" ? 2 : 1;
    if (figure == 1 || figure == 4)
        grid[0] = grid[0] ? 0 : 2;
    if (figure == 2 || figure == 4)
        grid.push_back(width - step);
    if (figure == 3 && grid.size() > 4)
        grid.pop_back();
    if (figure == 5)
        grid.push_back(width / 2 - step);
    for (size_t i = 1; i < grid.size(); ++i) {
        if (grid[i] % 4 == 0 || unit_random(rng) >= b.rhythm_heat.rate(.34))
            continue;
        grid[i] = std::clamp(grid[i] + (unit_random(rng) < .5 ? -step : step), 1, width - 1);
    }
    std::sort(grid.begin(), grid.end());
    grid.erase(std::unique(grid.begin(), grid.end()), grid.end());
    return grid;
}

std::vector<int> closing_grid(const Brief& b) {
    int half = int(b.style.bar * 2);
    if (!b.modern())
        return {0, half};
    if (b.ending == "hold")
        return {0};
    if (b.ending == "stop")
        return {0, 2};
    if (b.ending == "open")
        return {0, half, half + 2};
    auto rng = stream(b.rhythm_seed, 167, b.bars);
    if (unit_random(rng) < 1. - b.rhythm_heat.rate(.5))
        return {0, half};
    return b.ending == "plagal" ? std::vector<int>{0, 2, half}
                                : std::vector<int>{0, half - 2, half};
}
} // namespace lac::writer

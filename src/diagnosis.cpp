#include "revision.hpp"
#include <set>
#include <tuple>

namespace lac {
namespace {
int bar_at(const std::vector<Bar>& bars, double beat) {
    auto it = std::upper_bound(bars.begin(), bars.end(), beat,
                               [](double t, Bar b) { return t < b.start; });
    return int(it - bars.begin());
}

// A passage is compared at every note onset, ignoring absolute pitch.
// Retain rhythm in quarter-note units. Do not score isolated notes as tunes.
double match(const std::vector<Note>& query, const std::vector<Note>& line, size_t pos) {
    double intervals = 0, rhythm = 0;
    for (size_t i = 1; i < query.size(); ++i) {
        auto& hit = line[pos + i];
        auto& prev = line[pos + i - 1];
        int diff = (hit.midi - prev.midi) - (query[i].midi - query[i - 1].midi);
        intervals += std::max(0., 1. - .4 * std::abs(diff));
        double gap = (hit.at - prev.at) - (query[i].at - query[i - 1].at);
        rhythm += std::max(0., 1. - 2 * std::abs(gap));
    }
    return (.68 * intervals + .32 * rhythm) / double(query.size() - 1);
}
} // namespace

Obj search(const Json& request) {
    Fields f(request, "", {"score", "source", "bars", "library", "limit", "threshold"});
    auto q = compile(f.get("score"));
    auto span = edit::select(f, q.clock.bars(q.beats));
    const auto& line = q.parts[edit::melody(q, f, "source")];
    std::vector<Note> query;
    for (auto& n : line.notes)
        if (span.contains(n.at))
            query.push_back(n);
    if (query.size() < 3 || query.size() > 64)
        throw Error("size", "/bars", "Choose a phrase of 3..64 note attacks");
    size_t limit = size_t(f.num("limit", 10, 1, 100, true));
    double threshold = f.num("threshold", .8, 0, 1);
    const std::string path = "/library";
    auto& library = array(f.get("library"), path, 1, 64);
    struct Hit {
        double similarity, at;
        size_t piece;
        int bar, shift;
        std::string id;
    };
    std::vector<Hit> top;
    size_t scanned = 0;
    for (size_t i = 0; i < library.size(); ++i) {
        Score s;
        try {
            s = compile(library[i]);
        } catch (const Error& e) {
            throw Error(e.code, "/library/" + std::to_string(i) + e.path, e.what());
        }
        auto bars = s.clock.bars(s.beats);
        for (size_t j = 0; j < s.parts.size(); ++j) {
            auto& p = s.parts[j];
            if (p.sound->drum())
                continue;
            for (size_t k = 0; k + query.size() <= p.notes.size(); ++k) {
                if (++scanned > 300000)
                    throw Error("limit", "/library", "Search smaller batches (300000 windows maximum)");
                double value = std::round(match(query, p.notes, k) * 10000) / 10000;
                if (value < threshold || (top.size() == limit && value <= top.back().similarity))
                    continue;
                auto& n = p.notes[k];
                auto it = std::upper_bound(top.begin(), top.end(), value,
                                           [](double v, const Hit& h) { return v > h.similarity; });
                top.insert(it, {value, n.at, i, bar_at(bars, n.at), n.midi - query[0].midi, p.id});
                if (top.size() > limit)
                    top.pop_back();
            }
        }
    }
    Arr matches;
    for (auto& h : top) {
        auto& obj = *library[h.piece].as<Obj>();
        matches.emplace_back(Obj{{"library_index", int(h.piece)}, {"part", h.id}, {"bar", h.bar},
                                 {"title", obj.count("title") ? obj.at("title") : Json("")},
                                 {"beat", h.at}, {"transpose", h.shift}, {"similarity", h.similarity}});
    }
    return {{"matches", std::move(matches)}, {"windows", int(scanned)}, {"notes", int(query.size())}};
}

Obj diagnose(const Json& input) {
    const auto s = compile(input);
    const auto bars = s.clock.bars(s.beats);
    Arr findings;
    int total = 0;
    auto report = [&](Obj item) {
        if (++total <= 128)
            findings.emplace_back(std::move(item));
    };
    struct Attack { double at, end; int key, bar; size_t part; };
    std::vector<Attack> events;
    for (size_t i = 0; i < s.parts.size(); ++i) {
        const auto& p = s.parts[i];
        if (p.sound->drum())
            continue;
        using Token = std::tuple<int, int, int>;
        std::vector<std::vector<Token>> motif(bars.size());
        const Note* previous = nullptr;
        for (auto& n : p.notes) {
            int b = bar_at(bars, n.at);
            int offset = int(std::lround(12 * (n.at - bars[b - 1].start)));
            motif[b - 1].emplace_back(offset, n.midi, int(std::lround(12 * n.gate())));
            if (previous && std::abs(n.midi - previous->midi) > 12 &&
                n.at >= previous->at + previous->gate() - .04 && n.at - previous->at <= 2.)
                report({{"code","wide_leap"}, {"part",p.id}, {"bar",b}, {"beat",n.at},
                        {"semitones",n.midi - previous->midi}});
            events.push_back({n.at, n.at + n.gate(), n.midi, b, i});
            previous = &n;
        }
        for (size_t a = 0; a < bars.size();) {
            size_t b = a + 1;
            while (b < bars.size() && motif[a] == motif[b] &&
                   bars[a].end - bars[a].start == bars[b].end - bars[b].start)
                ++b;
            if (!motif[a].empty() && b - a >= 3)
                report({{"code","repeated_bar"}, {"part",p.id}, {"bar",int(a + 1)}, {"last_bar",int(b)}});
            a = b;
        }
    }
    // Check sustained unisons and semitone rubs only once per pair per bar.
    std::stable_sort(events.begin(), events.end(), [](auto& a, auto& b) { return a.at < b.at; });
    std::vector<Attack> active;
    std::set<std::tuple<int,size_t,size_t>> reported;
    for (auto& n : events) {
        active.erase(std::remove_if(active.begin(), active.end(),
                                    [&](auto& a) { return a.end <= n.at; }), active.end());
        for (auto& a : active) {
            if (n.part == a.part || std::abs(n.key - a.key) > 1 || std::min(a.end,n.end) - n.at < .5)
                continue;
            if (reported.emplace(n.bar, std::min(n.part,a.part), std::max(n.part,a.part)).second)
                report({{"code","register_overlap"}, {"bar",n.bar}, {"beat",n.at},
                        {"part",s.parts[n.part].id}, {"other",s.parts[a.part].id},
                        {"semitones",std::abs(n.key - a.key)}});
        }
        if (n.end - n.at >= .5)
            active.push_back(n);
    }
    return {{"findings", std::move(findings)}, {"total", total}, {"truncated", total > 128},
            {"bars", int(bars.size())}};
}
} // namespace lac

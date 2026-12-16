#include "io.hpp"
#include "sounds.hpp"
#include "smf.hpp"
#include "timing.hpp"
#include "composition.hpp"
#include "revision.hpp"
#include "fields.hpp"
#include <charconv>
#include <chrono>
#include <fstream>
#include <iostream>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#elif defined(__linux__) || defined(__APPLE__)
#include <sys/resource.h>
#endif

namespace lac {
namespace {
using Clock = std::chrono::steady_clock;
using Args = std::vector<std::string>;
double peak_memory() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS info{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &info, sizeof(info)))
        return double(info.PeakWorkingSetSize);
#elif defined(__linux__) || defined(__APPLE__)
    rusage info{};
    if (getrusage(RUSAGE_SELF, &info) == 0) {
#ifdef __APPLE__
        return double(info.ru_maxrss);
#else
        return double(info.ru_maxrss) * 1024.;
#endif
    }
#endif
    return 0;
}
std::string read_score(const std::string& file) {
    std::ifstream stream;
    if (file != "-") {
        stream.open(fs::u8path(file), std::ios::binary);
        if (!stream)
            throw Error("io", "", "Cannot open score: " + file);
    }
    std::istream& input = file == "-" ? std::cin : stream;
    std::string data;
    char block[16384];
    while (input) {
        input.read(block, sizeof(block));
        data.append(block, size_t(input.gcount()));
        if (data.size() > max_input_bytes)
            throw Error("limit", "", "Input exceeds 8 MiB");
    }
    if (!input.eof())
        throw Error("io", "", "Score read failed");
    return data;
}
[[noreturn]] void usage(const char* message) {
    throw Error("usage", "", message);
}

Obj compare_scores(const Args& args) {
    if (args.size() == 3 && args[2] == "-") {
        auto input = parse(read_score("-"));
        Fields pair(input, "", {"left", "right"});
        return similarity(pair.get("left"), pair.get("right"));
    }
    if (args.size() != 4 || (args[2] == "-" && args[3] == "-"))
        usage("Use compare LEFT RIGHT or compare - with a left/right object");
    auto left = parse(read_score(args[2]));
    auto right = parse(read_score(args[3]));
    return similarity(left, right);
}

Obj make_candidates(const Args& args) {
    if (args.size() < 3 || args.size() % 2 != 1)
        usage("Use candidates BRIEF [--count 2..12] [--vary DOMAIN] [-o bundle.json]");
    int count = 0;
    std::string vary;
    fs::path destination;
    for (size_t i = 3; i < args.size(); i += 2) {
        const auto& item = args[i + 1];
        if (item.empty())
            usage("Empty argument");
        if (args[i] == "--count" && !count) {
            auto end = item.data() + item.size();
            auto parsed = std::from_chars(item.data(), end, count);
            if (parsed.ec != std::errc{} || parsed.ptr != end || count < 2 || count > 12)
                usage("Use --count 2..12");
        } else if (args[i] == "--vary" && vary.empty())
            vary = item;
        else if (args[i] == "-o" && destination.empty())
            destination = fs::u8path(item);
        else
            usage("Invalid or duplicate candidates flag");
    }
    auto result = candidates(parse(read_score(args[2])), count ? count : 4,
                             vary.empty() ? "all" : vary);
    if (!destination.empty()) {
        auto data = Json(result).dump() + "\n";
        Output file(destination);
        file.write(data.data(), data.size());
        file.commit();
        result.erase("candidates");
        result["file"] = destination.u8string();
    }
    return result;
}

Obj dispatch(const Args& args) {
    auto cmd = args.size() < 2 ? "help" : args[1];
    if ((cmd == "--version" || cmd == "version") && args.size() == 2)
        return {{"score_version", 1}, {"output", "WAV PCM24 stereo"}};
    if (cmd == "help" || cmd == "--help" || cmd == "-h") {
        return {{"commands",
                 Arr{"lac --version", "lac catalog", "lac sounds [WORD]",
                     "lac audition SOUND -o preview.wav", "lac patch PRESET", "lac gesture NAME",
                     "lac tuning SYSTEM [ROOT]", "lac styles", "lac compose BRIEF [-o score.json]",
                     "lac candidates BRIEF [--count 2..12] [--vary all|melody|harmony|rhythm|arrangement|temperature] [-o bundle.json]",
                     "lac compare LEFT RIGHT", "lac compare -", "lac diagnose SCORE", "lac search REQUEST",
                     "lac revise REQUEST [-o score.json]",
                     "lac import INPUT.mid [-o score.json]", "lac validate SCORE",
                     "lac arrange SCORE [-o expanded.json]",
                     "lac fit SCORE (--seconds S | --frames N --fps RATE) [-o score.json]",
                     "lac render SCORE -o mix.wav [--stems NEW_DIR] [--jobs 1..8] [--buffer-mib 1..64]",
                     "lac midi SCORE -o score.mid [--bends]"}},
                {"revision_actions", Arr{"regenerate", "invert", "augment", "diminish", "imitate",
                                         "counter", "reprise", "harmonize", "reharmonize"}},
                {"input", "Use - for UTF-8 JSON on stdin. All outputs must be new."},
                {"score",
                 Obj{{"version", 1},
                     {"bpm", 112},
                     {"beats", 4},
                     {"parts",
                      Arr{Obj{{"id", "keys"},
                              {"instrument", "synth"},
                              {"patch", "fm_keys"},
                              {"notes", Arr{Arr{0, "E4", 1}, Arr{1, "G4", 1}, Arr{2, "B4", 2}}}}}}}}};
    }
    if (cmd == "diagnose" && args.size() == 3)
        return diagnose(parse(read_score(args[2])));
    if (cmd == "search" && args.size() == 3)
        return search(parse(read_score(args[2])));
    if (cmd == "candidates")
        return make_candidates(args);
    if (cmd == "compare")
        return compare_scores(args);
    if (cmd == "styles" && args.size() == 2)
        return composer_catalog();
    if (cmd == "sounds" && args.size() <= 3)
        return search_sounds(args.size() == 3 ? args[2] : "");
    if (cmd == "audition" && args.size() == 5 && args[3] == "-o") {
        auto input = audition(args[2]);
        auto song = compile(input);
        auto result = render(song, fs::u8path(args[4]), {}, 1);
        result["score"] = std::move(input);
        return result;
    }
    if (cmd == "gesture" && args.size() == 3) {
        auto it = gestures().find(args[2]);
        if (it == gestures().end())
            throw Error("gesture", "/expression", "See catalog.expression.presets");
        return {{"expression", it->second}};
    }
    if (cmd == "tuning" && (args.size() == 3 || args.size() == 4)) {
        auto root = args.size() == 4 ? args[3] : "C";
        return {{"system", args[2]},
                {"root", root},
                {"tuning_cents", tuning_json(temperament(args[2], root))}};
    }
    if (cmd == "catalog" && args.size() == 2) {
        auto data = catalog();
        return std::move(std::get<Obj>(data.value));
    }
    if (cmd == "patch" && args.size() == 3)
        return {{"patch", read_patch(args[2], "/patch").data}};
    if (cmd != "revise" && cmd != "fit" && cmd != "compose" && cmd != "import" && cmd != "validate" && cmd != "arrange" &&
        cmd != "render" && cmd != "midi")
        usage("Unknown command or argument count; run lac help");
    if (args.size() < 3)
        usage("Missing score path; use - for stdin");
    fs::path output, stems;
    int jobs = 0;
    int buffer_mib = 0;
    bool bends = false;
    Timing timing;
    for (size_t i = 3; i < args.size();) {
        if (cmd == "midi" && args[i] == "--bends" && !bends) {
            bends = true;
            ++i;
            continue;
        }
        if (i + 1 == args.size() || args[i + 1].empty())
            usage("Flag requires a path");
        if (cmd == "fit" && args[i] == "--seconds" && timing.seconds.empty())
            timing.seconds = args[i + 1];
        else if (cmd == "fit" && args[i] == "--frames" && timing.frames.empty())
            timing.frames = args[i + 1];
        else if (cmd == "fit" && args[i] == "--fps" && timing.fps.empty())
            timing.fps = args[i + 1];
        else if (args[i] == "-o" && cmd != "validate" && output.empty())
            output = fs::u8path(args[i + 1]);
        else if (args[i] == "--stems" && cmd == "render" && stems.empty())
            stems = fs::u8path(args[i + 1]);
        else if (args[i] == "--jobs" && cmd == "render" && !jobs) {
            if (args[i + 1].size() != 1 || args[i + 1][0] < '1' || args[i + 1][0] > '8')
                usage("Use --jobs 1..8");
            jobs = args[i + 1][0] - '0';
        } else if (args[i] == "--buffer-mib" && cmd == "render" && !buffer_mib) {
            const auto& value = args[i + 1];
            const auto end = value.data() + value.size();
            auto parsed = std::from_chars(value.data(), end, buffer_mib);
            if (parsed.ec != std::errc{} || parsed.ptr != end || buffer_mib < 1 || buffer_mib > 64)
                usage("Use --buffer-mib 1..64");
        } else
            usage("Invalid or duplicate flag; run lac help");
        i += 2;
    }
    if ((cmd == "render" || cmd == "midi") && output.empty())
        usage("Missing -o path");
    auto data = read_score(args[2]);
    Obj info;
    auto input = cmd == "import" ? smf::import_score(data, info) : parse(data);
    if (cmd == "revise")
        input = revise(input, info);
    if (cmd == "compose")
        input = compose(input, info);
    if (cmd == "fit")
        info = timing.fit(input);
    auto score = compile(input);
    auto result = score.summary();
    result.merge(info);
    if (cmd == "revise" || cmd == "fit" || cmd == "arrange" || cmd == "import" || cmd == "compose") {
        auto flat = cmd == "arrange" ? score.expanded() : std::move(input);
        if (cmd == "arrange" && input.as<Obj>()->count("chords"))
            std::get<Obj>(flat.value)["chords"] = input.as<Obj>()->at("chords");
        auto encoded = flat.dump() + "\n";
        if (encoded.size() > max_input_bytes)
            throw Error("limit", "/parts", "Result exceeds 8 MiB. Split the score into sections.");
        if (output.empty())
            result["score"] = std::move(flat);
        else {
            Output file(output);
            file.write(encoded.data(), encoded.size());
            file.commit();
            result["file"] = output.u8string();
        }
    }
    if (cmd == "midi")
        result.merge(midi(score, output, bends));
    if (cmd == "render")
        result.merge(render(score, output, stems, jobs, buffer_mib));
    return result;
}

int run(const Args& args) {
    auto start = Clock::now();
    Obj result;
    int status = 0;
    try {
        for (auto& arg : args)
            if (!valid_utf8(arg))
                usage("Arguments must be valid UTF-8");
        result = dispatch(args);
    } catch (const Error& e) {
        Obj error{{"code", e.code}, {"path", e.path}, {"message", e.what()}};
        if (e.byte != std::string::npos)
            error["byte"] = double(e.byte);
        result["error"] = std::move(error);
        status = e.code == "usage" ? 2 : e.code == "io" ? 4 : e.code == "internal" ? 5 : 3;
    } catch (const fs::filesystem_error&) {
        result["error"] = Obj{{"code", "io"}, {"path", ""}, {"message", "Filesystem operation failed"}};
        status = 4;
    } catch (const std::exception&) {
        result["error"] =
            Obj{{"code", "internal"}, {"path", ""}, {"message", "Unexpected processing failure"}};
        status = 5;
    }
    result["ok"] = status == 0;
    result["engine"] = version;
    result["elapsed_ms"] =
        std::round(std::chrono::duration<double, std::milli>(Clock::now() - start).count() * 1000.) /
        1000.;
    if (auto bytes = peak_memory())
        result["peak_memory_bytes"] = bytes;
    std::cout << Json(std::move(result)).dump() << '\n';
    return std::cout ? status : 4;
}
} // namespace
} // namespace lac

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    lac::Args args;
    for (int i = 0; i < argc; ++i)
        args.push_back(lac::fs::path(argv[i]).u8string());
    return lac::run(args);
}
#else
int main(int argc, char** argv) {
    return lac::run({argv, argv + argc});
}
#endif

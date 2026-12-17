#include "bus.hpp"
#include "player.hpp"
#include "workers.hpp"
#include "io.hpp"
#if defined(__SSE2__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

namespace lac {
namespace {
constexpr int block_size = 64;
using Block = std::array<Frame, block_size>;

class Track {
    const Score& score;
    const Part& part;
    Bus bus;
    std::unique_ptr<Player> player;
    size_t next = 0;
    std::vector<std::unique_ptr<Voice>> active;
    void trigger() {
        const auto& n = part.notes[next];
        int prev = n.midi;
        if (next > 0 && n.at > part.notes[next - 1].at)
            prev = part.notes[next - 1].midi;
        else if (next == 0 && score.loop)
            prev = part.notes.back().midi;
        uint32_t seed = mix32(part.seed + uint32_t(next) * 0xd1b54a35u);
        Trigger t{score, part, n, seed, prev};
        if (player) {
            t.stroke = player->strike(score, part, next, seed);
            // The next hammer or finger damps that string. Drums and free
            // ringing bars can overlap. Never steal the rest of a chord.
            std::string_view family = part.sound->family;
            if (family == "keys" || family == "plucked" || family == "bass" ||
                family == "bowed" || family == "wind")
                for (auto& v : active)
                    v->restrike(n.midi, n.art == Art::Mute ? .009 : family == "bowed" ? .019 : .027);
            active.push_back(played_voice(t));
        } else {
            active.push_back(instrument_voice(t));
        }
        ++next;
    }

  public:
    Track(const Score& s, const Part& p) : score(s), part(p), bus(p, s) {
        if (s.performance == "expressive")
            player = std::make_unique<Player>(*p.sound, s.rate);
    }
    void process(Block& block, int start, int count) {
        if (start == 0) {
            next = 0;
            if (player)
                player->begin_cycle(score, part);
        }
        auto values = controls_at(part, score, start);
        auto end = controls_at(part, score, start + count);
        int pos = start;
        std::fill_n(block.begin(), count, Frame{});
        while (pos < start + count) {
            while (next < part.notes.size() && score.frame(part.notes[next].at) <= pos)
                trigger();
            int stop = start + count;
            if (next < part.notes.size())
                stop = std::min(stop, score.frame(part.notes[next].at));
            for (auto& v : active)
                v->mix(block.data() + (pos - start), std::min(stop - pos, v->remaining()), values);
            active.erase(
                std::remove_if(active.begin(), active.end(), [](auto& v) { return !v->remaining(); }),
                active.end());
            pos = stop;
        }
        if (player && Player::has_body(*part.sound))
            player->resonate(block.data(), count);
        bus.process(block.data(), count, values, end);
    }
};

struct Meter {
    Frame first{}, last{};
    double peak = 0, square = 0, max_step = 0, dc = 0;
    size_t frames = 0;
    void add(Frame x) {
        if (!std::isfinite(x.l) || !std::isfinite(x.r))
            throw Error("internal", "", "Non-finite sample");
        if (frames == 0)
            first = x;
        else
            max_step = std::max({max_step, std::abs(x.l - last.l), std::abs(x.r - last.r)});
        peak = std::max({peak, std::abs(x.l), std::abs(x.r)});
        square += x.l * x.l + x.r * x.r;
        dc += x.l + x.r;
        last = x;
        ++frames;
    }
    double rms() const { return std::sqrt(square / (2. * frames)); }
    double boundary() const { return std::max(std::abs(first.l - last.l), std::abs(first.r - last.r)); }
};

// PCM is rounded once at the boundary. TPDF dither is independent per
// channel and stem. Digital silence (including the fade endpoints) stays zero.
class WaveFile {
    Output file;
    Rng rng;
    int written = 0, expected;
    void sample(unsigned char*& dest, double x) {
        double noise = .5 * (rng.bipolar() + rng.bipolar());
        auto n = x == 0 ? 0 : int(std::round(8388608. * x + noise));
        if (n < -8388608 || n > 8388607)
            throw Error("internal", "", "Peak guard failed");
        uint32_t bits = uint32_t(n);
        for (int k = 0; k < 3; ++k)
            *dest++ = static_cast<unsigned char>(bits >> (8 * k));
    }

  public:
    WaveFile(const fs::path& path, const Score& s, uint32_t seed)
        : file(path), rng{seed}, expected(s.frames()) {
        std::string header;
        auto le = [&](int x, int bytes) {
            for (int k = 0; k < bytes; ++k)
                header.push_back(char((x >> (8 * k)) & 255));
        };
        header += "RIFF";
        le(36 + 6 * expected, 4);
        header += "WAVEfmt ";
        le(16, 4);
        le(1, 2);
        le(2, 2);
        le(s.rate, 4);
        le(6 * s.rate, 4);
        le(6, 2);
        le(24, 2);
        header += "data";
        le(6 * expected, 4);
        file.write(header.data(), header.size());
    }
    void push(const Frame* audio, int count, double gain) {
        unsigned char encoded[6 * block_size];
        auto data = encoded;
        for (int i = 0; i < count; ++i) {
            sample(data, audio[i].l * gain);
            sample(data, audio[i].r * gain);
        }
        file.write(encoded, size_t(count) * 6);
        written += count;
    }
    void finish() {
        if (written != expected)
            throw Error("internal", "", "Frame count mismatch");
        file.close();
    }
    void commit() { file.commit(); }
};

// A periodic source needs the previous cycle's voices, filter memory and
// effect tails. Start far enough back for room and delay feedback to decay.
int warmup(const Score& s) {
    if (!s.loop)
        return 0;
    double history = .21;
    for (auto& p : s.parts) {
        double room = p.room || !p.automation[size_t(Control::Room)].empty() ? 3.5 : 0.;
        double echo =
            p.delay || !p.automation[size_t(Control::Delay)].empty() ? 12. * .75 * s.spb() : 0.;
        double release = p.patch ? p.patch->amp.release : p.sound->release;
        // More than 16 time constants for the longest shared body mode.
        double settling = s.performance == "expressive" && Player::has_body(*p.sound) ? 1.6 : 0.;
        for (auto& fx : p.inserts)
            if (fx.get("mix") > 0)
                settling += fx.type == Effect::Compressor ? .014 * fx.get("release_ms")
                            : fx.type == Effect::Flanger  ? .75
                            : fx.type == Effect::Highpass || fx.type == Effect::Lowpass ||
                                    fx.type == Effect::Peak
                                ? 4.4 * fx.get("q") / fx.get("hz")
                                : .14;
        history = std::max(history, room + echo + release + settling + .21);
    }
    return 1 + int(std::ceil(history * s.rate / s.frames()));
}

// Normalization requires a measurement before quantization. For short
// requests we can retain exactly the floating point values we measured.
// The bound includes all requested stems and never scales to a whole album.
class BounceBuffer {
    size_t length;
    std::vector<Frame> samples;

  public:
    BounceBuffer(int frames, size_t outputs, int mib) : length(frames) {
        size_t capacity = size_t(mib) * 1024 * 1024 / sizeof(Frame);
        if (length <= capacity / outputs)
            samples.resize(length * outputs);
    }
    size_t bytes() const { return samples.size() * sizeof(Frame); }
    bool has_stems() const { return samples.size() > length; }
    void save(size_t output, int start, const Block& block, int count) {
        std::copy_n(block.begin(), count, samples.data() + output * length + start);
    }
    void write(size_t output, WaveFile& file, double gain) const {
        const Frame* first = samples.data() + output * length;
        for (size_t pos = 0; pos < length; pos += block_size)
            file.push(first + pos, int(std::min<size_t>(block_size, length - pos)), gain);
    }
};

struct Pass {
    Meter mix;
    double max_stem = 0;
    using Files = std::vector<std::unique_ptr<WaveFile>>;
    void run(const Score& s, Files& files, double gain, Workers& workers,
             BounceBuffer* buffer = nullptr) {
        constexpr int tile_blocks = 48;
        constexpr int tile_size = block_size * tile_blocks;
        using Tile = std::array<Block, tile_blocks>;
        std::vector<Tile> audio(s.parts.size());
        std::vector<std::unique_ptr<Track>> tracks;
        std::vector<size_t> order;
        for (auto& part : s.parts) {
            order.push_back(tracks.size());
            tracks.push_back(std::make_unique<Track>(s, part));
        }
        // Start expensive synth layers first so the tail of each batch is short.
        auto weight = [&](size_t i) {
            auto& p = s.parts[i];
            return p.patch ? p.patch->unison * p.patch->osc.size() : size_t(0);
        };
        std::stable_sort(order.begin(), order.end(),
                         [&](size_t a, size_t b) { return weight(a) > weight(b); });
        const int length = s.frames();
        for (int cycle = -warmup(s); cycle <= 0; ++cycle) {
            for (int start = 0; start < length; start += tile_size) {
                int frames = std::min(tile_size, length - start);
                workers.run(tracks.size(), [&](size_t job) {
                    size_t k = order[job];
                    for (int t = 0; t < frames; t += block_size)
                        tracks[k]->process(audio[k][t / block_size], start + t,
                                           std::min(block_size, frames - t));
                });
                if (cycle < 0)
                    continue;
                for (int t = 0; t < frames; t += block_size) {
                    int count = std::min(block_size, frames - t);
                    Block sum{};
                    double fade[block_size];
                    for (int i = 0; i < count; ++i) {
                        int pos = start + t + i;
                        fade[i] = s.loop ? 1.
                                         : smooth((length - 1 - pos) / (.035 * s.rate)) *
                                               smooth(pos / (.0007 * s.rate));
                    }
                    for (size_t k = 0; k < tracks.size(); ++k) {
                        auto& data = audio[k][t / block_size];
                        for (int i = 0; i < count; ++i) {
                            Frame& x = data[i];
                            x = x * fade[i];
                            sum[i] += x;
                            max_stem = std::max({max_stem, std::abs(x.l), std::abs(x.r)});
                        }
                        if (files.size() > 1)
                            files[k + 1]->push(data.data(), count, gain);
                        if (buffer && buffer->has_stems())
                            buffer->save(k + 1, start + t, data, count);
                    }
                    for (int i = 0; i < count; ++i)
                        mix.add(sum[i]);
                    if (!files.empty())
                        files[0]->push(sum.data(), count, gain);
                    if (buffer)
                        buffer->save(0, start + t, sum, count);
                }
            }
        }
    }
};

class NewDirectory {
    fs::path path;
    bool created = false;

  public:
    explicit NewDirectory(const fs::path& dir) : path(dir) {
        if (dir.empty())
            return;
        created = fs::create_directory(dir);
        if (!created)
            throw Error("io", "", "Stem directory must be new: " + dir.u8string());
    }
    void commit() { created = false; }
    ~NewDirectory() {
        if (created) {
            std::error_code ec;
            fs::remove(path, ec);
        } // only an empty directory
    }
};
} // namespace

Obj render(const Score& score, const fs::path& mix, const fs::path& stems, int jobs, int buffer_mib) {
#if defined(__SSE2__) || defined(_M_X64)
    _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
#endif
    if (!jobs)
        jobs = std::clamp(int(std::thread::hardware_concurrency()), 1, 4);
    jobs = std::min(jobs, int(score.parts.size()));
    Workers workers(jobs);
    NewDirectory directory(stems);
    Pass::Files files;
    auto mix_file = std::make_unique<WaveFile>(mix, score, mix32(score.seed ^ 0x121941u));
    const size_t output_count = stems.empty() ? 1 : score.parts.size() + 1;
    BounceBuffer buffer(score.frames(), output_count, buffer_mib);
    Pass probe;
    probe.run(score, files, 1., workers, buffer.bytes() ? &buffer : nullptr);
    double peak = std::max(probe.mix.peak, probe.max_stem);
    if (peak < 1e-10)
        throw Error("silence", "/parts", "No audible signal; check oscillators and envelopes");
    double gain = std::min({4., db_gain(-2.) / peak, db_gain(-17.) / std::max(1e-10, probe.mix.rms())});
    files.push_back(std::move(mix_file));
    Arr outputs;
    if (!stems.empty()) {
        for (auto& part : score.parts) {
            std::string index = (files.size() < 10 ? "0" : "") + std::to_string(files.size());
            auto path = stems / (index + "_" + part.id + ".wav");
            files.push_back(std::make_unique<WaveFile>(path, score, mix32(part.seed ^ 0xd6160eu)));
            outputs.emplace_back(Obj{{"part", part.id}, {"file", path.u8string()}});
        }
    }
    if (buffer.bytes()) {
        for (size_t i = 0; i < files.size(); ++i)
            buffer.write(i, *files[i], gain);
    } else {
        Pass bounce;
        bounce.run(score, files, gain, workers);
        if (bounce.mix.peak != probe.mix.peak || bounce.mix.square != probe.mix.square)
            throw Error("internal", "", "Passes were not deterministic");
    }
    for (auto& f : files)
        f->finish();
    for (auto& f : files)
        f->commit();
    directory.commit();
    const auto& m = probe.mix;
    return {{"file", mix.u8string()},
            {"channels", 2},
            {"bits", 24},
            {"jobs", jobs},
            {"buffered_bytes", double(buffer.bytes())},
            {"stems", std::move(outputs)},
            {"metrics", Obj{{"gain", gain},
                            {"peak", gain * m.peak},
                            {"rms", gain * m.rms()},
                            {"dc", gain * m.dc / (2. * m.frames)},
                            {"max_step", gain * m.max_step},
                            {"boundary_step", gain * m.boundary()},
                            {"clipped", 0}}}};
}
} // namespace lac

#include "smf.hpp"
#include <algorithm>
#include <string_view>

namespace lac::smf {
namespace {
// Every chunk has its own bound. A corrupt length or VLQ must fail inside
// the current chunk, before it can consume bytes from the next track.
class Reader {
    std::string_view data;
    size_t pos, limit;
    void require(size_t count) const {
        if (count > limit - pos)
            fail("Truncated MIDI chunk or message");
    }

  public:
    explicit Reader(std::string_view bytes) : data(bytes), pos(0), limit(bytes.size()) {}
    [[noreturn]] void fail(const char* message) const { throw Error("midi_data", "", message, pos); }
    bool empty() const { return pos == limit; }
    void skip(size_t count) {
        require(count);
        pos += count;
    }
    int byte() {
        require(1);
        return static_cast<unsigned char>(data[pos++]);
    }
    int payload() {
        int n = byte();
        if (n >= 128)
            fail("Expected MIDI data byte");
        return n;
    }
    unsigned big(int n) {
        unsigned value = 0;
        for (int i = 0; i < n; ++i)
            value = (value << 8) | unsigned(byte());
        return value;
    }
    int length() {
        int value = 0;
        for (int i = 0; i < 4; ++i) {
            int b = byte();
            value = (value << 7) | (b & 127);
            if (b < 128)
                return value;
        }
        fail("MIDI variable length exceeds four bytes");
    }
    Reader chunk(std::string_view tag) {
        require(8);
        if (data.substr(pos, 4) != tag)
            fail("Expected MThd or MTrk chunk");
        pos += 4;
        unsigned size = big(4);
        require(size);
        Reader result = *this;
        pos += size;
        result.limit = pos;
        return result;
    }
};

void decode_track(Reader r, Song& song) {
    int running = 0;
    uint64_t tick = 0;
    while (!r.empty()) {
        if (song.messages.size() >= 500000)
            throw Error("limit", "", "More than 500000 MIDI messages");
        tick += r.length();
        int first = r.byte();
        if (first == 0xff) {
            running = 0;
            int tag = r.payload(), len = r.length();
            if (tag == 0x2f) {
                if (len != 0 || !r.empty())
                    r.fail("Invalid end of track");
                song.end = std::max(song.end, tick);
                return;
            }
            if (tag == 0x51) {
                if (len != 3)
                    r.fail("Expected three tempo bytes");
                int micros = int(r.big(3));
                if (!micros)
                    r.fail("Tempo must be positive");
                song.messages.push_back({tick, 0x51, 0, micros});
            } else
                r.skip(len);
        } else if (first == 0xf0 || first == 0xf7) {
            running = 0;
            r.skip(r.length()); // System exclusive data is never executed or forwarded.
        } else {
            if (first >= 0xf0)
                r.fail("Unsupported system message");
            if (first >= 128) {
                running = first;
                first = r.payload();
            }
            if (!running)
                r.fail("Missing running status");
            int kind = running & 0xf0;
            int value = kind == 0xc0 || kind == 0xd0 ? 0 : r.payload();
            song.messages.push_back({tick, running, first, value});
        }
    }
    r.fail("Missing end of track");
}
} // namespace
Song decode(const std::string& bytes) {
    Reader r(bytes);
    auto header = r.chunk("MThd");
    Song song{};
    song.format = int(header.big(2));
    int count = int(header.big(2));
    song.division = int(header.big(2));
    if (song.format > 1 || !count || (song.format == 0 && count != 1))
        header.fail("Use SMF type 0 or simultaneous type 1");
    if (song.division == 0 || song.division >= 32768)
        header.fail("Use positive ticks per quarter note (PPQ)");
    for (int i = 0; i < count; ++i)
        decode_track(r.chunk("MTrk"), song);
    if (!r.empty())
        r.fail("Unexpected trailing data");
    std::stable_sort(song.messages.begin(), song.messages.end(),
                     [](const Message& a, const Message& b) { return a.tick < b.tick; });
    return song;
}
} // namespace lac::smf

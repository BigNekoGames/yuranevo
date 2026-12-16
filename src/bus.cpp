#include "bus.hpp"
#include "inserts.hpp"

namespace lac {
namespace {
double interpolate(const std::vector<Point>& points, double value, double t, double period, bool log) {
    if (points.empty())
        return value;
    if (points.size() == 1)
        return points.front().value;
    auto it = std::upper_bound(points.begin(), points.end(), t,
                               [](double beat, const Point& b) { return beat < b.at; });
    Point a{}, b{};
    if (it == points.begin()) {
        if (period == 0)
            return points.front().value;
        a = points.back();
        a.at -= period;
        b = points.front();
    } else if (it == points.end()) {
        if (period == 0 || t == points.back().at)
            return points.back().value;
        a = points.back();
        b = points.front();
        b.at += period;
    } else {
        a = *(it - 1);
        b = *it;
    }
    if (a.at >= b.at)
        return a.value;
    double u = unit((t - a.at) / (b.at - a.at));
    return log ? a.value * std::pow(b.value / a.value, u) : a.value + (b.value - a.value) * u;
}

template <class T> struct Ring {
    std::vector<T> samples;
    int write = 0;
    void resize(int length) { samples.resize(length); }
    T read() const { return samples[write]; }
    void push(T x) {
        samples[write] = x;
        if (++write == int(samples.size()))
            write = 0;
    }
    T tap(int back) const {
        int idx = write - back;
        return samples[idx < 0 ? idx + int(samples.size()) : idx];
    }
    T linear(double delay) const {
        int i = int(delay);
        auto a = tap(i);
        return a + (tap(i + 1) - a) * (delay - i);
    }
};

// Orthogonal feedback network. Independent rings per part make the stems
// additive. The low-pass in each path shortens high-frequency decay.
class Room {
    Ring<double> lines[8];
    double gain[8]{}, low[8]{}, damping;
    Ring<Frame> early;
    int first, second, third;

  public:
    explicit Room(int rate)
        : damping(pole(5980, rate)), first(int(.0143 * rate)), second(int(.0227 * rate)),
          third(int(.0361 * rate)) {
        constexpr int sizes[] = {1423, 1699, 1877, 2081, 2347, 2609, 2851, 3203};
        for (int i = 0; i < 8; ++i) {
            int n = int(std::lround(sizes[i] * double(rate) / 48000.)) | 1;
            lines[i].resize(n);
            gain[i] = std::pow(.001, double(n) / (1.73 * rate));
        }
        early.resize(third + 1);
    }
    Frame sample(Frame send) {
        auto a = early.tap(first), b = early.tap(second), c = early.tap(third);
        early.push(send);
        Frame reflections{.34 * a.r + .12 * b.l + .23 * c.r, .27 * a.l + .32 * b.r + .11 * c.l};
        double x[8];
        for (int i = 0; i < 8; ++i) {
            low[i] += damping * (lines[i].read() - low[i]);
            x[i] = low[i] * gain[i];
        }
        Frame tail{x[0] - x[2] + x[4] - x[6], x[1] + x[3] - x[5] - x[7]};
        for (int stride = 1; stride < 8; stride *= 2) {
            for (int j = 0; j < 8; j += 2 * stride)
                for (int k = j; k < j + stride; ++k) {
                    double y = x[k], z = x[k + stride];
                    x[k] = y + z;
                    x[k + stride] = y - z;
                }
        }
        for (int i = 0; i < 8; ++i) {
            double input = (i & 1 ? a.l : a.r) + .31 * (i & 1 ? b.r : b.l);
            lines[i].push((x[i] + (i == 3 || i == 4 ? -input : input)) * .35355339059);
        }
        return reflections + tail * .72;
    }
};

struct Echo {
    Ring<Frame> line;
    Frame low;
    double alpha;
    explicit Echo(const Score& s) : alpha(pole(4870, s.rate)) {
        line.resize(int(std::lround(.75 * s.spb() * s.rate)));
    }
    Frame sample(Frame x) {
        low += (line.read() - low) * alpha;
        Frame bounce{low.r, low.l};
        line.push(x + bounce * .30);
        return bounce;
    }
};
struct Chorus {
    Ring<Frame> line;
    double amount, phase = 0, inc, length;
    Chorus(const Score& s, double value) : amount(value), inc(.41 / s.rate), length(.013 * s.rate) {
        line.resize(int(.021 * s.rate) + 2);
        if (s.loop)
            inc = std::max(1., std::round(inc * s.frames())) / s.frames();
    }
    Frame sample(Frame x) {
        auto a = line.linear(length * (1. + .19 * sin_cycles(phase)));
        auto b = line.linear(length * (1. + .19 * sin_cycles(phase + .32)));
        line.push(x);
        phase = fract(phase + inc);
        return x * (1. - amount * .27) + Frame{a.r, b.l} * (amount * .51);
    }
};
} // namespace

Values controls_at(const Part& part, const Score& score, int frame) {
    double t = frame == score.frames() && score.loop
                   ? score.beats
                   : std::min(score.beats, frame / (score.spb() * score.rate));
    if (!score.clock.tempo.empty() && frame < score.frames())
        t = std::min(score.beats, score.clock.beat_at(double(frame) / score.rate));
    auto read = [&](Control key, double def) {
        return interpolate(part.automation[size_t(key)], def, t, score.loop ? score.beats : 0,
                           key == Control::Cutoff);
    };
    auto synth = part.patch.get();
    return {db_gain(read(Control::Gain, part.gain_db)),
            read(Control::Pan, part.pan),
            read(Control::Room, part.room),
            read(Control::Delay, part.delay),
            read(Control::Cutoff, synth ? synth->filter.cutoff : 0),
            read(Control::Resonance, synth ? synth->filter.resonance : 0),
            read(Control::Macro1, synth ? synth->macro1 : 0),
            read(Control::Macro2, synth ? synth->macro2 : 0)};
}

struct Bus::State {
    std::vector<InsertProcessor> inserts;
    std::unique_ptr<Room> room;
    std::unique_ptr<Echo> echo;
    std::unique_ptr<Chorus> chorus;
    double width;
    FilterState hp_l, hp_r;
    Coeff highpass;
    State(const Part& p, const Score& s) : width(p.width), highpass(Coeff::make(17, 1.414, s.rate)) {
        inserts.reserve(p.inserts.size());
        for (auto& fx : p.inserts)
            if (fx.get("mix") > 0)
                inserts.emplace_back(fx, s);
        if (p.room || !p.automation[size_t(Control::Room)].empty())
            room = std::make_unique<Room>(s.rate);
        if (p.delay || !p.automation[size_t(Control::Delay)].empty())
            echo = std::make_unique<Echo>(s);
        if (p.patch && p.patch->chorus > 0)
            chorus = std::make_unique<Chorus>(s, p.patch->chorus);
    }
};

Bus::Bus(const Part& p, const Score& s) : state(std::make_unique<State>(p, s)) {}
Bus::~Bus() = default;
void Bus::process(Frame* samples, int count, Values begin, Values end) {
    auto& f = *state;
    Frame gain = balance(begin.pan) * begin.gain;
    Frame step = (balance(end.pan) * end.gain - gain) * (1. / count);
    for (int i = 0; i < count; ++i) {
        double u = double(i) / count;
        Frame x = samples[i];
        for (auto& fx : f.inserts)
            x = fx.process(x);
        if (f.chorus)
            x = f.chorus->sample(x);
        double mid = .5 * (x.l + x.r), side = .5 * (x.l - x.r) * f.width;
        Frame y{(mid + side) * gain.l, (mid - side) * gain.r};
        if (f.echo)
            y += f.echo->sample(y * (begin.delay + (end.delay - begin.delay) * u));
        if (f.room)
            y += f.room->sample(y * (begin.room + (end.room - begin.room) * u));
        samples[i] = {f.hp_l.process(y.l, f.highpass, Mode::High),
                      f.hp_r.process(y.r, f.highpass, Mode::High)};
        gain += step;
    }
}
} // namespace lac

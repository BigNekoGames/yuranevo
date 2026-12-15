#include "inserts.hpp"

namespace lac {
InsertProcessor::InsertProcessor(const Insert& fx, const Score& s)
    : type(fx.type), mix(fx.get("mix")), rate(s.rate), period(s.frames()) {
    auto phase_step = [&](double hz) {
        double inc = hz / rate;
        if (s.loop)
            inc = std::max(1., std::round(inc * period)) / period;
        return inc;
    };
    switch (type) {
    case Effect::Highpass:
    case Effect::Lowpass:
    case Effect::Peak:
        q = fx.get("q");
        if (type == Effect::Peak)
            gain = db_gain(fx.get("db"));
        coefficient = Coeff::make(fx.get("hz"), 1. / q, rate);
        break;
    case Effect::Compressor:
        threshold = db_gain(fx.get("threshold_db"));
        exponent = 1. / fx.get("ratio") - 1.;
        attack = 1. - std::exp(-1000. / (rate * fx.get("attack_ms")));
        release = 1. - std::exp(-1000. / (rate * fx.get("release_ms")));
        gain = db_gain(fx.get("makeup_db"));
        break;
    case Effect::Drive:
        drive = db_gain(fx.get("drive_db"));
        gain = 1. / std::sqrt(drive);
        cutoff = pole(fx.get("tone_hz"), rate * 2.);
        break;
    case Effect::Crush:
        quantum = std::exp2(fx.get("bits") - 1.);
        increment = phase_step(rate / fx.get("hold"));
        break;
    default:
        increment = phase_step(fx.get("rate_hz"));
        depth = fx.get("depth");
        if (type == Effect::Phaser || type == Effect::Flanger)
            feedback = fx.get("feedback");
        if (type == Effect::Chorus || type == Effect::Flanger || type == Effect::Rotary) {
            delay = rate * .001 *
                    (type == Effect::Chorus   ? fx.get("delay_ms")
                     : type == Effect::Rotary ? 1.65
                                              : 3.7);
            line.resize(size_t(std::ceil(2. * delay)) + 3);
        }
        if (type == Effect::Rotary)
            cutoff = pole(fx.get("split_hz"), rate);
        break;
    }
}

Frame InsertProcessor::equalize(Frame x) {
    Mode mode = type == Effect::Highpass  ? Mode::High
                : type == Effect::Lowpass ? Mode::Low12
                                          : Mode::Band;
    Frame y{left.process(x.l, coefficient, mode), right.process(x.r, coefficient, mode)};
    if (type == Effect::Peak)
        return x + y * ((gain - 1.) / q);
    return y;
}
Frame InsertProcessor::compress(Frame x) {
    double peak = std::max(std::abs(x.l), std::abs(x.r));
    envelope += (peak - envelope) * (peak > envelope ? attack : release);
    double reduction = envelope > threshold ? std::pow(envelope / threshold, exponent) : 1.;
    return x * (gain * reduction);
}
Frame InsertProcessor::saturate(Frame x) {
    // Two interpolated drive samples per frame, then a tone pole.
    auto process = [&](Frame v) {
        Frame clipped{bend(drive * v.l), bend(drive * v.r)};
        held += (clipped - held) * cutoff;
        return held;
    };
    Frame a = process((x + previous) * .5);
    previous = x;
    return (a + process(x)) * (.5 * gain);
}
Frame InsertProcessor::sweep(Frame x, double lfo) {
    double tangent = std::tan(pi * 820. * std::exp2(lfo * depth * 2.6) / rate);
    double a = (tangent - 1.) / (tangent + 1.);
    Frame v = x + previous * feedback;
    for (auto& state : stages) {
        Frame y = v * a + state;
        state = v - y * a;
        v = y;
    }
    previous = v;
    return v;
}
Frame InsertProcessor::delayed(Frame x, double lfo, double shifted) {
    auto read = [&](double lag) {
        int size = int(line.size());
        int whole = int(lag);
        int i = (write + size - whole) % size;
        Frame a = line[i], b = line[(i + size - 1) % size];
        return a + (b - a) * (lag - whole);
    };
    double width = depth * (type == Effect::Flanger ? .91 : .24);
    Frame a = read(delay * (1. + width * lfo));
    Frame b = read(delay * (1. + width * shifted));
    Frame y{a.l, b.r};
    line[write] = x + y * feedback;
    if (++write == int(line.size()))
        write = 0;
    if (type == Effect::Rotary) {
        previous += (y - previous) * cutoff;
        auto horn = y - previous;
        return previous + Frame{horn.l * (1. + .71 * depth * lfo), horn.r * (1. - .71 * depth * lfo)};
    }
    return y;
}
Frame InsertProcessor::wet(Frame x) {
    switch (type) {
    case Effect::Highpass:
    case Effect::Lowpass:
    case Effect::Peak:
        return equalize(x);
    case Effect::Compressor:
        return compress(x);
    case Effect::Drive:
        return saturate(x);
    case Effect::Crush:
        if (!frame || std::floor(frame * increment) != std::floor((frame - 1) * increment))
            held = {std::round(x.l * quantum) / quantum, std::round(x.r * quantum) / quantum};
        return held;
    default:
        break;
    }
    double phase = fract(frame * increment);
    double lfo = sin_cycles(phase);
    if (type == Effect::Tremolo)
        return x * (1. - depth * .5 * (1. - lfo));
    if (type == Effect::Pan)
        return {x.l * std::sqrt(1. - lfo * depth), x.r * std::sqrt(1. + lfo * depth)};
    if (type == Effect::Phaser)
        return sweep(x, lfo);
    return delayed(x, lfo, sin_cycles(phase + .31));
}
Frame InsertProcessor::process(Frame input) {
    if (mix == 0.)
        return input;
    auto y = wet(input);
    if (++frame == period)
        frame = 0;
    return input + (y - input) * mix;
}
} // namespace lac

#pragma once
#include "dsp.hpp"

namespace lac {
// One travelling wave per note. A fractional delay follows the same bends
// as the modal bank. The two-tap loss filter costs half a sample of delay.
// Its weights sum to one, so |feedback| < 1 bounds the returning wave.
class Waveguide {
    std::vector<float> line;
    int head = 0;
    double period = 0, previous = 0, delay = 0, goal = 0, increment = 0;
    double feedback = 0;

  public:
    void start(double rate, double frequency, double decay) {
        period = rate / frequency;
        line.assign(size_t(std::ceil(period * 2.1)) + 4, 0.f);
        feedback = std::min(.992, std::exp(-1. / (frequency * decay)));
        goal = delay = period - .5;
    }
    bool active() const { return !line.empty(); }
    // Called once per 16 samples by both voices. Interpolate changes to
    // prevent zipper noise. Limit extended bends to the allocated line.
    void tune(double ratio) {
        goal = std::clamp(period / ratio - .5, 2., double(line.size()) - 2.);
        increment = (goal - delay) / 16.;
    }
    double tick(double force) {
        delay += increment;
        int size = int(line.size()), whole = int(delay);
        double weight = delay - whole;
        int read = head - whole;
        if (read < 0)
            read += size;
        double wave = line[read] * (1. - weight) + line[read ? read - 1 : size - 1] * weight;
        double reflected = .5 * (wave + previous);
        previous = wave;
        line[head] = float(force * (1. - feedback) + feedback * reflected);
        if (++head == size)
            head = 0;
        return reflected;
    }
};
} // namespace lac

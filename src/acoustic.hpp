#pragma once
#include "resonance.hpp"

namespace lac {
// Fixed material resonances stay in place during a glissando. The player
// drives them with the note and a short, independently decaying contact.
// All coefficients are set at note-on. No FFT, sample set or shared state.
class AcousticBody {
    FilterState wood, edge;
    Coeff low, high;
    Air texture;
    double contact = 0., decay = 1.;

  public:
    void start(int rate, double body, double bridge, double seconds, double force) {
        low = Coeff::make(body, .31, rate);
        high = Coeff::make(bridge, .44, rate);
        texture.tune(bridge * 1.29, .79, rate);
        decay = exp_decay(seconds, rate);
        contact = force;
    }

    Frame tick(Frame x, double random, double friction = 0.) {
        double input = .5 * (x.l + x.r);
        double scrape = texture.sample(random) * (contact + friction * std::min(1., std::abs(input)));
        contact *= decay;
        if (contact < 1.e-10)
            contact = 0.;
        double base = wood.process(input + scrape, low, Mode::Band);
        double top = edge.process(input + 1.7 * scrape, high, Mode::Band);
        return x * .83 + Frame{.16 * base + .12 * top + scrape, .15 * base + .14 * top + scrape};
    }
};
} // namespace lac

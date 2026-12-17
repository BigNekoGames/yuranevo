#include "player.hpp"

namespace lac {
namespace {
// Body resonances in Hz, level of alternating contacts and recovery in
// seconds. These are synthesis choices, not recordings or pitch offsets.
struct Material {
    double low, middle, high, contrast, recovery;
};
Material material(const Instrument& s) {
    std::string_view family = s.family, id = s.name;
    // Electronic voices use these contacts to control their own filters.
    if (family == "voice")
        return {0., 0., 0., .051, .39};
    if (family == "patch" || family == "synth")
        return {0., 0., 0., .073, .32};
    if (family == "bowed") {
        if (id == "cello" || id == "contrabass" || id == "gamba")
            return {108, 192, 512, .070, .54};
        return id == "viola" ? Material{228, 392, 1250, .076, .48}
                             : Material{278, 468, 2630, .083, .49};
    }
    if (family == "wind")
        return s.program >= 56 && s.program <= 63 ? Material{249, 730, 2040, .076, .40}
                                                 : Material{407, 1130, 2830, .061, .34};
    if (family == "keys")
        return {113, 224, 628, .093, .46};
    if (family == "mallet")
        return {328, 662, 1920, .139, .54};
    if (family == "drums")
        return s.release > .52 ? Material{423, 1533, 3960, .129, .48}
                               : Material{174, 372, 1290, .145, .39};
    if (family == "bass" || id == "upright")
        return {88, 161, 394, .089, .52};
    if (id == "harp" || id == "koto" || id == "guqin")
        return {131, 294, 782, .117, .64};
    return {102, 204, 436, .133, .47};
}

size_t key(const Note& n) {
    return n.midi < 0 ? 128 : size_t(n.midi);
}

// Split only the leading edge of a note into low and high components.
// The transient follows the gesture and source envelope, including silence.
class PlayedVoice final : public Voice {
    std::unique_ptr<Voice> source;
    int midi;
    Frame low;
    double edge, contact, loss, slew, damp = 1., damper = 1., release;

  public:
    explicit PlayedVoice(const Trigger& t)
        : Voice(t), source(instrument_voice(t)), midi(t.note.midi), edge(t.stroke.edge),
          contact(t.stroke.contact), loss(exp_decay(t.stroke.seconds, rate)),
          slew(pole(t.stroke.cutoff, rate)), release(t.stroke.release) {
        // Felt or a resting hand removes energy while the key/skin is
        // still held. A muted horn or a bowed note remains driven.
        if (t.note.art == Art::Mute) {
            std::string_view family = t.part.sound->family;
            if (family == "keys" || family == "mallet")
                damper = exp_decay(.158, rate);
            else if (family == "drums")
                damper = exp_decay(.083, rate);
            else if (family == "plucked" || family == "bass")
                damper = exp_decay(.215, rate);
        }
    }

    void restrike(int note, double seconds) override {
        // Simultaneous unisons are one attack. Do not choke a sibling at age 0.
        if (age && midi == note)
            damper = std::min(damper, exp_decay(seconds, rate));
    }

    void mix(Frame* dst, int frames, const Values& values) override {
        while (frames > 0) {
            Frame tmp[64]{};
            int count = std::min(frames, 64);
            source->mix(tmp, count, values);
            for (int i = 0; i < count; ++i, ++age) {
                low += (tmp[i] - low) * slew;
                Frame x = tmp[i] * (1. + contact) + (tmp[i] - low) * edge;
                dst[i] += x * damp;
                edge *= loss;
                contact *= loss;
                if (age == gate)
                    damper = std::min(damper, release);
                damp *= damper;
            }
            dst += count;
            frames -= count;
        }
    }
};
} // namespace

bool Player::has_body(const Instrument& sound) {
    std::string_view f = sound.family;
    return f == "bowed" || f == "wind" || f == "keys" || f == "plucked" ||
           f == "bass" || f == "mallet" || f == "drums";
}

Player::Player(const Instrument& sound, int rate) {
    auto m = material(sound);
    std::string_view family = sound.family;
    contrast = m.contrast;
    recovery = m.recovery;
    sustained = family == "wind" || family == "bowed" || family == "voice";
    if (!has_body(sound))
        return;
    // The wooden or metal body rings briefly. Winds use a more lossy response.
    double time = family == "wind" ? .014 : family == "keys" ? .095
                                         : family == "drums" ? .029 : .064;
    modes[0].tune(rate, m.low, time, .29);
    modes[1].tune(rate, m.middle, .68 * time, .23);
    modes[2].tune(rate, m.high, .26 * time, .17);
}

void Player::begin_cycle(const Score& score, const Part& part) {
    if (!score.loop)
        return;
    // The last hit of the preceding cycle affects the first. Always restart
    // the alternating sequence at the same phase, even for odd-length loops.
    keys.fill(Key{});
    for (const auto& n : part.notes)
        keys[key(n)].frame = score.frame(n.at) - score.frames();
}

Stroke Player::strike(const Score& score, const Part& part, size_t index, uint32_t seed) {
    const auto& n = part.notes[index];
    auto& k = keys[key(n)];
    int now = score.frame(n.at);
    // A stack of simultaneous unisons counts once; each note still has
    // its own velocity, articulation and contact jitter.
    if (!k.hits || now != k.frame) {
        double dt = k.hits || score.loop ? double(now - k.frame) / score.rate : recovery;
        k.repeat = 1. - smooth(dt / recovery);
        k.hits = dt >= recovery ? 1 : k.hits + 1;
        k.frame = now;
    }
    double repeat = k.repeat;
    double side = k.hits % 2 ? 1. : -1.;
    Rng random{mix32(seed ^ 0x3af4721bu)};
    double touch = contrast * (side * repeat + .43 * random.bipolar());
    Stroke s;
    s.active = true;
    s.repeat = repeat;
    s.tone = touch;
    s.gain = 1. + .43 * touch - .023 * repeat;
    s.seconds = sustained ? .052 : .019;
    s.cutoff = sustained ? 1290. : part.sound->drum() ? 2120. : 920.;
    s.edge = 2.2 * touch + .16 * (n.velocity - .5);
    s.contact = .62 * touch;
    if (sustained && (index || score.loop)) {
        const auto& prev = part.notes[index ? index - 1 : part.notes.size() - 1];
        int before = score.frame(prev.at) - (index ? 0 : score.frames());
        double gap = double(now - before - gate_frames(score, prev)) / score.rate;
        // Only a joined line can reuse pressure from the preceding breath/bow.
        if (before < now && gap >= -.08 && gap < .09 && prev.art != Art::Mute &&
            prev.art != Art::Short && n.art != Art::Accent && n.art != Art::Short)
            s.join = 1. - smooth(std::max(0., gap) / .09);
    }
    switch (n.art) {
    case Art::Short:
        s.contact += .11;
        s.edge += .19;
        s.release = exp_decay(.035, score.rate);
        break;
    case Art::Accent:
        s.contact += .12;
        s.edge += .33;
        break;
    case Art::Mute:
        s.contact -= .10;
        s.edge -= .35;
        s.release = exp_decay(.017, score.rate);
        break;
    case Art::Tenuto:
        s.contact -= .14;
        s.edge -= .25;
        s.tone -= .065;
        break;
    case Art::Normal:
        break;
    }
    return s;
}

// A pair of poles at radius r < 1 with zeros at DC and Nyquist. The
// (1-r) numerator keeps the peak bounded as rate or decay increases.
void Player::Mode::tune(int rate, double hz, double seconds, double mix) {
    double radius = exp_decay(seconds, rate);
    a = 2. * radius * std::cos(2. * pi * hz / rate);
    b = radius * radius;
    drive = mix * (1. - radius);
}

double Player::Mode::tick(double input) {
    double value = drive * input + a * previous - b * older;
    older = previous;
    previous = value;
    return value;
}

void Player::resonate(Frame* block, int frames) {
    for (int i = 0; i < frames; ++i) {
        double x = .5 * (block[i].l + block[i].r);
        double y = 0.;
        for (auto& mode : modes)
            y += mode.tick(x - older);
        older = last;
        last = x;
        block[i] += Frame{y, y};
    }
}

std::unique_ptr<Voice> played_voice(const Trigger& t) {
    return std::make_unique<PlayedVoice>(t);
}
} // namespace lac

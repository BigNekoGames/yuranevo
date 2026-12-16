#pragma once
#include "dsp.hpp"

namespace lac {
// Each family owns its typed data and its DSP. Only the common, public
// metadata enters the instrument list. The index refers to that family.
template <class T, size_t N> void append_family(std::vector<Instrument>& out, const T (&rows)[N]) {
    for (size_t i = 0; i < N; ++i) {
        auto s = rows[i].sound;
        s.variant = i;
        out.push_back(s);
    }
}
std::unique_ptr<Voice> source_voice(const Trigger& t);
void append_orchestra(std::vector<Instrument>& out);
void append_metals(std::vector<Instrument>& out);
void append_guitars(std::vector<Instrument>& out);
void append_keys(std::vector<Instrument>& out);
void append_drums(std::vector<Instrument>& out);
std::unique_ptr<Voice> orchestra_voice(const Trigger& t);
std::unique_ptr<Voice> struck_voice(const Trigger& t);
std::unique_ptr<Voice> electric_voice(const Trigger& t);
std::unique_ptr<Voice> keyboard_voice(const Trigger& t);
std::unique_ptr<Voice> percussion_voice(const Trigger& t);
} // namespace lac

#include "patch.hpp"
#include "factory.hpp"

namespace lac {
// Each factory patch is a sparse, ordinary score patch. No embedded audio.
// Keep related settings together so the differences are easy to audition.
const std::map<std::string, Json>& presets() {
    static const Obj bank = [] {
        Obj output = *parse(R"bank({
      "init": {},
      "atlas_pad": {
        "osc":[{"wave":"saw","level":0.68},{"wave":"hollow","semi":12,"level":0.26},{"wave":"triangle","semi":-12,"level":0.21}],
        "unison":5,"detune":14,"chorus":0.38,
        "amp":{"attack":0.42,"decay":1.1,"sustain":0.81,"release":2.1},
        "env":{"attack":1.7,"decay":2.8,"sustain":0.32,"release":1.6},
        "filter":{"mode":"lp24","cutoff":930,"env":1.92,"resonance":0.14},
        "lfo2":{"beats":12},
        "routes":[{"from":"lfo2","to":"cutoff","amount":0.42},{"from":"lfo1","to":"pitch","amount":0.028},
                  {"from":"random","to":"pan","amount":0.27},{"from":"macro1","to":"cutoff","amount":2.4},
                  {"from":"macro2","to":"detune","amount":11}]
      },
      "aurora": {
        "osc":[{"wave":"sine","level":0.85},{"wave":"bell","level":0.18,"semi":12},{"wave":"formant","level":0.21,"semi":7}],
        "amp":{"attack":0.31,"decay":1.1,"sustain":0.53,"release":2.7},
        "filter":{"cutoff":2300,"env":0.1},"unison":3,"detune":7,"chorus":0.61,"fm":0.18,
        "lfo1":{"hz":0.18},"lfo2":{"beats":8},
        "routes":[{"from":"lfo1","to":"fm","amount":0.18},{"from":"lfo2","to":"pan","amount":0.42},
                  {"from":"macro1","to":"fm","amount":1.4},{"from":"macro2","to":"cutoff","amount":2}]
      },
      "bass_round": {
        "osc":[{"wave":"sine","phase":0},{"wave":"saw","level":0.42,"phase":0.5},{"wave":"pulse","level":0.18,"semi":12}],
        "filter":{"mode":"lp24","cutoff":210,"env":2.1,"resonance":0.22,"key":0.18},
        "drive":0.39,"amp":{"attack":0.005,"decay":0.26,"sustain":0.71,"release":0.095},
        "env":{"attack":0.002,"decay":0.22,"sustain":0.05},"glide_ms":36
      },
      "bass_wire": {
        "osc":[{"wave":"saw","phase":0},{"wave":"pulse","level":0.27,"semi":-12,"pulse":0.39}],
        "filter":{"mode":"lp24","cutoff":280,"env":3.8,"resonance":0.63,"key":0.25},
        "env":{"attack":0.001,"decay":0.19,"sustain":0.09},"amp":{"attack":0.002,"release":0.09},
        "drive":0.61,"glide_ms":75,
        "routes":[{"from":"macro1","to":"cutoff","amount":2.9},{"from":"macro2","to":"resonance","amount":0.22}]
      },
      "bit_lead": {
        "osc":[{"wave":"pulse","pulse":0.24,"phase":0},{"wave":"triangle","semi":-12,"level":0.46,"phase":0}],
        "filter":{"cutoff":10300,"resonance":0,"env":0},
        "amp":{"attack":0.003,"decay":0.13,"sustain":0.65,"release":0.042},
        "lfo1":{"hz":5.4,"delay":0.18},"lfo2":{"beats":2},
        "routes":[{"from":"lfo2","to":"pulse","amount":0.09},{"from":"lfo1","to":"pitch","amount":0.12},
                  {"from":"macro1","to":"pulse","amount":0.31},{"from":"macro2","to":"pitch","amount":12}]
      },
      "brass_stab": {
        "osc":[{"wave":"saw"},{"wave":"reed","semi":12,"level":0.51}],
        "unison":3,"detune":10,"spread":0.52,"drive":0.32,
        "filter":{"cutoff":760,"resonance":0.18,"env":2.7},
        "env":{"attack":0.051,"decay":0.21,"sustain":0.32},
        "amp":{"attack":0.024,"decay":0.28,"sustain":0.55,"release":0.16},
        "routes":[{"from":"env","to":"pitch","amount":0.11},{"from":"lfo1","to":"pitch","amount":0.05},
                  {"from":"macro1","to":"cutoff","amount":1.3},{"from":"macro2","to":"pan","amount":0.8}]
      },
      "choir": {
        "osc":[{"wave":"saw"},{"wave":"hollow","level":0.26,"semi":-12}],
        "unison":5,"detune":12,"chorus":0.44,"noise":0.031,
        "filter":{"mode":"vowel","cutoff":1000,"resonance":0.44,"env":0.08,"key":0.08,"velocity":0.06},
        "amp":{"attack":0.34,"decay":0.8,"sustain":0.72,"release":1.45},
        "lfo2":{"hz":0.31},
        "routes":[{"from":"lfo1","to":"pitch","amount":0.074},{"from":"lfo2","to":"cutoff","amount":0.045},
                  {"from":"macro2","to":"resonance","amount":0.32}]
      },
      "clockwork": {
        "osc":[{"wave":"triangle"},{"wave":"reed","semi":12,"level":0.44},{"wave":"sine","semi":24,"level":0.19}],
        "amp":{"attack":0.002,"decay":0.24,"sustain":0.045,"release":0.15},
        "filter":{"cutoff":680,"env":3.5,"resonance":0.32},
        "env":{"attack":0.001,"decay":0.12,"sustain":0},
        "lfo2":{"shape":"random","beats":0.5},
        "routes":[{"from":"random","to":"pan","amount":0.44},{"from":"lfo2","to":"cutoff","amount":0.37},
                  {"from":"macro1","to":"cutoff","amount":2.5},{"from":"macro2","to":"pitch","amount":12}]
      },
      "fm_glass": {
        "osc":[{"wave":"sine","phase":0},{"wave":"sine","level":0.11,"semi":19,"cents":8,"phase":0}],
        "filter":{"cutoff":9100,"env":0.1,"resonance":0.02},"fm":0.05,
        "amp":{"attack":0.003,"decay":1.6,"sustain":0.03,"release":1.7},
        "env":{"attack":0.002,"decay":0.43,"sustain":0,"release":0.22},
        "routes":[{"from":"env","to":"fm","amount":1.84},{"from":"velocity","to":"fm","amount":0.32},
                  {"from":"macro1","to":"fm","amount":2.1},{"from":"macro2","to":"pan","amount":0.6}]
      },
      "fm_keys": {
        "osc":[{"wave":"sine","phase":0},{"wave":"sine","level":0.14,"semi":12,"cents":2,"phase":0}],
        "amp":{"attack":0.005,"decay":1.14,"sustain":0.17,"release":0.51},"env":{"decay":0.49,"sustain":0.03},
        "fm":0.07,"chorus":0.28,"filter":{"cutoff":4200,"resonance":0.03},
        "routes":[{"from":"env","to":"fm","amount":0.84},{"from":"velocity","to":"fm","amount":0.14},
                  {"from":"macro1","to":"fm","amount":1.4},{"from":"macro2","to":"cutoff","amount":-2}]
      },
      "mist": {
        "osc":[{"wave":"sine","level":0.07}],"noise":0.92,"chorus":0.49,
        "amp":{"attack":0.69,"decay":2.1,"sustain":0.66,"release":1.86},
        "env":{"attack":2.9,"decay":1.6,"sustain":0.46},
        "filter":{"mode":"bp","cutoff":300,"env":3,"resonance":0.79,"key":1},
        "lfo2":{"beats":4},
        "routes":[{"from":"lfo2","to":"pan","amount":0.62},{"from":"macro1","to":"cutoff","amount":4},
                  {"from":"macro2","to":"resonance","amount":0.14}]
      },
      "ribbon": {
        "osc":[{"wave":"saw","level":0.82},{"wave":"pulse","pulse":0.34,"level":0.58,"cents":-4}],
        "unison":3,"detune":7,"glide_ms":85,"chorus":0.24,
        "filter":{"mode":"lp24","cutoff":1750,"resonance":0.18,"env":1.5},
        "amp":{"attack":0.013,"decay":0.33,"sustain":0.78,"release":0.24},
        "lfo1":{"hz":5.6,"delay":0.16},
        "routes":[{"from":"lfo1","to":"pitch","amount":0.146},{"from":"lfo2","to":"pulse","amount":0.13},
                  {"from":"macro1","to":"cutoff","amount":1.1},{"from":"macro2","to":"pitch","amount":2}]
      },
      "soft_pluck": {
        "osc":[{"wave":"triangle","level":0.8},{"wave":"saw","semi":12,"level":0.45}],
        "unison":3,"detune":8,"chorus":0.17,
        "amp":{"attack":0.004,"decay":0.31,"sustain":0.08,"release":0.32},
        "env":{"attack":0.002,"decay":0.16,"sustain":0},
        "filter":{"cutoff":630,"resonance":0.22,"env":3.4}
      },
      "tremolo": {
        "osc":[{"wave":"hollow"},{"wave":"sine","semi":12,"level":0.34}],
        "unison":3,"detune":6,"chorus":0.32,"amp":{"attack":0.06,"sustain":0.82,"release":0.66},
        "lfo1":{"shape":"sine","beats":0.5,"delay":0},"lfo2":{"beats":4},
        "routes":[{"from":"lfo1","to":"level","amount":0.57},{"from":"lfo2","to":"pan","amount":0.61},
                  {"from":"macro1","to":"cutoff","amount":2},{"from":"macro2","to":"pitch","amount":0.26}]
      }
    })bank")
                          .as<Obj>();
        add_designs(output);
        return output;
    }();
    return bank;
}
} // namespace lac

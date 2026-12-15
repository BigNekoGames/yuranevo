#include "expression.hpp"

namespace lac {
// Shortcuts use the public object notation. Reading a preset goes through
// the same range and instrument checks as an agent's handwritten gesture.
const Obj& gestures() {
    static const Json preset_data = parse(R"json({
        "press": {
            "bend":[[0,0],[0.24,0],[0.41,200],[0.68,200],[0.88,0],[1,0]]
        },
        "scoop": {
            "bend":[[0,-185],[0.13,-16],[0.23,0]],
            "vibrato":{"cents":18,"hz":5.7,"delay":0.47}
        },
        "fall": {"bend":[[0,0],[0.64,0],[0.85,-72],[1,-287]],
                 "pressure":[[0,1],[0.72,1],[1,0.46]]},
        "shake": {"vibrato":{"cents":34,"hz":5.4,"delay":0.22}},
        "straight": {"vibrato":{"cents":0},"bend":[[0,0]]},
        "swell": {"pressure":[[0,0.19],[0.58,1.32],[1,0.64]]},
        "taper": {"pressure":[[0,1],[0.38,0.91],[1,0.21]]},
        "breathy": {"breath":[[0,0.89],[0.21,0.07],[0.69,0.12],[1,0.56]],
                    "pressure":[[0,0.67],[0.27,1.08],[0.74,1.01],[1,0.55]]},
        "flutter": {"breath":[[0,0.68],[0.12,0.18],[0.79,0.34],[1,0.51]],
                    "vibrato":{"cents":31,"hz":8.4,"delay":0.1}},
        "ma": {"phones":[[0,"m"],[0.09,"m"],[0.23,"a"]]},
        "sha": {"phones":[[0,"sh"],[0.08,"sh"],[0.23,"a"]]},
        "nei": {"phones":[[0,"n"],[0.17,"e"],[0.54,"e"],[0.92,"i"]]},
        "hu": {"phones":[[0,"h"],[0.1,"h"],[0.3,"u"]]},
        "so": {"phones":[[0,"s"],[0.095,"s"],[0.225,"o"]]},
        "vowels": {"phones":[[0,"a"],[0.08,"a"],[0.29,"e"],[0.5,"i"],[0.72,"o"],[0.94,"u"]]}
    })json");
    return *preset_data.as<Obj>();
}
} // namespace lac

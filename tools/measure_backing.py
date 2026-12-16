"""Compare accompaniment only. Fix the progression, lead and all timing controls."""

import argparse
import json
from measure_composition import EXE, run


def rhythm(score, width):
    # Compare written beats, before swing and randomized humanization.
    score["swing"] = 0
    for part in score["parts"]:
        part["humanize_ms"] = 0
    flat = run(EXE, "arrange", score)["score"]
    bars = [set() for _ in range(32)]
    for part in flat["parts"]:
        if part["id"] == "theme":
            continue
        for t, *_ in part["notes"]:
            # Count strummed chords as single attacks, ignoring voice count.
            tick = round(t * 4)
            bars[int(tick // (width * 4))].add((part["id"], tick % (width * 4)))
    return bars


def compare(seeds):
    modes = ["steady", "adaptive"]
    repeats = dict.fromkeys(modes, 0)
    count = 0
    for style in run(EXE, "styles")["styles"]:
        for seed in range(1, seeds + 1):
            brief = dict(version=1, style=style["id"], key="D", seed=seed,
                         bars=32, progression=["Dm", "G7"])
            lead = None
            for mode in modes:
                song = run(EXE, "compose", dict(brief, arrangement=mode))["score"]
                melody = next(p["notes"] for p in song["parts"] if p["id"] == "theme")
                if lead is not None and melody != lead:
                    raise ValueError(f"Lead changed for {brief}")
                lead = melody
                bars = rhythm(song, style["beats_per_bar"])
                repeats[mode] += bars[:8] == bars[8:16] == bars[16:24]
            count += 1
    return {"pairs": count, "identical_first_three_8_bar_backing_rhythms": repeats}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seeds", type=int, default=10)
    options = parser.parse_args()
    if not 1 <= options.seeds <= 4294967295:
        parser.error("Use 1..4294967295 seeds")
    print(json.dumps(compare(options.seeds), indent=2))

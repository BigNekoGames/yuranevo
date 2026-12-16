"""Compare plain 8-bar briefs with a v0.3 engine or the compatibility mode."""
import argparse
import json
import pathlib
import re

from measure_composition import EXE, run


def features(data):
    info = data["composition"]
    width = info["beats_per_bar"]
    parts = {p["id"]: p for p in data["score"]["parts"]}
    roots = tuple(re.match("[A-G][b#]?", name)[0]
                  for at, name in data["score"]["chords"] if at % width == 0)
    notes = parts["theme"]["notes"]
    opening = [n for n in notes if n[0] < 2 * width]
    return {
        "opening_intervals": tuple(b[1] - a[1] for a, b in zip(opening, opening[1:])),
        "opening_rhythm": tuple(n[0] for n in opening),
        "melodies": tuple(tuple(n[:3]) for n in notes),
        "root_routes": roots,
        "final_roots": roots[-2:],
        "final_rhythm": tuple(n[0] for n in notes if n[0] >= width * 7),
        "forms": tuple(s["section"] for s in info["sections"]),
        "trios": tuple(json.dumps(parts[name].get("patch", parts[name]["instrument"]), sort_keys=True)
                       for name in ("theme", "chords", "bass")),
        "patterns": tuple((b["chords"], b["bass"]) for b in info["bars"]),
        **{name: tuple(n[0] for n in parts[name]["notes"])
           for name in ("low", "mid", "high") if name in parts},
    }


def compare(styles, seeds, baseline=None):
    report = {}
    for style in styles:
        counts = {"develop03": {}, "develop": {}}
        for seed in range(1, seeds + 1):
            brief = {"version": 1, "style": style, "seed": seed}
            for mode in counts:
                request = dict(brief, generator=mode) if mode == "develop03" else brief
                result = run(EXE, "compose", request)
                if baseline and mode == "develop03":
                    old = run(baseline, "compose", brief)
                    if result["score"] != old["score"]:
                        raise ValueError(f"0.3 mismatch for {brief}")
                for key, value in features(result).items():
                    counts[mode].setdefault(key, set()).add(value)
        report[style] = {mode: {name: len(values) for name, values in metrics.items()}
                         for mode, metrics in counts.items()}
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seeds", type=int, default=100)
    parser.add_argument("--styles", nargs="+", default=["rock", "jazz", "silk"])
    parser.add_argument("--baseline", type=pathlib.Path, help="Optional v0.3 executable")
    args = parser.parse_args()
    if args.seeds < 1:
        parser.error("Use a positive seed count")
    print(json.dumps(compare(args.styles, args.seeds, args.baseline), indent=2))

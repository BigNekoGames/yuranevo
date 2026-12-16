"""Compare generated score structure. No audio, network or third-party packages."""

import argparse
import json
import pathlib
import statistics
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / ("lac.exe" if sys.platform == "win32" else "lac")


def run(engine, command, brief=None):
    args = [str(engine), command]
    if brief is not None:
        args.append("-")
    data = json.dumps(brief).encode() if brief is not None else None
    proc = subprocess.run(args, input=data, capture_output=True, timeout=30)
    if proc.returncode:
        raise RuntimeError((brief, proc.stdout[:500], proc.stderr[:200]))
    return json.loads(proc.stdout)


def phrases(notes, width, count, rhythm_only=False):
    groups = [[] for _ in range(count)]
    for beat, pitch, length, *_ in notes:
        event = (beat % width, length)
        if not rhythm_only:
            event += (pitch,)
        groups[int(beat // width)].append(event)
    return list(map(tuple, groups))


def measure(mode, styles, seeds, baseline):
    chords, symbols, durations, jumps, phrases_per_song = set(), set(), [], [], []
    repeats = rhythms = same = peak = 0
    per_style = {}
    for style in styles:
        width = style["beats_per_bar"]
        changes = set()
        for seed in range(1, seeds + 1):
            brief = dict(version=1, style=style["id"], key="D", bars=32, seed=seed)
            reply = run(EXE, "compose", dict(brief, generator=mode))
            score = reply["score"]
            if mode == "classic" and baseline:
                if score != run(baseline, "compose", brief)["score"]:
                    raise ValueError(f"v0.2 score mismatch for {brief}")
                same += 1
            durations.append(reply["elapsed_ms"])
            peak = max(peak, reply["peak_memory_bytes"])
            symbols.add(tuple(symbol for _, symbol in score["chords"]))
            changes.add(tuple(map(tuple, score["chords"])))
            notes = next(p["notes"] for p in score["parts"] if p["id"] == "theme")
            jumps.extend(abs(a[1] - b[1]) for a, b in zip(notes, notes[1:]))
            phrases_per_song.append(len(set(phrases(notes, width * 2, 16))))
            a, b, c, _ = phrases(notes, width * 8, 4)
            repeats += a == b == c
            a, b, c, _ = phrases(notes, width * 8, 4, rhythm_only=True)
            rhythms += a == b == c
        per_style[style["id"]] = len(changes)
        chords.update(changes)
    return {
        "songs": len(durations),
        "baseline_scores_matched": same if baseline and mode == "classic" else None,
        "unique_chord_sequences": len(symbols),
        "unique_chord_timelines": len(chords),
        "timelines_by_style": per_style,
        "three_identical_opening_8_bar_blocks": repeats,
        "same_rhythm_in_three_opening_8_bar_blocks": rhythms,
        "mean_distinct_2_bar_phrases_of_16": round(statistics.mean(phrases_per_song), 2),
        "largest_step_semitones": max(jumps),
        "steps_over_octave": sum(jump > 12 for jump in jumps),
        "melodic_steps": len(jumps),
        "median_engine_ms": statistics.median(durations),
        "peak_memory_bytes": peak,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seeds", type=int, default=10, help="positive count per style, from 1")
    parser.add_argument("--baseline", type=pathlib.Path, help="compare classic with a v0.2 binary")
    parser.add_argument("--mode", choices=["classic", "develop", "both"], default="both")
    args = parser.parse_args()
    if args.seeds < 1 or args.seeds > 4294967295:
        parser.error("seeds must be in 1..4294967295")
    if args.mode == "develop" and args.baseline:
        parser.error("baseline requires classic or both")
    styles = run(EXE, "styles")["styles"]
    modes = ["classic", "develop"] if args.mode == "both" else [args.mode]
    results = {m: measure(m, styles, args.seeds, args.baseline) for m in modes}
    print(json.dumps(results, indent=2))


if __name__ == "__main__":
    main()

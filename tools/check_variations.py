"""Exercise generated scores across styles, keys, lengths and loop boundaries.

Run on each OS and compare the JSON digests. This checks score portability.
WAV samples are intentionally outside this comparison.
"""

import argparse
import hashlib
import json
import subprocess

from measure_composition import EXE, run


KEYS = "C Db D Eb E F Gb G Ab A Bb B".split()
LENGTHS = (2, 3, 4, 7, 8, 9, 11, 12, 16, 31, 32, 64)
MODES = ("adaptive", "sparse", "full", "steady")


def batch(brief, count, vary):
    result = subprocess.run(
        [str(EXE), "candidates", "-", "--count", str(count), "--vary", vary],
        input=json.dumps(brief).encode(), capture_output=True, timeout=90,
    )
    if result.returncode:
        raise RuntimeError((brief, result.stdout[:500], result.stderr[:200]))
    bundle = json.loads(result.stdout)
    if len(bundle["candidates"]) != count or len(bundle["pairs"]) != count * (count - 1) // 2:
        raise ValueError(f"Incomplete batch for {brief}")
    if vary == "temperature":
        for take in bundle["candidates"]:
            if take["score"]["seed"] != brief.get("seed", 1):
                raise ValueError(f"Seed changed during temperature comparison for {brief}")
    return bundle["candidates"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--temperature", action="store_true", help="Keep seeds fixed and sweep 0 to 1")
    vary = "temperature" if parser.parse_args().temperature else "all"
    digest = hashlib.sha256()
    n = 0
    styles = run(EXE, "styles")["styles"]
    for style in styles:
        for i, key in enumerate(KEYS):
            brief = {
                "version": 1, "style": style["id"], "key": key, "bars": LENGTHS[i],
                "seed": i * 9277, "arrangement": MODES[i % 4],
                "density": (0, 0.65, 1)[i % 3], "loop": i % 5 == 0,
            }
            for take in batch(brief, 4, vary):
                digest.update(json.dumps(take["score"], sort_keys=True).encode())
                n += 1
    # The lower rock register must stay in range with passing bass notes.
    extra = 0
    for key in KEYS:
        stress = {"version": 1, "style": "rock", "key": key, "bars": 64, "complexity": 1}
        extra += len(batch(stress, 12, vary))
    print(json.dumps({"scores": n, "sha256": digest.hexdigest(), "extra_rock_scores": extra}))


if __name__ == "__main__":
    main()

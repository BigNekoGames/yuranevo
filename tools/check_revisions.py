"""Exercise every edit on each style. Compare expanded notes outside the edit."""
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from yuranevo import Engine

ACTIONS = ("regenerate", "counter", "imitate", "invert", "augment",
           "diminish", "reprise", "reharmonize", "harmonize")


def check(engine, style, seed, counts):
    brief = dict(version=1, style=style, seed=seed, bars=8)
    score = engine.call("compose", data=brief)["score"]
    source = engine.call("arrange", data=score)["score"]["parts"]
    for action in ACTIONS:
        options = {"bars": [3, 4]}
        if action == "regenerate":
            options["lock"] = ["theme"]
        elif action not in ("harmonize", "reharmonize"):
            options["source_bars"] = [1, 2]
        response = engine.revise(score, action, **options)
        result = response["score"]
        if action in ("regenerate", "counter", "imitate", "harmonize", "reharmonize"):
            if result["parts"][0] != score["parts"][0]:
                raise ValueError((style, seed, action, "theme changed"))
        start, end = response["revision"]["beats"]
        revised = engine.call("arrange", data=result)["score"]["parts"]

        def outside(track):
            return [n for n in track["notes"] if not start <= n[0] < end]

        tracks = {p["id"]: p for p in revised}
        for original in source:
            name = original["id"]
            if outside(original) != outside(tracks[name]):
                raise ValueError((style, seed, action, name, "notes outside edit changed"))
        counts[action] += 1


def main():
    client = Engine()
    counts = Counter()
    for style in client.call("styles")["styles"]:
        for seed in (1, 7, 284719):
            check(client, style["id"], seed, counts)
    print(sum(counts.values()), "edits checked", dict(counts))


if __name__ == "__main__":
    main()

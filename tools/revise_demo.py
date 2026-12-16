"""Render two A/B comparisons and an odd-meter example to a fresh directory."""
import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from yuranevo import Engine, Song


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path, help="new directory for JSON, MIDI and stereo WAV")
    out = parser.parse_args().destination
    out.mkdir(parents=True, exist_ok=False)
    engine = Engine()
    report = {}

    def save(name, score):
        piece = Song.from_dict(score, engine=engine)
        piece.save(out / (name + ".json"))
        piece.midi(out / (name + ".mid"))
        result = piece.render(out / (name + ".wav"), buffer_mib=16)
        report[name] = {
            "seconds": result["seconds"], "frames": result["frames"],
            "clipped": result["metrics"]["clipped"], "events": result["events"],
            "findings": piece.diagnose()["findings"],
        }
        print(name, round(result["seconds"], 2), "s")

    train = json.loads((ROOT / "docs/revise.json").read_bytes())
    revised = engine.call("revise", data=train)
    save("01-train-original", train["score"])
    save("02-train-bars-3-4", revised["score"])
    letter = engine.call("revise", data=(ROOT / "docs/harmonize.json").read_bytes())["score"]
    jazz = engine.revise(letter, "reharmonize", key="C", color="jazz")["score"]
    save("03-letter-plain", letter)
    save("04-letter-jazz", jazz)
    save("05-reed-lanterns", json.loads((ROOT / "docs/mixed-meter.json").read_bytes()))
    (out / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()

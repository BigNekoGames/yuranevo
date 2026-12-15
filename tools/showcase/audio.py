"""Build a gapless 48 kHz master and an integer-second timeline for YouTube."""
import json
import math
from pathlib import Path
import re
import os
import shutil
import subprocess

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
RATE = 48000
FF = os.getenv("FFMPEG") or shutil.which("ffmpeg")
LAC = ROOT / "build" / ("lac.exe" if (ROOT / "build/lac.exe").exists() else "lac")


def clock(seconds):
    return f"{seconds // 60:02}:{seconds % 60:02}"


def render(score, out):
    """Measure integrated loudness and true peak before applying a constant gain."""
    result = json.loads(subprocess.check_output(
        [LAC, "render", score, "--jobs", "2", "-o", out]))
    data = subprocess.run([FF, "-hide_banner", "-nostdin", "-nostats", "-i", out,
                           "-af", "ebur128=peak=true:framelog=verbose", "-f", "null", "-"],
                          check=True, capture_output=True)
    summary = data.stderr.decode(errors="replace").split("Summary:")[-1]
    loudness = float(re.search(r"I:\s+(-?[\d.]+) LUFS", summary)[1])
    peak = float(re.search(r"Peak:\s+(-?[\d.]+) dBFS", summary)[1])
    gain = min(-16 - loudness, -1.8 - peak)
    raw = subprocess.check_output([FF, "-v", "error", "-i", out, "-ac", "2",
                                   "-ar", str(RATE), "-f", "f32le", "-"])
    pcm = np.frombuffer(raw, "<f4").reshape(-1, 2) * (10 ** (gain / 20))
    if not result["ok"] or abs(len(pcm) / RATE - result["frames"] / result["sample_rate"]) > .001:
        raise ValueError(f"Render length mismatch: {score}")
    if not 0 < np.max(np.abs(pcm)) < 1:
        raise ValueError(f"Unexpected peak: {score}")
    return pcm, dict(lufs=loudness, true_peak=peak, gain_db=round(gain, 2))


def chapter(pcm):
    """Play short studies twice. Keep exact loop joins and fade only the outer edges."""
    copies = 2 if len(pcm) < RATE * 10 else 1
    clip = np.tile(pcm, (copies, 1))
    clip[:96] *= np.linspace(0, 1, 96)[:, None]
    clip[-1200:] *= np.linspace(1, 0, 1200)[:, None]
    length = max(11, math.ceil(len(clip) / RATE + .65))
    audio = np.zeros((RATE * length, 2), "<f4")
    lead = RATE // 5
    audio[lead:lead + len(clip)] = clip
    return audio, copies, length


def make_audio(dst):
    tracks = json.loads((HERE / "tracks.json").read_text(encoding="utf8"))
    keys = [row[0] for row in tracks]
    if len(set(keys)) != len(keys) or set(keys) != {p.stem for p in (ROOT / "media/audio").glob("*.mp3")}:
        raise ValueError("List each audio example in tracks.json exactly once")
    timeline, cursor = [], 0
    if not FF or not LAC.is_file():
        raise FileNotFoundError("Build lac and set the FFMPEG executable path first")
    dst.mkdir(parents=True, exist_ok=False)
    with (dst / "master.f32").open("xb") as master:
        for number, (key, style, ja) in enumerate(tracks, 1):
            score = ROOT / "media/scores" / (key + ".json")
            if not score.exists():
                score = ROOT / "examples" / score.name
            meta = json.loads(score.read_bytes())
            signal, stats = render(score, dst / f"{key}.wav")
            audio, repeats, length = chapter(signal)
            audio.tofile(master)
            info = dict(number=number, key=key, style=style, ja=ja, title=meta["title"],
                        start=cursor, length=length, repeats=repeats, bpm=meta["bpm"],
                        parts=len(meta["parts"]), **stats)
            timeline.append(info)
            print(clock(cursor), key, length, stats, flush=True)
            cursor += length
    (dst / "timeline.json").write_text(json.dumps(timeline, ensure_ascii=False, indent=2), encoding="utf8")
    return timeline


if __name__ == "__main__":
    import sys
    make_audio(Path(sys.argv[1]))

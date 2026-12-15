"""Read the whole MP4 back. Verify chapter boundaries, audio alignment and picture length."""
import json
from pathlib import Path
import re
import subprocess
import sys

import numpy as np

from audio import RATE, FF, clock
from video import FPS


def check(dst):
    video = dst / "Yuranevo.mp4"
    timeline = json.loads((dst / "timeline.json").read_bytes())
    master = np.memmap(dst / "master.f32", dtype="<f4", mode="r").reshape(-1, 2)
    info = subprocess.run([FF, "-hide_banner", "-i", video], capture_output=True)
    chapters = re.findall(r"Chapter #0:\d+: start ([\d.]+), end ([\d.]+)", info.stderr.decode(errors="replace"))
    stamps = (dst / "chapters.txt").read_text(encoding="utf8").splitlines()
    assert len(timeline) == len(chapters) == len(stamps) >= 3
    cmd = [FF, "-v", "error", "-xerror", "-i", video, "-map", "0:a:0", "-f", "f32le", "-"]
    peak, minimum = 0, 1
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as decoder:
        cursor = 0
        for item, (start, end), label in zip(timeline, chapters, stamps):
            length = item["length"]
            assert float(start) == cursor == item["start"] and float(end) == cursor + length
            assert length >= 10 and label.startswith(clock(cursor)+" "+item["title"])
            chunk = decoder.stdout.read(length * RATE * 2 * 4)
            samples = np.frombuffer(chunk, "<f4").reshape(-1, 2)
            ref = master[cursor * RATE:(cursor + length) * RATE]
            assert samples.shape == ref.shape and np.isfinite(samples).all()
            similarity = np.sum(samples * ref) / np.sqrt(np.sum(samples ** 2) * np.sum(ref ** 2))
            assert similarity > .97, (label, similarity)
            peak = max(peak, float(np.abs(samples).max()))
            minimum = min(minimum, float(similarity))
            cursor += length
        assert len(decoder.stdout.read()) <= 1024 * 8 and decoder.wait() == 0
    assert peak < 1 and cursor * RATE == len(master)
    print(len(timeline), "chapters", clock(cursor), "peak", peak, "min correlation", minimum, flush=True)
    data = subprocess.check_output([FF, "-v", "error", "-xerror", "-threads", "4", "-i", video,
                                    "-map", "0:v", "-progress", "pipe:1", "-f", "null", "-"])
    frames = int(re.findall(rb"frame=(\d+)", data)[-1])
    assert frames == cursor * FPS, frames
    print(frames, "frames checked")


if __name__ == "__main__":
    check(Path(sys.argv[1]))

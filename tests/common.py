"""Black-box helpers. No bindings or Python audio dependencies are needed."""

import json
import pathlib
import subprocess
import sys
import tempfile
import unittest
import wave

ROOT = pathlib.Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / ("lac.exe" if sys.platform == "win32" else "lac")


def song(**changes):
    score = {
        "version": 1,
        "title": "テスト",
        "bpm": 120,
        "beats": 2,
        "seed": 7,
        "tail": 0.25,
        "parts": [{"id": "tune", "instrument": "piano", "notes": [[0, "A4", 0.75], [1, 64, 0.5, 0.7]]}],
    }
    score.update(changes)
    return score


def synth(**changes):
    patch = {
        "osc": [{"wave": "sine", "phase": 0}],
        "amp": {"attack": 0.004, "decay": 0, "sustain": 1, "release": 0.1},
        "filter": {"cutoff": 10000, "resonance": 0, "env": 0, "key": 0},
        "drive": 0,
        "routes": [],
    }
    part = {
        "id": "solo",
        "instrument": "synth",
        "patch": patch,
        "notes": [[0, "A4", 1.5, 0.7]],
        "room": 0,
    }
    part.update(changes)
    return part


def pcm(path):
    with wave.open(str(path), "rb") as f:
        assert (f.getnchannels(), f.getsampwidth(), f.getcomptype()) == (2, 3, "NONE")
        n = f.getnframes()
        frames = f.readframes(n)
        assert len(frames) == n * 6
        samples = [
            int.from_bytes(frames[i : i + 3], "little", signed=True) for i in range(0, len(frames), 3)
        ]
        return f.getframerate(), samples[::2], samples[1::2]


class Case(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix="lac-test-")
        self.addCleanup(self.tmp.cleanup)
        self.dir = pathlib.Path(self.tmp.name)

    def cli(self, *args, score=None, code=0):
        data = score if isinstance(score, bytes) else json.dumps(score, ensure_ascii=False).encode()
        proc = subprocess.run(
            [str(EXE), *args], input=data, capture_output=True, cwd=self.dir, timeout=90
        )
        self.assertEqual(proc.returncode, code, (proc.stdout[:512], proc.stderr[:256]))
        self.assertEqual(proc.stderr, b"")
        result = json.loads(proc.stdout)
        self.assertEqual(result["ok"], code == 0)
        return result

    def render(self, score, name="out.wav", *args):
        return self.cli("render", "-", "-o", name, *args, score=score)

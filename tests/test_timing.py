"""Fit to the nearest PCM sample while keeping the source arrangement."""

import json
import wave

from common import Case, song


class Timing(Case):
    def test_rational_video_rate_and_wav(self):
        for sr in (44100, 48000, 96000):
            with self.subTest(sample_rate=sr):
                source = song(sample_rate=sr)
                result = self.cli("fit", "-", "--frames", "49", "--fps", "30000/1001", score=source)
                samples = round(49 * 1001 * sr / 30000)
                self.assertEqual(result["target_samples"], samples)
                self.assertEqual(result["frames"], samples)
                fitted = result["score"]
                self.assertEqual(fitted, dict(source, bpm=result["bpm"]))
                self.render(fitted, f"video-{sr}.wav")
                with wave.open(str(self.dir / (f"video-{sr}.wav")), "rb") as f:
                    self.assertEqual(f.getnframes(), samples)

    def test_tail_and_loop(self):
        result = self.cli("fit", "-", "--seconds", "1.75", "-o", "short.json", score=song())
        self.assertEqual(result["bpm"], 80)
        self.assertEqual(result["frames"], 84000)
        self.assertEqual(json.loads((self.dir / "short.json").read_bytes())["bpm"], 80)
        s = song(loop=True, tail=0)
        result = self.cli("fit", "-", "--frames", "48", "--fps", "24", score=s)
        self.assertEqual(result["bpm"], 60)
        self.assertTrue(result["score"]["loop"])

    def test_invalid_targets(self):
        for args in [
            [],
            ["--fps", "24"],
            ["--frames", "42"],
            ["--seconds", "-1"],
            ["--frames", "22", "--fps", "1/0"],
            ["--frames", "5", "--fps", "9/4/3"],
            ["--seconds", "1", "--seconds", "2"],
            ["--frames", "3", "--fps", "30", "--seconds", "1"],
        ]:
            with self.subTest(args=args):
                result = self.cli("fit", "-", *args, score=song(), code=2)
                self.assertEqual(result["error"]["code"], "usage")
        error = self.cli("fit", "-", "--seconds", "0.3", "-o", "bad.json", score=song(), code=3)[
            "error"
        ]
        self.assertEqual(error["code"], "duration")
        self.assertFalse((self.dir / "bad.json").exists())

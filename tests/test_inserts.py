"""Insert order, bypass, serialization and periodic DSP."""

import hashlib

from common import Case, pcm, song, synth
from test_audio import FULL, rms


class Inserts(Case):
    def test_each_effect_and_transparent_bypass(self):
        chain = self.cli("catalog")["inserts"]
        self.assertEqual(len(chain), 12)
        self.render(song(parts=[synth()]), "dry.wav")
        reference = (self.dir / "dry.wav").read_bytes()
        signatures = set()
        for name, spec in chain.items():
            with self.subTest(name=name):
                fx = {"type": name}
                score = song(parts=[synth(inserts=[fx])])
                expanded = self.cli("arrange", "-", score=score)["score"]
                stored = expanded["parts"][0]["inserts"][0]
                self.assertEqual(set(stored), {"type", *spec["controls"]})
                path = name + ".wav"
                self.render(expanded, path)
                data = (self.dir / path).read_bytes()
                self.assertNotEqual(data, reference)
                signatures.add(hashlib.sha256(data).hexdigest())
                _, x, y = pcm(self.dir / path)
                self.assertGreater(rms(x + y) / FULL, 0.003)
                self.assertLess(max(map(abs, x + y)) / FULL, 0.794329)
                fx["mix"] = 0
                self.render(score, "zero-" + path)
                self.assertEqual((self.dir / ("zero-" + path)).read_bytes(), reference)
        self.assertEqual(len(signatures), 12)

    def test_order_and_stem_replay(self):
        fx = [{"type": "lowpass", "hz": 550}, {"type": "drive", "drive_db": 21}, {"type": "flanger"}]
        s = song(parts=[synth(inserts=fx)])
        self.render(s, "a.wav", "--stems", "stems")
        expanded = self.cli("arrange", "-", score=s)["score"]
        self.render(expanded, "b.wav")
        fx.reverse()
        self.render(s, "c.wav")
        a = (self.dir / "a.wav").read_bytes()
        self.assertEqual(a, (self.dir / "b.wav").read_bytes())
        self.assertNotEqual(a, (self.dir / "c.wav").read_bytes())

    def test_continuous_loop_and_delayed_history(self):
        fx = [
            {"type": "rotary", "rate_hz": 3},
            {"type": "chorus", "rate_hz": 1},
            {"type": "phaser", "rate_hz": 2},
        ]
        p = synth(notes=[[1.5, 69, 0.5]], inserts=fx)
        one = self.render(song(parts=[p], loop=True, tail=0), "loop.wav")
        p["cycle"] = 2
        long = self.render(song(parts=[p], beats=14), "long.wav")
        scale = one["metrics"]["gain"] / long["metrics"]["gain"]
        _, x, _ = pcm(self.dir / "loop.wav")
        _, y, _ = pcm(self.dir / "long.wav")
        self.assertGreater(rms(x[:1200]), 0.005 * FULL)
        reference = y[5 * 48000 : 6 * 48000]
        self.assertLess(max(abs(a - b * scale) for a, b in zip(x, reference)), 8)
        self.assertLess(abs(x[0] - x[-1]), 0.045 * FULL)

    def test_validated_controls(self):
        for fx, path in [
            ([{"type": "x"}], "/0/type"),
            ([{"type": "eq", "ratio": 1}], "/0/ratio"),
            ([{"type": "crusher", "bits": 5.5}], "/0/bits"),
            ([{"type": "drive"}] * 7, ""),
            ([{"type": "compressor", "mix": 2}], "/0/mix"),
        ]:
            with self.subTest(path=path):
                error = self.cli("validate", "-", score=song(parts=[synth(inserts=fx)]), code=3)[
                    "error"
                ]
                self.assertEqual(error["path"], "/parts/0/inserts" + path)

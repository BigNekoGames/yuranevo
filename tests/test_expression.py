"""Sample the audio, as well as the serialized musical intent."""

import math

from common import Case, pcm, song, synth
from test_audio import FULL, crossing_hz, rms


class Expression(Case):
    def test_tuning_and_anchor(self):
        for name, ratio in (
            ("equal", 2 ** (7 / 12)),
            ("pythagorean", 1.5),
            ("just", 1.5),
            ("quarter_comma", 5**0.25),
        ):
            with self.subTest(system=name):
                cents = self.cli("tuning", name, "D")["tuning_cents"]
                self.assertEqual(cents[9], 0)
                self.assertAlmostEqual(2 ** ((700 + cents[9] - cents[2]) / 1200), ratio)
                s = song(temperament={"system": name, "root": "D"})
                self.assertEqual(self.cli("arrange", "-", score=s)["score"]["tuning_cents"], cents)
        self.assertEqual(self.cli("tuning", "unknown", code=3)["error"]["path"], "/temperament/system")
        conflict = song(tuning_cents=[0] * 12, temperament={"system": "equal"})
        self.assertEqual(
            self.cli("validate", "-", score=conflict, code=3)["error"]["path"], "/tuning_cents"
        )

    def test_pitch_and_pressure_inside_one_gate(self):
        exp = {
            "bend": [[0, 0], [0.25, 0], [0.35, 200], [0.6, 200], [0.68, -100], [1, -100]],
            "pressure": [[0, 0.25], [0.25, 0.25], [0.35, 1], [0.6, 1], [0.68, 0.5], [1, 0.5]],
        }
        score = song(parts=[synth(notes=[[0, "A4", 2, 0.65, "normal", exp]])])
        self.render(score)
        sr, left, _ = pcm(self.dir / "out.wav")
        levels = []
        for start, cents in ((0.06, 0), (0.39, 200), (0.75, -100)):
            window = left[round(sr * start) : round(sr * (start + 0.16))]
            measured = crossing_hz(window, sr)
            self.assertLess(abs(1200 * math.log2(measured / 440) - cents), 0.75)
            levels.append(rms(window))
        self.assertAlmostEqual(levels[1] / levels[0], 4, delta=0.05)
        self.assertAlmostEqual(levels[1] / levels[2], 2, delta=0.05)
        self.assertLess(max(abs(a - b) for a, b in zip(left, left[1:])), 0.09 * FULL)

    def test_part_override_reset_and_repeat(self):
        p = {
            "instrument": "koto",
            "id": "p",
            "expression": "press",
            "cycle": 2,
            "notes": [
                [0, 60, 0.7],
                [0.8, 62, 0.5, 0.45, "short", "plain"],
                [1.5, 64, 0.5, 0.63, "normal", "shake"],
            ],
        }
        score = song(parts=[p], beats=4)
        expanded = self.cli("arrange", "-", score=score)["score"]
        notes = expanded["parts"][0]["notes"]
        self.assertEqual(len(notes), 6)
        self.assertIn("bend", notes[0][5])
        self.assertEqual(notes[1][4:], ["short"])
        self.assertIn("vibrato", notes[2][5])
        self.assertEqual(notes[0][5], notes[3][5])
        self.render(score, "part.wav")
        self.render(expanded, "flat.wav")
        self.assertEqual((self.dir / "part.wav").read_bytes(), (self.dir / "flat.wav").read_bytes())

    def test_voice_articulation_and_breath_change_the_spectrum(self):
        def difference(voice, exp, name):
            part = {
                "id": "test",
                "instrument": voice,
                "room": 0,
                "expression": exp,
                "notes": [[0, 62, 1.8]],
            }
            self.render(song(parts=[part]), name)
            _, x, _ = pcm(self.dir / name)
            x = x[4500:30000]
            return rms([a - b for a, b in zip(x, x[1:])]) / rms(x)

        open_vowel = difference("vox_solo", {"phones": [[0, "a"]]}, "a.wav")
        hiss = difference("vox_solo", {"phones": [[0, "s"]]}, "s.wav")
        self.assertGreater(hiss, open_vowel * 2)
        dry = difference("flute", "plain", "dry.wav")
        breath = difference("flute", {"breath": [[0, 0.9]]}, "wet.wav")
        self.assertGreater(breath, dry * 1.2)

    def test_catalog_gestures(self):
        cat = self.cli("catalog")
        self.assertEqual(len(cat["expression"]["presets"]), 15)
        for name, data in cat["expression"]["presets"].items():
            with self.subTest(name=name):
                self.assertEqual(self.cli("gesture", name)["expression"], data)
                p = {"id": "sing", "instrument": "vox_air", "expression": name, "pattern": "hold"}
                a = self.cli("arrange", "-", score=song(parts=[p], chords=[[0, "Em"]]))
                self.assertTrue(all(len(n) == 6 for n in a["score"]["parts"][0]["notes"]))

    def test_errors_name_the_broken_field(self):
        for instrument, expression, path in [
            ("kick", "shake", ""),
            ("tines", {"phones": [[0, "a"]]}, "/phones"),
            ("vox_air", {"phones": [[0, "z"]]}, "/phones/0/1"),
            ("flute", {"breath": [[0, 0.3], [0, 0.5]]}, "/breath/1/0"),
            ("kora", {"bend": [[0, -1201]]}, "/bend/0/1"),
            ("lead", {"pressure": [[0, 1]] * 33}, "/pressure"),
            ("viola", {"vibrato": {"cents": 23, "hz": 0}}, "/vibrato/hz"),
            ("vox_solo", {}, ""),
        ]:
            with self.subTest(instrument=instrument):
                part = {
                    "id": "a",
                    "instrument": instrument,
                    "notes": [[0, "x" if instrument == "kick" else 61, 1, 0.8, "normal", expression]],
                }
                error = self.cli("validate", "-", score=song(parts=[part]), code=3)["error"]
                self.assertEqual(error["path"], "/parts/0/notes/0/5" + path)

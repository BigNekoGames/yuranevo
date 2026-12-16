"""Regression tests for seeded development and v0.2 score reproduction."""

import hashlib
import json

from common import Case, ROOT
from yuranevo import Song


def theme(score):
    return next(p["notes"] for p in score["parts"] if p["id"] == "theme")


def phrase(notes, start, width, rhythm_only=False):
    return [
        (beat - start, length, None if rhythm_only else pitch)
        for beat, pitch, length, *_ in notes
        if start <= beat < start + width
    ]


class Development(Case):
    def compose(self, **changes):
        return self.cli("compose", "-", score={"version": 1, **changes})

    def test_reproduce_release(self):
        # SHA-256 of the complete parsed v0.2.0 scores (sorted keys, ASCII JSON).
        goldens = {
            "sand": "938f87f86b04d56fd70745062dc44a63e7e70a2c09076381da857e3673a5c851",
            "jazz": "5b2936444f0be1cbb2da9d9c02bb31b8942b1e9488e2d206afd8ba8357ac9fd4",
            "rock": "6d618ec730a9f5594c41c8e5d526f73c0adc578e9866469ee7f4bfaca65a26b3",
        }
        for style, expected in goldens.items():
            result = self.compose(style=style, generator="classic", bars=8, key="B", seed=7)
            data = json.dumps(result["score"], sort_keys=True).encode()
            self.assertEqual(hashlib.sha256(data).hexdigest(), expected)
            self.assertEqual(result["composition"]["generator"], "classic")

    def test_form_and_catalog(self):
        cat = self.cli("styles")
        props = json.loads((ROOT / "schema/brief.v1.schema.json").read_bytes())["properties"]
        self.assertEqual(cat["generators"], props["generator"]["enum"])
        section = props["structure"]["items"]["properties"]["section"]
        self.assertEqual(cat["sections"], section["enum"])
        info = self.compose(form="ACD", bars=7)["composition"]
        self.assertEqual(info["generator"], "develop")
        self.assertEqual([s["section"] for s in info["sections"]], list("ACDA"))
        self.assertEqual([s["bars"] for s in info["sections"]], [2, 2, 2, 1])
        self.assertFalse(info["progression_repeats"])

    def test_example_and_python_wrapper(self):
        brief = json.loads((ROOT / "docs/after-hours.json").read_bytes())
        result = self.compose(**brief)
        self.assertEqual(result["score"]["beats"], 224)
        sections = result["composition"]["sections"]
        self.assertEqual([s["start_bar"] for s in sections], [1, 5, 13, 21, 37, 45, 53])
        self.assertEqual([s["key"] for s in sections[4:]], ["Ab", "Eb", "Eb"])
        song = Song.compose(brief)
        self.assertEqual(song.info["composition"], result["composition"])
        self.assertEqual(song.to_dict(), result["score"])
        self.assertEqual(self.compose(**brief, bars=56)["score"], song.to_dict())
        # The first two bars of the theme return in rhythm after the key change.
        notes = theme(result["score"])
        self.assertEqual(phrase(notes, 16, 8, True), phrase(notes, 176, 8, True))
        self.assertNotEqual(phrase(notes, 16, 32), phrase(notes, 176, 32))
        expanded = self.cli("arrange", "-", score=result["score"])["score"]
        self.assertTrue(all("notes" in p for p in expanded["parts"]))

    def test_two_chord_vamp_is_intentional(self):
        brief = dict(style="sand", progression=["Dm7", "G/B"], bars=7, seed=17)
        result = self.compose(**brief)
        score = result["score"]
        self.assertTrue(result["composition"]["progression_repeats"])
        self.assertEqual(score["chords"], [[i * 3.5, brief["progression"][i % 2]] for i in range(7)])
        self.assertEqual(score, self.compose(**brief, complexity=1)["score"])
        self.assertFalse(self.compose(progression=["D", "G"], bars=2)["composition"]["progression_repeats"])
        self.assertEqual(theme(score)[-1][1] % 12, 2)

    def test_variation_does_not_rewrite_harmony(self):
        base = dict(seed=13, style="jazz", key="F", bars=24, form="AABA")
        plain = self.compose(**base, complexity=0, variation=0)["score"]
        rich = self.compose(**base, complexity=1, variation=0)["score"]
        varied = self.compose(**base, complexity=1, variation=1)["score"]
        self.assertEqual(len(plain["chords"]), 24)
        self.assertGreater(len(rich["chords"]), 24)
        self.assertTrue(any("/" in name for _, name in rich["chords"]))
        self.assertEqual(rich["chords"], varied["chords"])
        self.assertNotEqual(theme(rich), theme(varied))
        self.assertEqual(phrase(theme(rich), 0, 4), phrase(theme(varied), 0, 4))

    def test_default_32_bar_development(self):
        for style in self.cli("styles")["styles"]:
            with self.subTest(style=style["id"]):
                base = dict(style=style["id"], bars=32)
                first = self.compose(**base, seed=1)["score"]
                other = self.compose(**base, seed=2)["score"]
                self.assertNotEqual(first["chords"], other["chords"])
                self.assertEqual(first, self.compose(**base, seed=1, generator="develop")["score"])
                notes = theme(first)
                width = 8 * style["beats_per_bar"]
                opening = phrase(notes, 0, width)
                self.assertTrue(any(phrase(notes, k * width, width) != opening for k in (1, 2)))
                self.assertTrue(all(48 <= n[1] <= 86 for n in notes))
                self.assertLessEqual(max(abs(a[1] - b[1]) for a, b in zip(notes, notes[1:])), 12)

    def test_limits_loops_and_render(self):
        parts = [{"section": name, "bars": 1} for name in ("verse", "chorus")] * 32
        result = self.compose(structure=parts, seed=4294967295, density=1, style="odd", loop=True,
                              complexity=1, variation=1, motif=[-12, 12])
        self.assertEqual(result["score"]["beats"], 320)
        self.assertEqual(result["score"]["tail"], 0)
        self.assertTrue(self.cli("validate", "-", score=result["score"])["loop"])
        short = self.compose(style="sand", bars=2, key="Cb", seed=0, density=0, motif=[-12])["score"]
        self.assertEqual(short["beats"], 7)
        self.assertEqual(theme(short)[-1][1] % 12, 11)
        self.assertEqual(self.render(short)["metrics"]["clipped"], 0)

    def test_reject_ambiguous_plans_with_paths(self):
        part = {"section": "theme", "bars": 4}
        for changes, path in [
            (dict(generator="bad"), "/generator"),
            (dict(variation=-0.01), "/variation"),
            (dict(complexity=1.1), "/complexity"),
            (dict(generator="classic", variation=0), "/variation"),
            (dict(generator="classic", structure=[part]), "/structure"),
            (dict(structure=[part], form="A"), "/form"),
            (dict(structure=[part], bars=8), "/bars"),
            (dict(structure=[]), "/structure"),
            (dict(structure=[dict(part, bars=1)]), "/structure"),
            (dict(structure=[part, dict(part, bars=61)]), "/structure/1/bars"),
            (dict(structure=[dict(part, bars=2.5)]), "/structure/0/bars"),
            (dict(structure=[{"bars": 2}]), "/structure/0/section"),
            (dict(structure=[dict(part, section="bad")]), "/structure/0/section"),
            (dict(structure=[dict(part, key="H")]), "/structure/0/key"),
            (dict(structure=[dict(part, key="G")], progression=["D"]), "/structure/0/key"),
            (dict(structure=[dict(part, typo=True)]), "/structure/0/typo"),
        ]:
            with self.subTest(changes=changes):
                error = self.cli("compose", "-", score=dict(version=1, **changes), code=3)["error"]
                self.assertEqual(error["path"], path)

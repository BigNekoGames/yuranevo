"""Provider-neutral composition, search and synth controls."""

import json
from collections import Counter
from common import Case, ROOT, song, synth, pcm
from test_audio import rms


class Composition(Case):
    def test_inventory_is_directly_playable(self):
        bank = self.cli("sounds")
        items = bank["sounds"]
        self.assertEqual(bank["count"], 352)
        self.assertEqual(len({s["id"] for s in items}), 352)
        self.assertEqual(
            Counter(s["kind"] for s in items), {"instrument": 160, "patch": 128, "drum": 64}
        )
        self.assertEqual({s["gm_program_0"] for s in items if s["kind"] != "drum"}, set(range(128)))
        self.assertTrue(set(range(35, 82)) <= {s["midi_key"] for s in items if s["kind"] == "drum"})
        self.assertIn("shamisen", [s["id"] for s in self.cli("sounds", "三味線")["sounds"]])
        self.assertIn("alto_sax", [s["id"] for s in self.cli("sounds", "SAX")["sounds"]])
        self.assertEqual(self.cli("sounds", "unlikely")["count"], 0)
        cat = self.cli("catalog")
        self.assertEqual(set(cat["synth"]["info"]), set(cat["synth"]["presets"]))
        for item in items:
            self.assertTrue(item["label_ja"])
            if item["kind"] == "patch":
                self.assertEqual(item["part"], {"instrument": "synth", "patch": item["id"]})
            else:
                self.assertEqual(item["part"], {"instrument": item["id"]})
        for sound in ("darbuka", "ah_chorus", "tubular_bell"):
            result = self.cli("audition", sound, "-o", sound + ".wav")
            score = result["score"]
            self.render(score, sound + "-copy.wav")
            self.assertEqual(
                (self.dir / (sound + ".wav")).read_bytes(),
                (self.dir / (sound + "-copy.wav")).read_bytes(),
            )

    def test_styles_and_scales_are_executable(self):
        catalog = self.cli("styles")
        schema = json.loads((ROOT / "schema/brief.v1.schema.json").read_bytes())["properties"]
        self.assertEqual(schema["style"]["enum"], [s["id"] for s in catalog["styles"]])
        self.assertEqual(schema["scale"]["enum"], list(catalog["scales"]))
        self.assertEqual(len(schema["lead"]["enum"]), 288)
        self.assertEqual((len(catalog["styles"]), len(catalog["scales"])), (128, 25))
        phrases = set()
        for style in catalog["styles"]:
            with self.subTest(style=style["id"]):
                brief = {
                    "version": 1,
                    "style": style["id"],
                    "seed": 99,
                    "bars": 6,
                    "form": "ABC",
                    "loop": True,
                }
                source = self.cli("compose", "-", score=brief)["score"]
                self.assertEqual(source["beats"], 6 * style["beats_per_bar"])
                self.assertTrue(self.cli("validate", "-", score=source)["loop"])
                phrases.add(tuple(row[0] for row in source["parts"][0]["notes"]))
        self.assertGreaterEqual(len(phrases), 13)
        for scale in catalog["scales"]:
            self.cli("compose", "-", score={"version": 1, "scale": scale, "key": "Cb", "bars": 2})

    def test_brief_is_editable_and_repeatable(self):
        brief = {
            "version": 1,
            "style": "sand",
            "title": "風",
            "key": "F#",
            "lead": "amber",
            "motif": [0, 2, 4, 1],
            "bars": 4,
            "seed": 414,
            "progression": ["F#m7", "E/G#"],
            "bpm": 115,
        }
        first = self.cli("compose", "-", score=brief)["score"]
        self.cli("compose", "-", "-o", "take.json", score=brief)
        self.assertEqual(first, json.loads((self.dir / "take.json").read_bytes()))
        self.assertEqual(first["chords"], [[0, "F#m7"], [3.5, "E/G#"], [7, "F#m7"], [10.5, "E/G#"]])
        self.assertEqual(first["parts"][0]["patch"], "amber")
        second = self.cli("compose", "-", score=dict(brief, seed=417))["score"]
        self.assertNotEqual(first["parts"][0]["notes"], second["parts"][0]["notes"])
        self.assertEqual(first["chords"], second["chords"])
        self.cli("compose", "-", "-o", "take.json", score=brief, code=4)
        self.assertEqual(first, json.loads((self.dir / "take.json").read_bytes()))

    def test_bad_briefs(self):
        for changes, path in [
            ({"scale": "missing"}, "/scale"),
            ({"form": "ax"}, "/form"),
            ({"style": "missing"}, "/style"),
            ({"lead": "kick"}, "/lead"),
            ({"progression": ["G", "?"]}, "/progression/1"),
            ({"motif": [2, 13]}, "/motif/1"),
            ({"bpm": 321}, "/bpm"),
            ({"typo": 0}, "/typo"),
        ]:
            with self.subTest(path=path):
                error = self.cli("compose", "-", score=dict(version=1, **changes), code=3)["error"]
                self.assertEqual(error["path"], path)

    def test_morph_and_ring_are_audible_and_editable(self):
        part = synth()
        patch = part["patch"]
        patch["osc"][0]["wave_to"] = "comb"
        patch["osc"].append({"wave": "sine", "semi": 7, "level": 0, "phase": 0})

        def audio(name, **parameters):
            p = dict(part, patch=dict(patch, **parameters))
            self.render(song(parts=[p]), name)
            return pcm(self.dir / name)[1][4800:28000]

        base = audio("base.wav")
        for name, params in [
            ("ring", dict(ring=1)),
            ("morph", dict(morph=1)),
            ("mod", dict(routes=[{"from": "env", "to": "morph", "amount": 1}])),
        ]:
            changed = audio(name + ".wav", **params)
            self.assertGreater(rms([a - b for a, b in zip(base, changed)]) / rms(base), 0.035)
        catalog = self.cli("catalog")["synth"]
        self.assertEqual(len(catalog["waves"]), 16)
        self.assertTrue({"morph", "ring"} <= set(catalog["targets"]))
        self.assertEqual(len({json.dumps(v, sort_keys=True) for v in catalog["presets"].values()}), 128)
        for param in ("morph", "ring"):
            p = dict(part, patch=dict(patch, **{param: 1.01}))
            self.assertEqual(
                self.cli("validate", "-", score=song(parts=[p]), code=3)["error"]["path"],
                "/parts/0/patch/" + param,
            )

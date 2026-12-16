"""Acoustic playback, regional scale maps and editable ornaments."""

import hashlib
import json
from common import Case, ROOT, pcm, song, synth
from test_audio import crossing_hz


NEW = """
hichiriki ryuteki dizi suona khaen quena shehnai zurna shawm crumhorn
morin_khuur kokyu kamancheh sarangi nyckelharpa rebec biwa sanshin guqin
ruan sarod tanpura theorbo vihuela baglama ngoni valiha kantele
yangqin khim cimbalom kulintang
""".split()


class World(Case):
    def compose(self, **options):
        return self.cli("compose", "-", score={"version": 1, "bars": 4, **options})

    def test_all_new_models_render_a_distinct_phrase(self):
        hashes = set()
        for name in NEW:
            with self.subTest(name=name):
                part = dict(id="solo", instrument=name, notes=[[0, 60, .55], [.6, 67, 1.2]])
                report = self.render(song(parts=[part], performance="acoustic"), name + ".wav")
                self.assertEqual(report["metrics"]["clipped"], 0)
                self.assertGreater(report["metrics"]["rms"], .001)
                hashes.add(hashlib.sha256((self.dir / (name + ".wav")).read_bytes()).digest())
        self.assertEqual(len(hashes), 32)

    def test_acoustic_replay_and_live_differ(self):
        for instrument in ("piano", "cello", "brass", "violin", "shakuhachi", "koto", "biwa"):
            with self.subTest(instrument=instrument):
                doc = song(parts=[dict(id="a", instrument=instrument, notes=[[0, 60, 1.8]])])
                for mode, name in (("live", "old"), ("acoustic", "a"), ("acoustic", "b")):
                    self.render(dict(doc, performance=mode), instrument + name + ".wav")
                new = (self.dir / (instrument + "a.wav")).read_bytes()
                self.assertEqual(new, (self.dir / (instrument + "b.wav")).read_bytes())
                self.assertNotEqual(new, (self.dir / (instrument + "old.wav")).read_bytes())

    def test_catalog_and_schema(self):
        score = json.loads((ROOT / "schema/score.v1.schema.json").read_bytes())["$defs"]
        brief = json.loads((ROOT / "schema/brief.v1.schema.json").read_bytes())["properties"]
        bank = self.cli("catalog")
        self.assertEqual(brief["lead"]["enum"], [s["id"] for s in self.cli("sounds")["sounds"]
                                                  if s["kind"] != "drum"])
        self.assertEqual(brief["lead_gesture"]["enum"], ["plain", *bank["expression"]["presets"]])
        self.assertEqual(brief["lead_gesture"]["enum"], score["expression"]["oneOf"][0]["enum"])
        self.assertEqual(brief["temperament"], score["score"]["properties"]["temperament"])
        self.assertEqual(brief["temperament"]["properties"]["system"]["enum"], bank["temperament"]["systems"])
        winds = score["part"]["allOf"][4]["if"]["properties"]["instrument"]["enum"]
        self.assertEqual(set(winds), {s["id"] for s in bank["instruments"] if s["family"] == "wind"})

    def test_tuning_follows_key_and_is_audible(self):
        for scale, expected in (
            ("slendro", [0, 240, 480, 720, 960]),
            ("rast", [0, 200, 350, 500, 700, 900, 1050]),
            ("bayati", [0, 150, 300, 500, 700, 800, 1000]),
        ):
            for key, root in (("C", 0), ("D", 2), ("A", 9), ("Bb", 10)):
                doc = self.compose(scale=scale, key=key)["score"]
                offsets = self.cli("arrange", "-", score=doc)["score"]["tuning_cents"]
                self.assertEqual(offsets[9], 0)
                notes = self.cli("styles")["scales"][scale]
                self.assertEqual([100 * n + offsets[(n + root) % 12] - offsets[root]
                                  for n in notes], expected)
        spec = song(temperament={"system": "rast", "root": "C"}, parts=[synth(notes=[[0, 64, 1.7]])])
        self.render(spec)
        rate, left, _ = pcm(self.dir / "out.wav")
        self.assertAlmostEqual(crossing_hz(left[2400:32000], rate), 440 * 2 ** (-5.5 / 12), delta=.3)

    def test_drone_and_tuning_overrides(self):
        for scale in self.cli("styles")["scale_defaults"]:
            doc = self.compose(scale=scale, key="D")["score"]
            self.assertEqual(doc["performance"], "acoustic")
            self.assertEqual({chord for _, chord in doc["chords"]}, {"D5"})
            steps = self.cli("styles")["scales"][scale]
            self.assertTrue(all((n[1] - 2) % 12 in steps
                                for n in doc["parts"][0]["notes"]))
        tuned = self.compose(scale="bayati", tuning_cents=[1] * 12, progression=["Dm", "G"])["score"]
        self.assertNotIn("temperament", tuned)
        self.assertEqual(tuned["tuning_cents"], [1] * 12)
        self.assertEqual(tuned["chords"][1][1], "G")
        equal = self.compose(scale="rast", temperament={"system": "equal"}, drone=False)
        self.assertEqual(equal["score"]["temperament"], {"system": "equal"})
        self.assertNotIn("drone", equal["composition"])
        plan = [{"section": "theme", "bars": 2}, {"section": "bridge", "key": "A", "bars": 2}]
        change = self.compose(scale="bayati", structure=plan)
        self.assertEqual(change["score"]["chords"][-1][1], "A5")
        self.assertIn("fixed_tuning", [w["code"] for w in change["warnings"]])

    def test_ornament_and_examples(self):
        self.cli("validate", ROOT / "docs/wisteria.json")
        result = self.cli("compose", ROOT / "docs/walnut.json")
        line = result["score"]["parts"][0]["notes"]
        self.assertTrue(any(n[5:] == ["enbai"] for n in line))
        reply = self.compose(style="silk", lead="hichiriki", method="call_response",
                             lead_gesture="reed_attack")
        lead = reply["score"]["parts"][0]["notes"]
        self.assertEqual(reply["composition"]["ornamented_notes"], sum(len(n) == 6 for n in lead))
        plain = self.compose(lead="hichiriki", lead_gesture="plain")
        self.assertTrue(all(len(n) < 6 for n in plain["score"]["parts"][0]["notes"]))

    def test_invalid_controls(self):
        for fields, path in (
            ({"drone": "yes"}, "/drone"),
            ({"drone": True, "progression": ["C"]}, "/progression"),
            ({"lead": "biwa", "lead_gesture": "enbai"}, "/lead_gesture"),
            ({"lead_gesture": "missing"}, "/lead_gesture"),
            ({"temperament": {"system": "unknown"}}, "/temperament/system"),
            ({"temperament": {"system": "rast"}, "tuning_cents": [0] * 12}, "/tuning_cents"),
        ):
            with self.subTest(fields=fields):
                r = self.cli("compose", "-", score=dict(fields, version=1), code=3)
                self.assertEqual(r["error"]["path"], path)

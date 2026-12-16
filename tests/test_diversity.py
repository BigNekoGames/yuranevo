"""Reproducible composition, variation controls and symbolic comparison."""

import hashlib
import json

from common import Case, EXE, ROOT, song
from yuranevo import Engine


def brief(**changes):
    return {"version": 1, "style": "rock", "seed": 31, **changes}


def parts(score):
    return {p["id"]: p for p in score["parts"]}


class Variations(Case):
    def test_agent_walkthrough(self):
        result = self.cli("candidates", ROOT / "docs/contrast.json", "--count", "4", "--vary", "rhythm")
        self.assertEqual([c["composition"]["seeds"]["rhythm"] for c in result["candidates"]], [4, 5, 6, 7])
        self.assertTrue(all(pair["similarity"]["harmony"] == 1 for pair in result["pairs"]))

    def test_v03_score_snapshots(self):
        # Canonical JSON from the v0.3.0 executable with version and style only.
        expected = {
            "rock": "41667e51d5a3fdbe3e7f0f9894207426785511695c695aa4ffe9163344f88416",
            "jazz": "ce19bae595a825de8b6069267947215466c143bfb2f1d1b13609c93151a7b7f0",
            "silk": "e1d194fc937dce62a945682fdf7ddf6e40a8f238a53db8ed6f75e6c34454bdb8",
            "sand": "f531c22f245969828f42c636c813e9e3acc34134b832ebf1a999d82872698d6e",
        }
        for style, digest in expected.items():
            data = {"version": 1, "generator": "develop03", "style": style}
            score = self.cli("compose", "-", score=data)["score"]
            self.assertEqual(hashlib.sha256(json.dumps(score, sort_keys=True).encode()).hexdigest(), digest)

    def test_each_style_has_three_selectable_trios(self):
        styles = self.cli("styles")
        self.assertEqual(len(styles["styles"]), 128)
        for item in styles["styles"]:
            trios = set()
            for band in range(3):
                data = brief(style=item["id"], ensemble=band, bars=3)
                out = self.cli("compose", "-", score=data)
                self.assertEqual(out["composition"]["band"], band)
                score = parts(out["score"])
                trios.add(tuple(json.dumps(score[key].get("patch", score[key]["instrument"]))
                                for key in ("theme", "chords", "bass")))
            self.assertEqual(len(trios), 3, item["id"])

    def test_seed_domains(self):
        for domain in ("melody", "harmony", "rhythm", "arrangement"):
            takes = self.cli("candidates", "-", "--vary", domain, "--count", "2",
                             score=brief(form="ABBA", lead="piano"))
            a, b = takes["candidates"]
            self.assertEqual(b["brief"]["seeds"], {domain: 32})
            self.assertEqual(b["composition"]["seeds"][domain], 32)
            self.assertEqual(parts(b["score"])["theme"]["instrument"], "piano")
            similarity = takes["pairs"][0]["similarity"]
            if domain != "harmony":
                self.assertEqual(a["score"]["chords"], b["score"]["chords"])
            if domain != "rhythm":
                self.assertEqual(similarity["rhythm"], 1)
                self.assertEqual(similarity["drums"], 1)
            if domain == "arrangement":
                self.assertEqual(similarity["melody"], 1)
                self.assertLess(similarity["bass"], 1)
            else:
                self.assertLess(similarity[domain], 1)

    def test_takes_wrap_preserve_pins_and_recompose(self):
        original = brief(seed=4294967295, seeds={"melody": 6, "rhythm": 0})
        bundle = self.cli("candidates", "-", score=original)
        self.assertEqual(len(bundle["pairs"]), 6)
        for i, take in enumerate(bundle["candidates"]):
            self.assertEqual(take["index"], i + 1)
            self.assertEqual(take["brief"]["seed"], (4294967295 + i) % 2**32)
            self.assertEqual(take["composition"]["seeds"]["melody"], 6)
            self.assertEqual(take["composition"]["seeds"]["rhythm"], 0)
            self.assertEqual(take["score"], self.cli("compose", "-", score=take["brief"])["score"])
        pins = self.cli("candidates", "-", "--vary", "melody", score=original)["candidates"]
        self.assertEqual([t["brief"]["seeds"]["melody"] for t in pins], [6, 7, 8, 9])

    def test_diversity_and_determinism(self):
        for style in ("rock", "jazz", "silk"):
            data = brief(style=style, seed=1)
            takes = self.cli("candidates", "-", "--count", "12", score=data)["candidates"]
            self.assertEqual(takes, self.cli("candidates", "-", "--count", "12", score=data)["candidates"])
            scores = [parts(t["score"]) for t in takes]
            for name in ("theme", "low", "mid"):
                rhythms = {tuple(n[0] for n in s[name]["notes"]) for s in scores}
                self.assertGreaterEqual(len(rhythms), 6, (style, name))
            reports = [t["composition"] for t in takes]
            self.assertGreaterEqual(len({r["ending"] for r in reports}), 3)
            self.assertGreaterEqual(len({tuple(s["section"] for s in r["sections"]) for r in reports}), 3)
            self.assertGreaterEqual(len({tuple((b["chords"], b["bass"]) for b in r["bars"])
                                         for r in reports}), 6)

    def test_endings_and_loops(self):
        for ending in ("open", "resolve", "plagal", "hold", "stop"):
            result = self.cli("compose", "-", score=brief(ending=ending))
            self.assertEqual(result["composition"]["ending"], ending)
            score = result["score"]
            last = [n for n in parts(score)["theme"]["notes"] if n[0] >= 28]
            if ending == "hold":
                self.assertEqual(len(last), 1)
                self.assertGreater(last[0][2], 3)
            if ending == "stop":
                self.assertLess(last[-1][0] + last[-1][2], 29)
            self.cli("validate", "-", score=score)
        for key in ("Ab", "D"):
            result = self.cli("compose", "-", score=brief(loop=True, key=key, bars=16))
            self.assertEqual(result["composition"]["ending"], "loop")
            self.cli("arrange", "-", score=result["score"])

    def test_invalid_controls(self):
        for data, path in (
            (brief(seeds={"melody": -1}), "/seeds/melody"),
            (brief(seeds={"harmony": 0.5}), "/seeds/harmony"),
            (brief(seeds={"arrangement": 2**32}), "/seeds/arrangement"),
            (brief(seeds={"other": 3}), "/seeds/other"),
            (brief(generator="develop03", seeds={}), "/seeds"),
            (brief(generator="classic", ending="hold"), "/ending"),
            (brief(ensemble=3), "/ensemble"),
            (brief(loop=True, ending="stop"), "/ending"),
        ):
            self.assertEqual(self.cli("compose", "-", score=data, code=3)["error"]["path"], path)
        self.cli("candidates", "-", "--vary", "harmony", score=brief(progression=["D"]), code=3)
        self.cli("candidates", "-", "--vary", "rhythm", score=brief(generator="develop03"), code=3)
        for args in (("--count", "1"), ("--count", "13"), ("--count", "3", "--count", "2")):
            self.cli("candidates", "-", *args, score=brief(), code=2)

    def test_output_bundle_no_clobber(self):
        self.cli("candidates", "-", "-o", "batch.json", score=brief())
        path = self.dir / "batch.json"
        raw = path.read_bytes()
        self.assertEqual(len(json.loads(raw)["candidates"]), 4)
        self.cli("candidates", "-", "-o", "batch.json", score=brief(seed=25), code=4)
        self.assertEqual(path.read_bytes(), raw)


class Comparison(Case):
    def test_transposed_short_theme_and_missing_features(self):
        a, b = song(), song()
        b["parts"][0]["notes"] = [[0, 71, 0.75], [1, 66, 0.5, 0.7]]
        same = self.cli("compare", "-", score={"left": a, "right": b})["similarity"]
        self.assertEqual(same["overall"], 1)
        for name in ("harmony", "drums", "bass"):
            self.assertIsNone(same[name])
        b["parts"][0]["instrument"] = "harp"
        b["parts"][0]["notes"][1][1] += 1
        for name, score in (("a.json", a), ("b.json", b)):
            (self.dir / name).write_text(json.dumps(score), encoding="utf-8")
        changed = self.cli("compare", "a.json", "b.json")["similarity"]
        self.assertEqual(changed, self.cli("compare", "b.json", "a.json")["similarity"])
        self.assertEqual(changed["melody"], 0)
        self.assertEqual(changed["instruments"], 0)
        self.assertEqual(changed["rhythm"], 1)
        self.assertLess(changed["overall"], 1)

    def test_drum_only_and_python(self):
        engine = Engine(EXE)
        beat = song(parts=[{"id": "k", "instrument": "kick", "notes": [[0, "x", 0.1]]}])
        same = engine.compare(beat, beat)
        self.assertEqual(same["overall"], 1)
        self.assertIsNone(same["melody"])
        self.assertIsNone(same["rhythm"])
        self.assertEqual(engine.compare(beat, song())["drums"], 0)
        bundle = engine.candidates({"style": "chamber"}, count=3, vary="melody")
        for pair in bundle["pairs"]:
            left, right = (bundle["candidates"][pair[k] - 1]["score"] for k in ("left", "right"))
            self.assertEqual(engine.compare(left, right), pair["similarity"])
            self.assertIsNone(pair["similarity"]["drums"])

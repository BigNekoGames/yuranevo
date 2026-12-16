"""User-facing seed resolution and temperature controls."""

import json

from common import Case, EXE, ROOT
from yuranevo import Engine, Song


def idea(**fields):
    return {"version": 1, "style": "jazz", "seed": 284719, **fields}


class Temperature(Case):
    def compose(self, **fields):
        return self.cli("compose", "-", score=idea(**fields))

    def test_default_and_resolved_values(self):
        default = self.compose()
        self.assertEqual(default["score"], self.compose(temperature=0.4)["score"])
        info = default["composition"]
        self.assertEqual(info["temperature"], 0.4)
        self.assertEqual(info["temperatures"], dict.fromkeys(info["seeds"], 0.4))
        self.assertEqual(self.cli("styles")["temperature"], {"min": 0, "max": 1, "default": 0.4})
        self.assertEqual(self.cli("compose", "-", score={"version": 1})["score"]["seed"], 1)
        pins = dict.fromkeys(info["seeds"], 0.4)
        self.assertEqual(default["score"], self.compose(temperature=1, temperatures=pins)["score"])

    def test_seed_resolution_and_saved_score(self):
        # No probabilistic uniqueness assertion. Check the actual reproducibility contract.
        for mode in ("develop", "develop03", "classic"):
            result = self.compose(seed="random", generator=mode)
            seed = result["composition"]["seed"]
            self.assertIsInstance(seed, int)
            self.assertTrue(0 <= seed <= 4294967295)
            self.assertEqual(result["score"]["seed"], seed)
            self.assertEqual(result["score"], self.compose(seed=seed, generator=mode)["score"])
        out = self.cli("compose", "-", "-o", "take.json", score=idea(seed="random", temperature=0))
        saved = json.loads((self.dir / "take.json").read_bytes())
        self.assertEqual(out["composition"]["seed"], saved["seed"])
        self.assertNotIn("temperature", saved)
        self.cli("validate", "take.json")

    def test_batch_resolves_random_once(self):
        for vary in ("temperature", "melody", "all"):
            options = idea(seed="random", temperatures={"harmony": 0.25})
            result = self.cli("candidates", "-", "--vary", vary, score=options)
            start = result["seed"]
            for index, take in enumerate(result["candidates"]):
                expected = (start + index) % 2**32 if vary == "all" else start
                self.assertEqual(take["brief"]["seed"], expected)
                self.assertEqual(take["score"]["seed"], expected)
                self.assertEqual(take["composition"]["temperatures"]["harmony"], 0.25)
                if vary == "temperature":
                    self.assertEqual(take["brief"]["temperature"], [0, 0.333, 0.667, 1][index])
                if vary == "melody":
                    self.assertEqual(take["brief"]["seeds"]["melody"], (start + index) % 2**32)
                self.assertEqual(take["score"], self.cli("compose", "-", score=take["brief"])["score"])

    def test_independent_controls(self):
        engine = Engine(EXE)
        for domain in ("melody", "rhythm", "harmony", "arrangement"):
            a, b = [self.compose(temperatures={domain: t})["score"] for t in (0, 1)]
            metrics = engine.compare(a, b)
            if domain != "rhythm":
                self.assertEqual(metrics["rhythm"], 1)
                self.assertEqual(metrics["drums"], 1)
            if domain != "harmony":
                self.assertEqual(a["chords"], b["chords"])
            if domain == "arrangement":
                self.assertEqual(metrics["melody"], 1)
                self.assertLess(metrics["instruments"], 1)
            else:
                self.assertLess(metrics[domain], 1)

    def test_same_seed_sweep_keeps_written_constraints(self):
        engine = Engine(EXE)
        options = idea(seed=0, lead="piano", ensemble=2, form="ABBA", ending="hold",
                       progression=["Dm", "Bb", "F", "Gm", "Dm", "Am", "A7", "Dm"])
        results = engine.candidates(options, count=6, vary="temperature")
        for index, item in enumerate(results["candidates"]):
            self.assertEqual(item["composition"]["temperature"], index / 5)
            self.assertEqual(item["composition"]["band"], 2)
            self.assertEqual(item["composition"]["ending"], "hold")
            self.assertEqual([s["section"] for s in item["composition"]["sections"]], list("ABBA"))
            score = item["score"]
            self.assertEqual(score["seed"], 0)
            self.assertEqual(score["parts"][0]["instrument"], "piano")
            self.assertEqual([c[1] for c in score["chords"]], options["progression"])
            self.assertEqual(Song.compose(item["brief"], engine=engine).to_dict(), score)

    def test_invalid_options(self):
        for extra, path in (
            ({"seed": "12"}, "/seed"),
            ({"seeds": {"rhythm": "random"}}, "/seeds/rhythm"),
            ({"temperature": -0.1}, "/temperature"),
            ({"temperature": False}, "/temperature"),
            ({"temperatures": []}, "/temperatures"),
            ({"temperatures": {"arrangement": 1.1}}, "/temperatures/arrangement"),
            ({"temperatures": {"typo": 0.5}}, "/temperatures/typo"),
            ({"generator": "develop03", "temperature": 0.5}, "/temperature"),
            ({"generator": "classic", "temperatures": {}}, "/temperatures"),
        ):
            result = self.cli("compose", "-", score=idea(**extra), code=3)
            self.assertEqual(result["error"]["path"], path)
        self.cli("candidates", "-", "--vary", "temperature", score=idea(generator="classic"), code=3)

    def test_guide_example_and_python(self):
        brief = json.loads((ROOT / "docs/temperature.json").read_bytes())
        engine = Engine(EXE)
        result = Song.compose(brief, engine=engine)
        data = result.to_dict()
        self.assertEqual(data["seed"], result.info["composition"]["seed"])
        fixed = {**brief, "seed": data["seed"]}
        self.assertEqual(Song.compose(fixed, engine=engine).to_dict(), data)

"""Keep all requested takes and make ineffective comparisons visible."""

import json

from common import Case, EXE, song
from yuranevo import Engine, Song


PINS = {"melody": 0, "rhythm": 0.4, "harmony": 0.9, "arrangement": 1}


def idea(**changes):
    return {"version": 1, "style": "jazz", "seed": 1, **changes}


def codes(result):
    return [warning["code"] for warning in result["warnings"]]


class CandidateWarnings(Case):
    def test_temperature_overrides_warn_once_without_dropping_takes(self):
        for count in (2, 4, 12):
            data = idea(seed="random", temperatures=PINS)
            batch = self.cli("candidates", "-", "--vary", "temperature", "--count", str(count), score=data)
            self.assertEqual(codes(batch), ["temperature_overridden"])
            self.assertEqual(batch["warnings"][0]["path"], "/temperatures")
            self.assertEqual(batch["unique_scores"], 1)
            self.assertEqual(batch["duplicate_groups"], [list(range(1, count + 1))])
            self.assertEqual(len(batch["candidates"]), count)
            self.assertEqual(len(batch["pairs"]), count * (count - 1) // 2)
            for take in batch["candidates"]:
                self.assertNotIn("warnings", take)
                self.assertEqual(take["composition"]["temperatures"], PINS)
                self.assertEqual(take["score"], batch["candidates"][0]["score"])
                self.assertEqual(take["score"]["seed"], batch["seed"])

    def test_file_summary_and_python_agree(self):
        data = idea(temperatures=PINS)
        result = self.cli("candidates", "-", "--vary", "temperature", "-o", "takes.json", score=data)
        saved = json.loads((self.dir / "takes.json").read_bytes())
        batch = Engine(EXE).candidates(data, vary="temperature")
        for key in ("warnings", "unique_scores", "duplicate_groups"):
            self.assertEqual(result[key], saved[key])
            self.assertEqual(result[key], batch[key])
        self.assertNotIn("candidates", result)
        self.assertEqual(saved["candidates"], batch["candidates"])

    def test_explicit_common_temperature_and_seed_sweep(self):
        data = idea(temperatures=PINS, temperature=0.4)
        self.assertEqual(codes(Song.compose(data, engine=Engine(EXE)).info), ["temperature_overridden"])
        self.assertEqual(codes(self.cli("compose", "-", score=idea(temperatures=PINS))), [])
        # A sweep of different seeds can still be effective with every temperature pinned.
        self.assertNotIn("temperature_overridden", codes(Engine(EXE).candidates(data)))

    def test_fixed_harmony_and_fixed_backing(self):
        pins = {k: v for k, v in PINS.items() if k != "harmony"}
        engine = Engine(EXE)
        for batch in (
            engine.candidates(idea(progression=["Dm", "F"], temperatures=pins), vary="temperature"),
            engine.candidates(idea(arrangement="steady", ensemble=0), vary="arrangement"),
        ):
            self.assertEqual(batch["unique_scores"], 1)
            self.assertEqual(batch["duplicate_groups"], [[1, 2, 3, 4]])
            self.assertEqual(codes(batch), ["duplicate_scores"])

    def test_partial_and_nonadjacent_duplicates(self):
        batch = Engine(EXE).candidates(idea(arrangement="steady"), vary="arrangement")
        self.assertEqual(batch["unique_scores"], 3)
        self.assertEqual(batch["duplicate_groups"], [[2, 4]])
        self.assertEqual(codes(batch), ["duplicate_scores"])
        self.assertEqual(batch["candidates"][1]["score"], batch["candidates"][3]["score"])

    def test_same_notation_is_not_exact_equality(self):
        engine = Engine(EXE)
        for batch in (
            engine.candidates(idea(form="AABA", ending="resolve", seeds=dict.fromkeys(PINS, 3))),
            engine.candidates(idea(motif=[0, 1, 3, 2], variation=0), vary="melody"),
        ):
            self.assertEqual(codes(batch), ["same_notation"])
            self.assertEqual(batch["unique_scores"], 4)
            self.assertEqual(batch["duplicate_groups"], [])
            self.assertTrue(all(p["similarity"]["overall"] == 1 for p in batch["pairs"]))

    def test_controls_that_change_scores_stay_quiet(self):
        for data, vary in ((idea(seed=284719), "temperature"), (idea(generator="classic"), "all"),
                           (idea(generator="develop03"), "all")):
            batch = Engine(EXE).candidates(data, vary=vary)
            self.assertEqual(batch["unique_scores"], 4)
            self.assertEqual(batch["duplicate_groups"], [])
            self.assertEqual(codes(batch), [])

    def test_single_note_and_interval_use_different_features(self):
        def piano(notes):
            return song(parts=[{"id": "theme", "instrument": "piano", "notes": notes}])

        engine = Engine(EXE)
        solo = piano([[0, 60, 1]])
        repeated = piano([[0, 60, 1], [1, 60, 1]])
        self.assertEqual(engine.compare(solo, repeated)["melody"], 0)
        self.assertEqual(engine.compare(solo, piano([[0, 72, 1]]))["melody"], 1)
        self.assertEqual(engine.compare(solo, piano([[0, 61, 1]]))["melody"], 0)

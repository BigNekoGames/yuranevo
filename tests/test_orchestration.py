"""The arrangement must follow harmony without changing the written melody."""

import json
from common import Case, ROOT, song
from yuranevo import Song


def parts(score):
    return {p["id"]: p for p in score["parts"]}


class Orchestration(Case):
    def compose(self, **fields):
        return self.cli("compose", "-", score={"version": 1, **fields})

    def expand(self, score):
        return parts(self.cli("arrange", "-", score=score)["score"])

    def test_same_theme_four_ensembles(self):
        schema = json.loads((ROOT / "schema/brief.v1.schema.json").read_bytes())
        modes = self.cli("styles")["arrangements"]
        self.assertEqual(modes, schema["properties"]["arrangement"]["enum"])
        base = dict(style="bossa", bars=24, key="F", seed=17)
        default = self.compose(**base)["score"]
        self.assertEqual(default, self.compose(**base, arrangement="adaptive")["score"])
        for mode in modes:
            result = self.compose(**base, arrangement=mode)
            score = result["score"]
            self.assertEqual(parts(score)["theme"], parts(default)["theme"])
            self.assertEqual(score["chords"], default["chords"])
            self.assertEqual(result["composition"]["arrangement"], mode)
            self.assertEqual(("phrases" in parts(score)["chords"]), mode != "steady")
            if mode != "steady":
                ensemble = result["composition"]["ensemble"]
                self.assertEqual([p["id"] for p in ensemble], list(parts(score)))
        quiet = self.compose(**base, arrangement="sparse")["score"]
        self.assertFalse({"answer", "sustain"}.intersection(parts(quiet)))
        self.assertIn("sustain", parts(default))
        self.assertIn("answer", parts(default))

    def test_answers_fit_written_rests(self):
        brief = json.loads((ROOT / "docs/after-hours.json").read_bytes())
        cue = Song.compose(brief)
        tracks = parts(cue.to_dict())
        self.assertEqual(tracks["answer"]["instrument"], "vibes")
        for start, _, length, *_ in tracks["answer"]["notes"]:
            for t, _, d, *_ in tracks["theme"]["notes"]:
                self.assertTrue(start + length <= t or t + d <= start)
        self.assertEqual(cue.info["composition"]["bars"][0]["bass"], "rest")
        flat = parts(cue.arrange().to_dict())
        self.assertTrue(all("phrases" not in p for p in flat.values()))
        self.assertGreaterEqual(flat["bass"]["notes"][0][0], 4)
        self.assertGreaterEqual(flat["sustain"]["notes"][0][0], 44*4)

    def test_energy_and_instrument_entries(self):
        structure = [
            {"section": "intro", "bars": 2, "energy": 0},
            {"section": "chorus", "bars": 4, "energy": 1},
            {"section": "outro", "bars": 2, "energy": 0},
        ]
        result = self.compose(style="rock", structure=structure)
        self.assertEqual([b["energy"] for b in result["composition"]["bars"]], [0,0,1,1,1,1,0,0])
        flat = self.expand(result["score"])
        for name in ["bass", "sustain", "low", "mid", "high"]:
            self.assertTrue(all(8 <= row[0] < 24 for row in flat[name]["notes"]), name)
        self.assertEqual(flat["sustain"]["instrument"], "rock_organ")
        quiet = self.compose(style="rock", structure=[structure[0]], loop=True)["score"]
        self.assertEqual(set(parts(quiet)), {"theme", "chords"})
        self.assertEqual(self.render(quiet)["metrics"]["clipped"], 0)

    def test_cues_follow_chords_and_respect_part_offsets(self):
        bass = {"id": "bass", "instrument": "upright", "start": 2, "end": 10,
                "pattern": "bass", "phrases": [[0,"rest"],[2,"root"],[4,"base",0.6]]}
        score = song(parts=[bass], beats=12, chords=[[0,"D"],[4,"C/E"],[6,"G7"]])
        original = self.expand(score)["bass"]["notes"]
        self.assertEqual(original[0][:3], [4,40,2])
        self.assertTrue(all(4 <= t < 10 and t+d <= 10 for t,_,d,*_ in original))
        score["chords"][1][1] = "Am"
        changed = self.expand(score)["bass"]["notes"]
        self.assertEqual(changed[0][:3], [4,45,2])
        self.assertEqual(original[1:], changed[1:])

    def test_dynamics_keep_two_bar_grid(self):
        guitar = {"id":"guitar", "instrument":"nylon", "pattern":"bossa"}
        score = song(parts=[guitar], beats=8, chords=[[0,"C"],[4,"G"]])
        plain = self.expand(score)["guitar"]["notes"]
        guitar["phrases"] = [[0,"base"],[4,"bossa",0.5]]
        quiet = self.expand(score)["guitar"]["notes"]
        self.assertEqual([r[:3] for r in plain], [r[:3] for r in quiet])
        for a,b in zip(plain,quiet):
            self.assertAlmostEqual(a[3]*(0.5 if a[0]>=4 else 1), b[3])

    def test_odd_meters_and_loops(self):
        for style, width in [("waltz",3),("sand",3.5),("odd",5)]:
            for mode in ("adaptive","full","sparse"):
                with self.subTest(style=style, arrangement=mode):
                    data = self.compose(style=style, arrangement=mode, bars=9, loop=True, seed=11)
                    self.assertEqual(data["score"]["beats"], width*9)
                    self.assertEqual(len(data["composition"]["bars"]), 9)
                    flat = self.expand(data["score"])
                    for track in flat.values():
                        self.assertTrue(all(0<=n[0]<width*9 for n in track["notes"]))

    def test_bad_arrangements_and_cues(self):
        part = {"section":"chorus","bars":2,"energy":1}
        for fields,path in [
            ({"arrangement":"bad"}, "/arrangement"),
            ({"arrangement":"steady","generator":"classic"}, "/arrangement"),
            ({"arrangement":"steady","structure":[part]}, "/structure/0/energy"),
            ({"structure":[dict(part,energy=1.1)]}, "/structure/0/energy"),
        ]:
            err = self.cli("compose","-",score=dict(version=1,**fields),code=3)["error"]
            self.assertEqual(err["path"], path)
        for cues,path in [
            ([], ""), ([[1,"base"]],"/0/0"), ([[0,"walk"]],"/0/1"),
            ([[0,"arp"],[0,"rest"]],"/1/0"), ([[0,"base"],[2,"rest"]],"/1/0"),
            ([[0,"base",0]],"/0/2"), ([[0,"missing"]],"/0/1")
        ]:
            chord = {"id":"p","instrument":"piano","pattern":"arp","phrases":cues}
            score = song(chords=[[0,"F"]], parts=[chord])
            err = self.cli("validate","-",score=score,code=3)["error"]
            self.assertEqual(err["path"], "/parts/0/phrases"+path)
        score = song()
        score["parts"][0]["phrases"] = [[0,"base"]]
        err = self.cli("validate","-",score=score,code=3)["error"]
        self.assertEqual(err["path"], "/parts/0/phrases")

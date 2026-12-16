"""Tests of the public score editing protocol. Never edit the reference song."""
import json
from common import Case, EXE, song
from yuranevo import Engine, Song


def tune():
    return song(beats=16, parts=[
        {"id":"theme", "instrument":"piano", "cycle":4,
         "notes":[[0,60,.75], [1,64,.5], [2,67,1]]},
    ])


class Revision(Case):
    def setUp(self):
        super().setUp()
        self.engine = Engine(EXE)

    def flat(self, score):
        return self.engine.call("arrange", data=score)["score"]["parts"]

    def test_lock_and_replay(self):
        for style in ("jazz", "rock", "sand", "odd", "waltz"):
            with self.subTest(style=style):
                src = Song.compose(engine=self.engine, style=style, seed=284719, bars=8).to_dict()
                opts = dict(parts=["bass"], lock=["theme"], bars=[3, 4], density=.92, seed=88)
                reply = self.engine.revise(src, "regenerate", **opts)
                out = reply["score"]
                self.assertEqual(reply["revision"]["changed_parts"], ["bass"])
                self.assertEqual(self.engine.revise(src, "regenerate", **opts)["score"], out)
                self.assertEqual(src["parts"][0], out["parts"][0])
                a, b = reply["revision"]["beats"]
                for p, q in zip(self.flat(src), self.flat(out)):
                    if p["id"] != "bass":
                        self.assertEqual(p, q)
                        continue
                    self.assertNotEqual(p["notes"], q["notes"])
                    outside = lambda t: [n for n in t["notes"] if not a <= n[0] < b]
                    self.assertEqual(outside(p), outside(q))

    def test_partial_transformations(self):
        src = tune()
        for action, keys, times in (
            ("invert", [60,56,53], [4,5,6]), ("augment", [60,64,67], [4,6,8]),
            ("diminish", [60,64,67], [4,4.5,5]), ("reprise", [60,64,67], [4,5,6]),
        ):
            with self.subTest(action=action):
                result = self.engine.revise(src, action, bars=[2,3], source_bars=[1,1])
                notes = result["score"]["parts"][0]["notes"]
                self.assertEqual([n[0] for n in notes[3:6]], times)
                self.assertEqual([n[1] for n in notes[3:6]], keys)
                self.assertEqual(notes[-3][0],12)

    def test_two_voices_and_diagnose(self):
        source = Song.from_dict(tune(), engine=self.engine)
        out = source.revise("imitate", bars=[2,2], source_bars=[1,1], semitones=5)
        self.assertEqual(out.to_dict()["parts"][1]["notes"][0][:2], [4,65])
        self.assertEqual(len(source.to_dict()["parts"]), 1)
        other = source.revise("counter", bars=[1,1])
        self.assertLess(other.to_dict()["parts"][1]["notes"][0][1],60)
        self.assertEqual(source.diagnose()["findings"][0]["code"],"repeated_bar")
        data = tune()
        data["parts"].append({"id":"other","instrument":"cello","notes":[[0,61,1],[1,84,1]]})
        codes = {r["code"] for r in self.engine.diagnose(data)["findings"]}
        self.assertEqual(codes, {"repeated_bar", "wide_leap", "register_overlap"})

    def test_melody_to_harmony_and_back(self):
        src = tune()
        plain = self.engine.revise(src, "harmonize", key="C")["score"]
        self.assertEqual(plain["parts"][0], src["parts"][0])
        self.assertEqual(len(plain["chords"]),4)
        self.assertEqual(len(plain["parts"]),2)
        alt = self.engine.revise(plain, "reharmonize", key="C", color="jazz", bars=[2,3])["score"]
        self.assertEqual(alt["parts"][0], src["parts"][0])
        self.assertNotEqual(alt["chords"][1:3],plain["chords"][1:3])
        self.assertEqual(alt["chords"][::3],plain["chords"][::3])
        for pos in (0, 12):
            group = lambda x: [n for n in self.flat(x)[1]["notes"] if pos <= n[0] < pos+4]
            self.assertEqual(group(alt), group(plain))
        locked = self.engine.revise(plain, "reharmonize", lock=["chords"], color="jazz")
        self.assertEqual(locked["revision"]["frozen_parts"], ["chords"])
        self.assertEqual(self.flat(locked["score"])[1], self.flat(plain)[1])

    def test_search_transposed_excerpt(self):
        s = Song.from_dict(tune(), engine=self.engine)
        ref = song(beats=8, parts=[{"id":"hook","instrument":"flute",
                                   "notes":[[0,60,1],[4,65,1],[5,69,1],[6,72,1]]}])
        batch = s.search([Song.from_dict(ref, engine=self.engine)], bars=[1,1], threshold=1)
        self.assertEqual(len(batch["matches"]),1)
        h = batch["matches"][0]
        self.assertEqual((h["part"],h["bar"],h["beat"],h["transpose"]),("hook",2,4,5))
        bad = self.cli("search", "-", score=dict(score=tune(),library=[song(bpm=0)]),code=3)
        self.assertEqual(bad["error"]["path"], "/library/0/bpm")

    def test_vocal_gestures_follow_instrument_support(self):
        original = Song.compose(engine=self.engine, style="vocal", seed=1)
        voice = original.to_dict()["parts"][0]
        for action in ("counter", "imitate"):
            next_song = original.revise(action, source_bars=[1,2], bars=[3,4])
            self.assertIn("phones", next_song.info["omitted_gestures"])
            self.assertEqual(next_song.to_dict()["parts"][0], voice)
            self.assertEqual(next_song.to_dict()["parts"][-1]["instrument"],"clarinet")

    def test_validation_and_no_overwrite(self):
        req = dict(action="regenerate", score=tune())
        for change in (dict(parts=["theme"],lock=["theme"]), dict(parts=["ghost"]),
                       dict(lock=["theme"]), dict(bars=[3,2]), dict(density=1.1),
                       dict(action="reharmonize"), dict(action="counter",semitones=1),
                       dict(action="reprise", target="unusable id"), dict(unknown=1)):
            with self.subTest(change=change):
                self.cli("revise","-",score={**req, **change}, code=3)
        self.cli("revise","-","-o","new.json",score=req)
        path = self.dir / "new.json"
        expected = path.read_bytes()
        self.cli("revise","-","-o","new.json",score=req,code=4)
        self.assertEqual(path.read_bytes(), expected)
        self.assertEqual(json.loads(expected)["version"],1)

"""Exercise the public CLI contract, including the new synthesis path."""

import json

from common import Case, ROOT, pcm, song


class Idioms(Case):
    def compose(self, **values):
        data = {"version": 1, "style": "funk", "seed": 27, "bars": 8, **values}
        return self.cli("compose", "-", score=data)

    def test_documented_style_index_and_example(self):
        catalog = self.cli("styles")["styles"]
        self.assertEqual(len({s["id"] for s in catalog}), 128)
        index = (ROOT / "docs/styles.md").read_text(encoding="utf-8")
        for s in catalog:
            self.assertIn('| `' + s["id"] + '` | ' + s["label_ja"] + ' | ', index)
        doc = json.loads((ROOT / "docs/crossing.json").read_bytes())
        score = self.cli("compose", "-", score=doc)["score"]
        self.assertIn("response", [p["id"] for p in score["parts"]])
        self.assertEqual(score["performance"], "live")

    def test_methods_change_the_written_music(self):
        catalog = self.cli("styles")
        schema = json.loads((ROOT / "schema/brief.v1.schema.json").read_bytes())["properties"]
        self.assertEqual(catalog["methods"], schema["method"]["enum"])
        self.assertEqual(catalog["performances"], schema["performance"]["enum"])
        lines = set()
        for method in catalog["methods"]:
            result = self.compose(method=method, loop=True, motif=[0, 2, 4, 3, 1], ensemble=0)
            self.assertEqual(result["composition"]["method"], method)
            score = result["score"]
            parts = {p["id"]: p for p in score["parts"]}
            melody = parts["theme"]["notes"]
            lines.add(json.dumps([parts[k]["notes"] for k in ("theme", "canon", "response") if k in parts]))
            if method == "canon":
                self.assertEqual([n[0] for n in parts["canon"]["notes"]],
                                 [n[0] + 4 for n in melody if n[0] < 28])
            if method == "call_response":
                self.assertTrue(all(int(n[0] / 4) % 2 == 0 for n in melody))
                self.assertTrue(all(int(n[0] / 4) % 2 == 1 for n in parts["response"]["notes"]))
            if method == "additive":
                self.assertEqual([sum(int(n[0] / 4) == i for n in melody) for i in range(4)], [2, 3, 4, 5])
        self.assertEqual(len(lines), 8)

    def test_custom_grid_and_explicit_progression(self):
        grid = {"call": [0, 5, 9], "answer": [3, 11], "low": [2, 7, 14], "high": [1, 4]}
        result = self.compose(grid=grid, bars=4, loop=True, progression=["F7", "Gm"], method="sequence")
        score = result["score"]
        self.assertEqual(score["chords"], [[0, "F7"], [4, "Gm"], [8, "F7"], [12, "Gm"]])
        parts = {p["id"]: p for p in score["parts"]}
        self.assertEqual([n[0] * 4 for n in parts["theme"]["notes"] if n[0] < 8], [0, 5, 9, 19, 27])
        for key in ("low", "high"):
            self.assertEqual([n[0] * 4 for n in parts[key]["notes"]],
                             [16 * bar + step for bar in range(4) for step in grid[key]])

    def test_style_features(self):
        jig = self.compose(style="jig")["score"]
        self.assertEqual(jig["meter"], [[0, 6, 8]])
        self.assertEqual(jig["beats"], 24)
        blues = self.compose(style="blues", key="C", bars=12, loop=True, complexity=0)["score"]
        self.assertEqual([blues["chords"][i][1] for i in (0, 4, 6, 10)], ["C7", "F7", "C7", "C7"])
        clave = self.compose(style="salsa", loop=True)["score"]
        mid = next(p for p in clave["parts"] if p["id"] == "mid")
        self.assertEqual([n[0] for n in mid["notes"] if n[0] < 8], [0, 1.5, 3, 5, 6])
        base = self.compose(style="reggae", arrangement="steady", loop=True)["score"]
        self.assertEqual(base["parts"][1]["pattern"], "skank")
        hits = self.cli("arrange", "-", score=base)["score"]["parts"][1]["notes"]
        self.assertTrue(all(abs(n[0] % 1 - .5) < .15 for n in hits))
        self.assertIn("octave", [p["id"] for p in self.compose(style="stride")["score"]["parts"]])
        self.assertTrue(any("mute" in n for n in self.compose(style="thrash")["score"]["parts"][0]["notes"]))

    def test_invalid_controls(self):
        for fields, path in [({"grid": {}}, "/grid"), ({"method": "unknown"}, "/method"),
                             ({"performance": "no"}, "/performance"),
                             ({"grid": {"low": [0]}}, "/grid/low"),
                             ({"grid": {"answer": [3, 3]}}, "/grid/answer/1"),
                             ({"style": "jig", "grid": {"call": [12]}}, "/grid/call/0"),
                             ({"method": "canon", "generator": "classic"}, "/method")]:
            err = self.cli("compose", "-", score={"version": 1, **fields}, code=3)
            self.assertEqual(err["error"]["path"], path)
        self.assertEqual(self.cli("validate", "-", score=song(performance="no"), code=3)["error"]["path"],
                         "/performance")

    def test_same_notation_live_reproducible_and_bounded(self):
        live = self.compose(style="rock", performance="live")["score"]
        live.pop("performance")
        self.assertEqual(live, self.compose(style="rock")["score"])
        for name, rate in [("violin", 44100), ("horn", 48000), ("drive_guitar", 96000),
                           ("tenor_sax", 48000), ("shakuhachi", 44100)]:
            doc = song(sample_rate=rate, beats=1, tail=.1, parts=[{
                "id": "solo", "instrument": name, "notes": [[0, 58, .45, .86, "mute"],
                [.5, 65, .45, .9, "accent", {"bend": [[0, -1200], [1, 1200]]}]]}])
            self.render(doc, name + "-old.wav")
            doc["performance"] = "live"
            self.assertEqual(self.cli("arrange", "-", score=doc)["score"]["performance"], "live")
            report = self.render(doc, name + ".wav")
            self.assertFalse(report["metrics"]["clipped"])
            self.render(doc, name + "-again.wav", "--buffer-mib", "8")
            data = (self.dir / (name + ".wav")).read_bytes()
            self.assertEqual(data, (self.dir / (name + "-again.wav")).read_bytes())
            self.assertNotEqual(data, (self.dir / (name + "-old.wav")).read_bytes())
            hz, left, right = pcm(self.dir / (name + ".wav"))
            self.assertEqual((hz, len(left), len(right)), (rate, int(.6 * rate), int(.6 * rate)))
            self.assertGreater(max(left), 10000)

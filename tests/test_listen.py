"""The listening tool must be usable after renaming or adding a sound."""

import base64
import importlib.util
import json

from common import Case, ROOT

spec = importlib.util.spec_from_file_location("local_listen", ROOT / "tools/listen.py")
listen = importlib.util.module_from_spec(spec)
spec.loader.exec_module(listen)


class Listening(Case):
    def test_compare_styles_by_bar(self):
        outputs = list(listen.style_examples(self.cli("catalog")))
        self.assertEqual(len(outputs), 128)
        template = outputs[0][0]
        meters = set()
        for brief, score, meter, description in outputs:
            with self.subTest(style=brief["style"]):
                self.assertEqual(brief, dict(template, style=brief["style"]))
                self.assertTrue(score["loop"])
                self.assertTrue(description)
                numerator, denominator = map(int, meter.split("/"))
                self.assertEqual(score["beats"], brief["bars"] * numerator * 4 / denominator)
                meters.add(meter)
        self.assertEqual(meters, {"3/4", "4/4", "5/4", "7/8", "6/8"})

    def test_offline_downloads_match_files_and_escape_titles(self):
        row = {
            "name": "</script><bad>",
            "score": "score.json",
            "midi": "song.mid",
            "brief": "brief.json",
        }
        for k in ("score", "midi", "brief"):
            (self.dir / row[k]).write_bytes(bytes(range(8)) + k.encode())
        page = listen.listening_page(self.dir, {"items": [row]})
        self.assertNotIn(row["name"], page)
        self.assertNotIn("__LIBRARY__", page)
        content = page.split('id="library">', 1)[1].split("</script>", 1)[0]
        data = json.loads(content)
        self.assertEqual(row, data["items"][0])
        for name, encoded in data["downloads"].items():
            self.assertEqual(base64.b64decode(encoded), (self.dir / name).read_bytes())

    def test_examples_match_catalog_and_round_trip(self):
        files = {p.stem: p for p in (ROOT / "examples").glob("*.json")}
        self.assertEqual(set(files), set(listen.SONGS))
        self.assertTrue(set(listen.NEW_SONGS) <= set(files))
        for key, path in files.items():
            with self.subTest(key=key):
                metrics = self.cli("validate", path)
                self.assertEqual(metrics["sample_rate"], 48000)
                midi = key + ".mid"
                self.cli("midi", path, "--bends", "-o", midi)
                loaded = self.cli("import", midi)
                self.assertEqual(loaded["midi"]["skipped_notes"], 0)
                self.assertAlmostEqual(loaded["beats"], metrics["beats"], delta=0.001)
        first, second = [json.loads(files[k].read_bytes()) for k in ("reed_plain", "reed_shape")]
        second["title"] = first["title"]
        for n in second["parts"][0]["notes"]:
            del n[4:]
        self.assertEqual(first, second)

    def test_all_audition_scores_are_valid(self):
        bank = self.cli("catalog")
        sounds = {s["id"]: s for s in bank["instruments"]}
        synth = sounds.pop("synth")
        for key, meta in bank["synth"]["info"].items():
            self.assertNotIn(key, sounds)
            sounds[key] = dict(synth, group=meta["family"])
        self.assertFalse(set(sounds) & set(listen.SONGS))
        self.assertEqual(len(set(listen.FEATURED)), 15)
        self.assertTrue(set(listen.FEATURED) <= set(sounds))
        # Validate many phrases at once so this test stays quick.
        batch = []
        for key, s in sounds.items():
            preview = listen.phrase(s, key if "group" in s else None, s.get("group", s["family"]))
            part = preview["parts"][0]
            part["id"] = key
            if s["id"] == "vox_humana":
                self.assertNotIn("phones", s["expression"])
                self.assertTrue(all(len(row) < 6 for row in part["notes"]))
            batch.append(part)
            if len(batch) == 16:
                self.cli("validate", "-", score=dict(preview, parts=batch))
                batch = []
        if batch:
            self.cli("validate", "-", score=dict(preview, parts=batch))

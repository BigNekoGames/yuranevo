"""Score protocol, error paths, expansion stability and MIDI structure."""

import json
import struct
from common import Case, ROOT, song, synth


class Contract(Case):
    def invalid(self, score, kind, path):
        result = self.cli("validate", "-", score=score, code=3)
        self.assertEqual((result["error"]["code"], result["error"]["path"]), (kind, path))
        return result["error"]

    def test_help_and_catalog(self):
        doc = self.cli("help")["score"]
        self.assertEqual(self.cli("validate", "-", score=doc)["events"], 3)
        bank = self.cli("catalog")
        self.assertGreaterEqual(len(bank["instruments"]), 43)
        self.assertGreaterEqual(len(bank["patterns"]), 20)
        self.assertGreaterEqual(len(bank["synth"]["presets"]), 15)
        for name, preset in bank["synth"]["presets"].items():
            self.assertEqual(self.cli("patch", name)["patch"], preset)
        self.cli("render", "-", "--jobs", "0", score=doc, code=2)
        self.cli("mystery", code=2)

    def test_syntax_errors_report_bytes(self):
        samples = [
            b"{",
            b'{"a":2,"\\u0061":1}',
            b'{"x":"\xc0\x81"}',
            b'"\\uDC00"',
            b'"\\uD800\\u0041"',
            b'"\x01"',
            b"true false",
            b"1e999",
            b"+2",
            b"[1,]",
            b"01",
            b"[" * 34 + b"0" + b"]" * 34,
        ]
        for raw in samples:
            with self.subTest(raw=raw):
                self.assertGreaterEqual(self.invalid(raw, "json", "")["byte"], 0)

    def test_encoding_round_trip(self):
        title = "星の海 🎹\nTab\t\\"
        data = json.dumps(song(title=title, seed=4294967295)).encode()
        result = self.cli("arrange", "-", score=b"\xef\xbb\xbf" + data)
        self.assertEqual(result["score"]["title"], title)
        self.assertEqual(result["score"]["seed"], 4294967295)
        self.assertIsInstance(result["frames"], int)
        self.render(song(), "楽譜 テスト.wav")
        self.assertTrue((self.dir / "楽譜 テスト.wav").is_file())

    def test_error_pointer_and_types(self):
        self.invalid(song(**{"x~/y": 1}), "unknown", "/x~0~1y")
        self.invalid(song(bpm=True), "type", "/bpm")
        self.invalid(song(bpm=0), "range", "/bpm")
        self.invalid(song(seed=-1), "range", "/seed")
        self.invalid(song(sample_rate=88000), "range", "/sample_rate")
        self.invalid(song(tuning_cents=[0] * 11), "size", "/tuning_cents")
        self.invalid(song(loop=True), "conflict", "/tail")
        self.invalid(song(parts=[]), "size", "/parts")
        self.invalid(song(chords=[[0, "C7"], [0, "F"]]), "time", "/chords/1/0")
        self.invalid(song(chords=[[0, "Cxyz"]]), "chord", "/chords/0/1")
        self.invalid(song(parts=[synth(id="../bad")]), "id", "/parts/0/id")
        self.invalid(song(parts=[synth(), synth()]), "duplicate_id", "/parts/1/id")
        self.invalid(song(parts=[synth(notes=[[1, "H2", 1]])]), "pitch", "/parts/0/notes/0/1")
        self.invalid(song(parts=[synth(notes=[[1, "C4", 2]])]), "time", "/parts/0/notes/0/2")
        self.invalid(song(parts=[synth(notes=[[1, 60, 1, 0]])]), "range", "/parts/0/notes/0/3")
        self.invalid(
            song(parts=[synth(patch={"amp": {"attack": -1}})]), "range", "/parts/0/patch/amp/attack"
        )
        self.invalid(
            song(parts=[synth(patch={"preset": "missing"})]), "preset", "/parts/0/patch/preset"
        )
        self.invalid(song(parts=[synth(patch={"osc": []})]), "size", "/parts/0/patch/osc")
        self.invalid(
            song(parts=[synth(patch={"routes": [{"from": "env", "to": "bad", "amount": 1}]})]),
            "enum",
            "/parts/0/patch/routes/0/to",
        )
        self.invalid(
            song(parts=[synth(automation={"pan": [[1, 1], [1, 0]]})]),
            "time",
            "/parts/0/automation/pan/1/0",
        )
        self.invalid(
            song(loop=True, tail=0, parts=[synth(automation={"pan": [[0, 1], [2, 0]]})]),
            "loop_seam",
            "/parts/0/automation/pan",
        )

    def test_resource_limits(self):
        self.invalid(song(beats=1500), "limit", "/beats")
        self.invalid(song(parts=[synth(notes=[[0, "C4", 1]] * 193)]), "limit", "/parts")
        self.invalid(
            song(parts=[synth(notes=[[0, "C4", 0.05]] * 10, cycle=0.0625)], beats=300),
            "limit",
            "/parts/0/notes/6",
        )
        self.invalid(b" " * (8 * 1024**2 + 1), "limit", "")

    def test_patterns_and_chords(self):
        for p in self.cli("catalog")["patterns"]:
            inst = "clap" if p["type"] == "drums" else "felt"
            src = song(
                parts=[{"id": "p", "pattern": p["id"], "instrument": inst}],
                beats=8,
                chords=[[0, "Dbmaj9/F"], [2.5, "Ebm7b5"], [4, "A7sus4"], [6, "D7b9"]],
            )
            with self.subTest(pattern=p["id"]):
                result = self.cli("arrange", "-", score=src)
                self.assertGreater(result["events"], 0)
                self.assertEqual(
                    self.cli("arrange", "-", score=result["score"])["score"], result["score"]
                )
        drums = {"id": "p", "pattern": "four", "instrument": "piano"}
        self.invalid(song(parts=[drums]), "pattern", "/parts/0/pattern")
        self.invalid(song(parts=[dict(drums, pattern="arp")]), "required", "/chords")

    def test_swing_repeat_and_stable_parts(self):
        part = {
            "id": "lead",
            "instrument": "tines",
            "notes": [[0.5, "Db4", 0.4, 0.72, "short"]],
            "transpose": 1,
            "cycle": 1,
        }
        input_score = song(parts=[part], swing=1, beats=4)
        result = self.cli("arrange", "-", score=input_score)["score"]
        notes = result["parts"][0]["notes"]
        self.assertAlmostEqual(notes[0][0], 2 / 3)
        self.assertEqual(notes[0][1], 62)
        self.assertEqual(len(notes), 4)
        input_score["humanize_ms"] = 7
        before = self.cli("arrange", "-", score=input_score)["score"]["parts"][0]
        input_score["parts"].insert(0, synth())
        after = self.cli("arrange", "-", score=input_score)["score"]["parts"][1]
        self.assertEqual(before, after)
        input_score["seed"] += 1
        self.assertNotEqual(self.cli("arrange", "-", score=input_score)["score"]["parts"][1], after)

    def test_examples_expand_and_revalidate(self):
        examples = sorted((ROOT / "examples").glob("*.json"))
        self.assertGreaterEqual(len(examples), 8)
        for path in examples:
            with self.subTest(path=path.name):
                flat = self.cli("arrange", path)["score"]
                self.assertEqual(self.cli("arrange", "-", score=flat)["score"], flat)
                for p in flat["parts"]:
                    self.assertTrue(p["notes"])
                    self.assertNotIn("pattern", p)

    def test_outputs_are_create_only(self):
        for command in ("render", "midi", "arrange"):
            f = self.dir / (command + ".tmp")
            f.write_bytes(b"keep")
            self.cli(command, "-", "-o", f, score=song(), code=4)
            self.assertEqual(f.read_bytes(), b"keep")
        self.cli("render", "-", "-o", "bad.wav", score=song(bpm=3), code=3)
        self.assertFalse((self.dir / "bad.wav").exists())
        self.cli("render", "-", "-o", "bad.wav", "--stems", ".", score=song(), code=4)
        self.assertFalse((self.dir / "bad.wav").exists())
        self.cli(
            "render",
            "-",
            "-o",
            "bad.wav",
            "--stems",
            "stems",
            score=song(parts=[synth(patch={"osc": [{"wave": "sine", "level": 0}]})]),
            code=3,
        )
        self.assertFalse((self.dir / "bad.wav").exists())
        self.assertFalse((self.dir / "stems").exists())

    def test_midi_structure_and_percussion(self):
        doc = song(
            parts=[
                synth(notes=[[0, "A4", 0.5], [0, "A4", 1]]),
                {"id": "drum", "instrument": "kick", "pattern": "four"},
            ]
        )
        meta = self.cli("midi", "-", "-o", "out.mid", score=doc)
        self.assertEqual(meta["merged_unisons"], 1)
        data = (self.dir / "out.mid").read_bytes()
        self.assertEqual(struct.unpack(">4sIHHH", data[:14]), (b"MThd", 6, 1, 3, 960))
        pos = 14
        chunks = []
        while pos < len(data):
            name, length = struct.unpack_from(">4sI", data, pos)
            self.assertEqual(name, b"MTrk")
            chunks.append(data[pos + 8 : pos + 8 + length])
            self.assertTrue(chunks[-1].endswith(b"\xff\x2f\x00"))
            pos += 8 + length
        self.assertEqual(pos, len(data))
        self.assertEqual(len(chunks), 3)
        self.assertIn(b"\xff\x51\x03\x07\xa1\x20", chunks[0])
        self.assertIn(b"\x90\x45", chunks[1])
        self.assertIn(b"\x99\x24", chunks[2])
        self.cli(
            "midi",
            "-",
            "-o",
            "too.mid",
            score=song(parts=[synth(id=f"p{i}") for i in range(16)]),
            code=3,
        )
        self.assertFalse((self.dir / "too.mid").exists())

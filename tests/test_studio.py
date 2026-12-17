"""Exercise the optional UI server through a temporary loopback socket."""

import http.client
import importlib.util
import io
import json
import pathlib
import shutil
import subprocess
import sys
import tempfile
import threading
import unittest
import wave
import zipfile

from common import ROOT, song

spec = importlib.util.spec_from_file_location("local_studio", ROOT / "studio" / "studio.py")
studio = importlib.util.module_from_spec(spec)
spec.loader.exec_module(studio)


class MissingEngine(unittest.TestCase):
    def test_editor_points_to_release_when_cli_is_missing(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = pathlib.Path(tmp) / "studio"
            folder.mkdir()
            editor = shutil.copy(ROOT / "studio" / "studio.py", folder)
            result = subprocess.run(
                [sys.executable, "-B", editor, "--no-browser"], cwd=tmp, capture_output=True,
                timeout=10,
            )
            self.assertNotEqual(result.returncode, 0)
            self.assertIn(b"github.com/BigNekoGames/yuranevo/releases/", result.stderr)

    @unittest.skipUnless(sys.platform == "win32", "Windows launchers")
    def test_launchers_never_compile_a_missing_engine(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = pathlib.Path(tmp)
            (folder / "build.cmd").write_text("@echo called>called.txt\n", encoding="ascii")
            for name in ("Yuranevo.cmd", "Studio.cmd"):
                shutil.copy(ROOT / name, folder)
                with self.subTest(launcher=name):
                    result = subprocess.run(
                        ["cmd.exe", "/d", "/c", name], cwd=tmp, capture_output=True,
                        input=b"\r\n", timeout=10,
                    )
                    self.assertFalse((folder / "called.txt").exists())
                    self.assertNotEqual(result.returncode, 0)
                    self.assertIn(b"github.com/BigNekoGames/yuranevo/releases/", result.stderr)


class Studio(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.server = studio.Studio()
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()

    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown()
        cls.thread.join(5)
        cls.server.server_close()

    def exchange(self, path, payload=None, headers=None, expected=200):
        client = http.client.HTTPConnection("127.0.0.1", self.server.server_port, timeout=10)
        self.addCleanup(client.close)
        head = {
            "Content-Type": "application/json",
            "X-Studio-Key": self.server.key,
            "Origin": self.server.origin,
        }
        head.update(headers or {})
        data = (
            payload
            if isinstance(payload, bytes)
            else json.dumps(payload).encode()
            if payload is not None
            else None
        )
        client.request("POST" if data else "GET", path, body=data, headers=head)
        response = client.getresponse()
        self.assertEqual(response.status, expected)
        return response.read()

    def test_compare_four_candidates(self):
        brief = {"version": 1, "style": "jazz", "seeds": {"rhythm": 15}}
        batch = json.loads(self.exchange("/api/candidates", brief))
        self.assertEqual(len(batch["candidates"]), 4)
        self.assertEqual(len(batch["pairs"]), 6)
        a, b = batch["candidates"][:2]
        inputs = {"left": a["score"], "right": b["score"]}
        result = json.loads(self.exchange("/api/compare", inputs))
        self.assertEqual(result["similarity"], batch["pairs"][0]["similarity"])
        self.exchange("/api/candidates", dict(brief, path="file.json"), expected=422)

    def test_fixed_seed_temperature_comparison(self):
        batch = json.loads(self.exchange("/api/temperatures", {"version": 1, "seed": "random"}))
        self.assertEqual(batch["vary"], "temperature")
        self.assertEqual([t["brief"]["temperature"] for t in batch["candidates"]], [0, 0.333, 0.667, 1])
        self.assertEqual({t["score"]["seed"] for t in batch["candidates"]}, {batch["seed"]})
        self.exchange("/api/temperatures", {"version": 1, "temperature": 2}, expected=422)

    def test_fixed_temperature_notice(self):
        pinned = dict(melody=0, rhythm=0.4, harmony=0.2, arrangement=1)
        brief = {"version": 1, "seed": 7, "temperatures": pinned}
        reply = json.loads(self.exchange("/api/temperatures", brief))
        self.assertEqual([w["code"] for w in reply["warnings"]], ["temperature_overridden"])
        self.assertEqual(reply["duplicate_groups"], [[1, 2, 3, 4]])
        self.assertEqual(reply["unique_scores"], 1)

    def test_editor_revision_routes(self):
        score = song(beats=8, parts=[{"id":"lead", "instrument":"piano",
                                      "notes":[[0,60,1], [1,64,1], [2,67,1]]}])
        reply = json.loads(self.exchange("/api/revise", dict(
            score=score, action="reprise", source_bars=[1,1], bars=[2,2])))
        next_score = reply["score"]
        self.assertEqual(reply["revision"]["seconds"], [2,4])
        report = json.loads(self.exchange("/api/diagnose", next_score))
        self.assertEqual(report["bars"], 2)
        request = dict(score=score, library=[next_score], threshold=1)
        self.assertEqual(len(json.loads(self.exchange("/api/search", request))["matches"]), 2)
        self.exchange("/api/search", dict(request, library=["file.json"]), expected=422)
        self.exchange("/api/revise", dict(score=score, action="invert", path="x"), expected=422)

    def test_assets_and_library(self):
        page = self.exchange("/")
        self.assertIn(self.server.key.encode(), page)
        self.assertNotIn(b"__LOCAL_KEY__", page)
        for url in studio.ASSETS:
            self.assertTrue(self.exchange(url))
        library = json.loads(self.exchange("/api/library"))
        self.assertIn("sketch", library["examples"])
        self.assertIn("choir", library["catalog"]["synth"]["presets"])

    def test_bilingual_editor_assets(self):
        page = self.exchange("/").decode()
        self.assertIn("Yuranevo", page)
        self.assertIn('id="language"', page)
        catalog = self.exchange("/i18n.js").decode()
        for key in ("Piano roll", "Effects", "Automation", "Browse sounds", "Save", "Export"):
            self.assertIn(json.dumps(key), catalog)
        self.assertIn("bindLanguage", self.exchange("/studio.js").decode())

    def test_only_local_studio_and_known_routes(self):
        self.exchange("/../README.md", expected=404)
        self.exchange("/", headers={"Host": "wrong.invalid"}, expected=403)
        self.exchange("/api/validate", song(), {"Origin": "null"}, 403)
        self.exchange("/api/validate", song(), {"X-Studio-Key": ""}, 403)
        self.exchange("/api/delete", song(), expected=404)
        bad = json.loads(self.exchange("/api/arrange", song(bpm=0), expected=422))
        self.assertEqual(bad["error"]["path"], "/bpm")

    def test_play_and_export(self):
        result = json.loads(self.exchange("/api/arrange", song()))
        self.assertEqual(result["events"], 2)
        audio = self.exchange("/api/render", song())
        with wave.open(io.BytesIO(audio)) as f:
            self.assertEqual((f.getsampwidth(), f.getnchannels(), f.getnframes()), (3, 2, 60000))
        self.assertTrue(self.exchange("/api/midi", song()).startswith(b"MThd"))
        self.exchange("/api/key", song(), expected=422)
        note = song()
        note["parts"][0]["notes"].pop()
        self.assertTrue(self.exchange("/api/key", note).startswith(b"RIFF"))
        with zipfile.ZipFile(io.BytesIO(self.exchange("/api/stems", song()))) as outputs:
            self.assertEqual(outputs.read("mix.wav"), audio)
            self.assertEqual(json.loads(outputs.read("score.json")), song())
            self.assertIn("parts/01_tune.wav", outputs.namelist())

    def test_compose_and_midi_input(self):
        reply = json.loads(self.exchange("/api/compose", {"version": 1, "style": "sand", "bars": 2}))
        self.assertEqual(reply["beats"], 7)
        source = reply["score"]
        source["parts"][0]["expression"] = "shake"
        midi = self.exchange("/api/midi_bends", source)
        self.assertTrue(midi.startswith(b"MThd"))
        self.exchange("/api/import", midi, expected=403)
        headers = {"Content-Type": "audio/midi"}
        self.exchange("/api/compose", midi, headers, 403)
        result = json.loads(self.exchange("/api/import", midi, headers))
        self.assertEqual(result["events"], reply["events"])
        self.assertEqual(result["midi"]["skipped_notes"], 0)
        self.assertEqual(result["midi"]["format"], 1)
        self.exchange("/api/import", b"Bad input", headers, 422)

    def test_timing(self):
        reply = json.loads(self.exchange("/api/fit", {"score": song(), "frames": 48, "fps": 24}))
        self.assertEqual(reply["frames"], 96000)
        for bad in [[], {"score": song(), "out": "bad"}, {"score": song(), "seconds": "-o"}]:
            self.exchange("/api/fit", bad, expected=422)

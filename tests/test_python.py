"""Python wrapper contracts against the real engine and direct CLI output."""

import os
import re
import subprocess
import sys
import wave
from unittest.mock import patch

from common import EXE, ROOT, Case, song
from yuranevo import Engine, Song, YuranevoError


class PythonClient(Case):
    def test_quick_start_matches_cli_byte_for_byte(self):
        track = Song(bpm=120)
        track.add("piano", chords=["C", "Am", "F", "G"])
        track.add("violin", melody=["C5", "E5", "G5"])
        track.add("drums", pattern="jazz")
        summary = track.validate()
        self.assertEqual((summary["parts"], summary["beats"], summary["frames"]), (5, 16, 456000))
        output = self.dir / "音 楽 & take.wav"
        result = track.render(output, jobs=1, buffer_mib=8)
        self.assertEqual(result["metrics"]["clipped"], 0)
        self.assertGreater(result["buffered_bytes"], 0)
        raw = track.to_dict()
        self.assertEqual(raw["chords"], [[0, "C"], [4, "Am"], [8, "F"], [12, "G"]])
        self.assertEqual(raw["parts"][1]["notes"], [[0, "C5", 1], [1, "E5", 1], [2, "G5", 1]])
        self.render(raw, "direct.wav")
        self.assertEqual(output.read_bytes(), (self.dir / "direct.wav").read_bytes())

    def test_rests_repeats_and_synth_controls(self):
        score = Song(seed=45, loop=True)
        score.add("fm_keys", melody=[None, "D5", 69, None], step=0.5, cycle=2, pan=-0.2)
        score.add("fm_keys", notes=[(0, "A3", 1, 0.5, "accent")], start=3)
        score.add("synth", patch="choir", melody=["D4"], inserts=[{"type": "highpass"}])
        self.assertEqual(score.beats, 4)
        self.assertEqual(score.part("fm_keys")["instrument"], "synth")
        self.assertEqual(score.part("fm_keys")["patch"], "fm_keys")
        self.assertEqual(score.part("fm_keys_2")["notes"], [[0, "A3", 1, 0.5, "accent"]])
        self.assertEqual(score.validate()["events"], 6)
        self.assertEqual(Song().add("piano", melody=[60, None, None]).beats, 3)

    def test_catalog_and_drum_kits(self):
        engine = Engine(EXE)
        sounds = engine.sounds()
        self.assertEqual(len(sounds), 352)
        for sound in sounds:
            self.assertEqual(engine.sound(sound["id"]), sound["part"])
        self.assertIn("violin", {s["id"] for s in engine.sounds("violin")})
        for kit in ["jazz", "rock", "club"]:
            track = Song(engine=engine).add("drums", pattern=kit)
            self.assertEqual(track.validate()["parts"], 3)
        self.assertEqual(engine.call("--version")["engine"], self.cli("--version")["engine"])

    def test_inference_harmony_and_isolation(self):
        source = ["Dm7", "G7"]
        score = Song().add("piano", chords=source, chord_beats=2, pattern="comp")
        score.add("upright", pattern="walk")
        source[1] = "BadChord"
        self.assertEqual(score.validate()["beats"], 4)
        expanded = score.arrange()
        self.assertIn("notes", expanded.part("piano"))
        self.assertNotIn("notes", score.part("piano"))
        original = score.to_dict()
        modified = Song.from_dict(original)
        original["parts"].clear()
        modified.part("piano")["gain_db"] = -5
        self.assertNotIn("gain_db", score.part("piano"))
        self.assertEqual(modified.validate()["parts"], 2)

    def test_rejected_add_preserves_score(self):
        track = Song().add("piano", chords=["Am", "F"])
        before = track.to_dict()
        bad = [
            ("violin", {"chords": ["Em", "F"]}),
            ("violin", {"melody": "C4"}),
            ("violin", {"melody": [None]}),
            ("violin", {"melody": [60], "step": 0}),
            ("piano", {"notes": [[0, 60, 1]], "id": "piano"}),
            ("piano", {"chords": ["Am"], "melody": [60]}),
            ("drums", {"pattern": "unknown"}),
            ("missing", {"melody": [60]}),
            ("kick", {"notes": [[0, "x", 1]], "pattern": "four"}),
            ("fm_keys", {"patch": "choir", "melody": [60]}),
        ]
        for name, options in bad:
            with self.subTest(options=options), self.assertRaises(ValueError):
                track.add(name, **options)
            self.assertEqual(track.to_dict(), before)

    def test_save_load_and_no_overwrite(self):
        track = Song.from_dict(song())
        target = self.dir / "テスト.json"
        track.save(target)
        self.assertEqual(Song.load(target).to_dict(), song())
        with self.assertRaises(FileExistsError):
            track.save(target)
        output = self.dir / "kept.wav"
        output.write_bytes(b"preserve")
        with self.assertRaises(YuranevoError) as ctx:
            track.render(output)
        self.assertEqual(ctx.exception.exit_code, 4)
        self.assertEqual(output.read_bytes(), b"preserve")
        duplicate = self.dir / "bad.json"
        duplicate.write_text('{"bpm":115,"bpm":110}', encoding="utf8")
        with self.assertRaises(YuranevoError):
            Song.load(duplicate)

    def test_structured_errors_and_engine_path(self):
        with self.assertRaises(YuranevoError) as ctx:
            Song(bpm=0).add("piano", melody=[60]).validate()
        err = ctx.exception
        self.assertEqual(
            (err.command, err.code, err.path, err.exit_code), ("validate", "range", "/bpm", 3)
        )
        self.assertFalse(err.result["ok"])
        with self.assertRaises(YuranevoError) as ctx:
            Song.from_dict(song(engine="should-never-run"))
        self.assertEqual(ctx.exception.path, "/engine")
        with self.assertRaises(ValueError):
            Song.from_dict(song(bpm=float("nan")))
        with patch.dict(os.environ, YURANEVO_ENGINE=str(self.dir / "absent")):
            with self.assertRaisesRegex(FileNotFoundError, "YURANEVO_ENGINE") as missing:
                Engine().call("help")
            self.assertIn("github.com/BigNekoGames/yuranevo/releases/", str(missing.exception))
            self.assertTrue(Engine(EXE).call("help")["ok"])

    def test_compose_fit_midi_stems(self):
        source = Song.compose(style="jazz", key="D", bars=4, seed=21)
        self.assertEqual(
            source.to_dict(), Song.compose(dict(style="jazz", key="D", bars=4, seed=21)).to_dict()
        )
        self.assertEqual(source.fit(seconds=10).validate()["frames"], 480000)
        with self.assertRaises(ValueError):
            source.fit(frames=300)
        direct = Song.from_dict(song())
        timed = direct.fit(frames=30, fps="30")
        self.assertEqual(timed.validate()["frames"], 48000)
        self.assertEqual(direct.validate()["frames"], 60000)
        timed.render(self.dir / "mix.wav", stems=self.dir / "stems")
        files = list((self.dir / "stems").glob("*.wav"))
        self.assertEqual(len(files), 1)
        with wave.open(str(files[0]), "rb") as stem:
            self.assertEqual(
                (stem.getnframes(), stem.getnchannels(), stem.getsampwidth()), (48000, 2, 3)
            )
        path = self.dir / "notes.mid"
        direct.midi(path, bends=True)
        imported = Song.from_midi(path)
        self.assertEqual(imported.validate()["events"], 2)
        self.assertIn("midi", imported.info)

    def test_python_readme_recipes(self):
        def snippets(page):
            return re.findall(
                r"```python\n(.*?)```", (ROOT / page).read_text(encoding="utf8"), re.S
            )

        samples = snippets("README.md")
        self.assertEqual(samples, snippets("README.en.md"))
        guide = snippets("docs/python.md")
        self.assertEqual(guide, snippets("docs/python.en.md"))
        self.assertEqual(len(guide), 4)
        env = {**os.environ, "PYTHONPATH": str(ROOT), "YURANEVO_ENGINE": str(EXE)}
        proc = subprocess.run(
            [sys.executable, "-B", "-c", "\n".join(samples + guide)],
            env=env,
            cwd=self.dir,
            capture_output=True,
            timeout=60,
        )
        self.assertEqual(proc.returncode, 0, proc.stderr[:500])
        for filename in (
            "music.wav",
            "cue.wav",
            "night.mid",
            "night.wav",
            "night.json",
            "expanded.json",
            "take-1.json",
            "take-2.json",
            "take-1.wav",
            "take-2.wav",
        ):
            self.assertTrue((self.dir / filename).is_file())
        self.assertIn(b"range /bpm 3", proc.stdout)

    def test_demo(self):
        env = {**os.environ, "YURANEVO_ENGINE": str(EXE)}
        proc = subprocess.run(
            [sys.executable, "-B", ROOT / "python_demo.py"],
            cwd=self.dir,
            env=env,
            capture_output=True,
            timeout=60,
        )
        self.assertEqual(proc.returncode, 0, proc.stderr[:500])
        (folder,) = (self.dir / "out").glob("pavilion-*")
        report = Song.load(folder / "score.json").validate()
        self.assertEqual(report["parts"], 7)
        self.assertEqual((folder / "pavilion.wav").stat().st_size, 44 + report["frames"] * 6)
        self.assertTrue((folder / "notes.mid").read_bytes().startswith(b"MThd"))

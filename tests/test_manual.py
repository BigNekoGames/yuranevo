"""Check shipped recipes against the executable and the offline index."""

import json
import re
import subprocess
import sys

from common import Case, ROOT, song, synth


def examples(page, language="json"):
    text = (ROOT / "docs" / page).read_text(encoding="utf-8")
    blocks = re.findall("```" + language + r"\n(.*?)```", text, re.DOTALL)
    if language == "json":
        return [json.loads(block) for block in blocks]
    return blocks


class Manual(Case):
    def test_sound_map_is_current(self):
        data = subprocess.check_output([sys.executable, "-B", ROOT / "tools/sound_map.py"])
        self.assertEqual(data.decode(), (ROOT / "docs/sounds.md").read_text(encoding="utf-8"))

    def test_performance_and_patch_recipes(self):
        gesture, score, voice, effects = examples("expression.md")
        self.cli("validate", "-", score=score)
        wind = {"id": "wind", "instrument": "ney", "inserts": effects, "notes": [gesture]}
        vocal = {"id": "vocal", "instrument": "vox_air", "notes": [voice]}
        self.cli("validate", "-", score=song(parts=[wind, vocal]))
        partial, routes, motion, wavetable = examples("synth.md")
        self.cli("validate", "-", score=song(parts=[synth(patch=wavetable)]))
        self.cli(
            "validate",
            "-",
            score=song(beats=8, parts=[synth(patch=dict(partial, routes=routes), automation=motion)]),
        )

    def test_composition_recipes(self):
        for brief in examples("compose.md"):
            self.cli("compose", "-", score=brief)
        files = sorted((ROOT / "tools").glob("*-brief.json"))
        self.assertEqual(len(files), 3)
        for path in files:
            with self.subTest(path=path.name):
                score = self.cli("compose", path)["score"]
                self.cli("validate", "-", score=score)
                if path.name == "club-brief.json":
                    self.assertTrue(score["loop"])
                    self.assertEqual(self.cli("validate", "-", score=score)["frames"], 720000)

    def test_agent_timing_workflow(self):
        client, cue = examples("agent-guide.md", "python")
        setup = client.split("source = json.loads", 1)[0].replace(
            'Path("out")', "Path(" + repr(str(self.dir)) + ")"
        )
        proc = subprocess.run(
            [sys.executable, "-B", "-c", setup + "\n" + cue], cwd=ROOT, capture_output=True, timeout=120
        )
        self.assertEqual(proc.returncode, 0, proc.stderr[:400])
        self.assertEqual(next(self.dir.glob("*/loop.wav")).stat().st_size, 44 + 720000 * 6)

    def test_revision_examples(self):
        for name in ("revise", "harmonize"):
            result = self.cli("revise", ROOT / "docs" / (name + ".json"))
            self.cli("validate", "-", score=result["score"])
        self.cli("validate", ROOT / "docs" / "mixed-meter.json")
        recipe, = examples("revision.en.md", "python")
        path = self.dir / "answer.wav"
        recipe = recipe.replace('"answer.wav"', repr(str(path)))
        proc = subprocess.run([sys.executable, "-B", "-c", recipe], cwd=ROOT,
                              capture_output=True, timeout=120)
        self.assertEqual(proc.returncode, 0, proc.stderr[:400])
        self.assertGreater(path.stat().st_size, 44)

    def test_relative_document_links(self):
        pages = [ROOT / "README.md", ROOT / "README.en.md", ROOT / "AGENTS.md", *(ROOT / "docs").glob("*.md")]
        for page in pages:
            for link in re.findall(r"\]\(([^)]+)\)", page.read_text(encoding="utf-8")):
                if link.startswith(("https://", "#")):
                    continue
                target = (page.parent / link.split("#")[0]).resolve()
                self.assertTrue(
                    target.is_relative_to(ROOT) and target.exists(), f"{page.name} -> {link}"
                )

    def test_readme_starts_with_agent_workflow(self):
        for name in ("README.md", "README.en.md", "README.html"):
            text = (ROOT / name).read_text(encoding="utf-8")
            compose = text.index("lac.exe compose")
            validate = text.index("lac.exe validate")
            render = text.index("lac.exe render")
            video = text.index("media/studio-")
            self.assertLess(compose, validate)
            self.assertLess(validate, render)
            self.assertLess(render, video)

    def test_music_setup_points_to_prebuilt_packages(self):
        releases = "https://github.com/BigNekoGames/yuranevo/releases/"
        for name in (
            "AGENTS.md", "docs/agent-guide.md", "docs/python.md", "docs/python.en.md",
            "docs/studio.md", "README.md", "README.en.md", "README.html",
        ):
            with self.subTest(name=name):
                text = (ROOT / name).read_text(encoding="utf-8")
                self.assertIn(releases + "latest", text)
                self.assertIn("START_HERE.txt", text)
                # Keep compiler commands in the developer guide.
                self.assertNotIn("build.cmd", text)
                self.assertNotIn("g++ -std", text)

    def test_quick_starts_link_to_the_same_release_assets(self):
        japanese = (ROOT / "README.md").read_text(encoding="utf-8")
        english = (ROOT / "README.en.md").read_text(encoding="utf-8")
        html = (ROOT / "README.html").read_text(encoding="utf-8")
        tag = re.search(r"releases/tag/(v\d+\.\d+\.\d+)", japanese)
        self.assertIsNotNone(tag)
        version = tag[1]
        for page in (japanese, english, *html.split('<section id="')[1:]):
            setup = page.split("lac.exe compose", 1)[0]
            base = f"https://github.com/BigNekoGames/yuranevo/releases/download/{version}/"
            self.assertIn(base + "SHA256SUMS.txt", setup)
            self.assertIn(base + f"Yuranevo-{version}-Windows-x64.zip", setup)
            self.assertIn(base + f"Yuranevo-{version}-Linux-x64.tar.gz", setup)

    def test_showcase_covers_each_listening_example(self):
        tracks = json.loads((ROOT / "tools/showcase/tracks.json").read_bytes())
        expected = {file.stem for file in (ROOT / "media/audio").glob("*.mp3")}
        self.assertCountEqual([row[0] for row in tracks], expected)
        for key, style, label in tracks:
            self.assertTrue(style.strip() and label.strip())
            self.assertTrue(any((ROOT / folder / f"{key}.json").is_file()
                                for folder in ("examples", "media/scores")), key)

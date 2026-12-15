"""Run the agent guide so its examples cannot silently go stale."""

import json
import pathlib
import re
import subprocess
import sys

from common import ROOT, Case


class Guide(Case):
    def test_example(self):
        guide = (ROOT / "docs/agent-guide.md").read_text(encoding="utf8")
        data = re.search(r"```json\n(.*?)```", guide, re.DOTALL).group(1)
        reply = self.render(json.loads(data))
        self.assertEqual(reply["frames"], 192000)
        error = self.cli("validate", "-", score=dict(json.loads(data), bpm=0), code=3)["error"]
        self.assertEqual(error["message"], "Expected value in 30..300")

    def test_client(self):
        guide = (ROOT / "docs/agent-guide.md").read_text(encoding="utf8")
        example = re.search(r"```python\n(.*?)```", guide, re.DOTALL).group(1)
        # Keep generated files in the test's own temporary directory.
        example = example.replace('Path("out")', "Path(" + repr(str(self.dir)) + ")")
        proc = subprocess.run(
            [sys.executable, "-B", "-c", example], cwd=ROOT, capture_output=True, timeout=30
        )
        self.assertEqual(proc.returncode, 0, proc.stderr[:300])
        take = next(pathlib.Path(self.dir).iterdir())
        self.assertTrue((take / "mix.wav").is_file())
        self.assertTrue((take / "notes.mid").is_file())
        self.assertEqual(len(list((take / "parts").glob("*.wav"))), 3)

    def test_schema_matches_catalog(self):
        schema = json.loads((ROOT / "schema/score.v1.schema.json").read_bytes())
        defs = schema["$defs"]
        props = defs["part"]["properties"]
        catalog = self.cli("catalog")
        self.assertEqual(props["instrument"]["enum"], [s["id"] for s in catalog["instruments"]])
        self.assertEqual(props["pattern"]["enum"], [s["id"] for s in catalog["patterns"]])
        self.assertEqual(defs["preset"]["enum"], list(catalog["synth"]["presets"]))
        self.assertEqual(defs["osc"]["properties"]["wave"]["enum"], catalog["synth"]["waves"])

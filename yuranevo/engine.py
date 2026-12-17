"""Small, synchronous client for the native engine's JSON protocol."""

import json
import os
import subprocess
from copy import deepcopy
from functools import cached_property
from pathlib import Path


class YuranevoError(RuntimeError):
    """A rejected command. The engine's complete JSON reply is in result."""

    def __init__(self, command: str, exit_code: int, result: dict):
        self.command = command
        self.exit_code = exit_code
        self.result = result
        error = result["error"]
        self.code = error["code"]
        self.path = error["path"]
        super().__init__(f"{command} [{self.code}] {self.path or '/'}: {error['message']}")


class Engine:
    """Use an explicit executable, YURANEVO_ENGINE or the bundled CLI."""

    def __init__(self, executable: str | Path | None = None, *, timeout: float = 120):
        default = (
            Path(__file__).resolve().parents[1]
            / "build"
            / ("lac.exe" if os.name == "nt" else "lac")
        )
        path = executable if executable is not None else os.environ.get("YURANEVO_ENGINE", default)
        self.executable = Path(path).expanduser().resolve()
        self.timeout = timeout

    def call(self, command: str, *args: str | Path, data: dict | bytes | None = None) -> dict:
        """Pass a score, brief or MIDI bytes on stdin and return the JSON response."""
        if not self.executable.is_file():
            raise FileNotFoundError(
                f"Yuranevo engine not found at {self.executable}. "
                "Set YURANEVO_ENGINE to the full path of a trusted lac executable "
                "or extract the package for your OS from "
                "https://github.com/BigNekoGames/yuranevo/releases/latest"
            )
        argv = [str(self.executable), command]
        if data is not None:
            argv.append("-")
            if not isinstance(data, bytes):
                data = json.dumps(data, ensure_ascii=False, allow_nan=False, separators=(",", ":"))
                data = data.encode("utf-8")
        argv.extend(os.fspath(arg) for arg in args)
        proc = subprocess.run(
            argv,
            input=data or b"",
            capture_output=True,
            timeout=self.timeout,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
        try:
            result = json.loads(proc.stdout)
        except (ValueError, UnicodeError) as exc:
            raise RuntimeError(f"{command} returned invalid JSON (exit {proc.returncode})") from exc
        if not isinstance(result, dict) or not isinstance(result.get("ok"), bool):
            raise RuntimeError(f"{command} returned an invalid engine response")
        if not result["ok"] or proc.returncode:
            if not isinstance(result.get("error"), dict):
                raise RuntimeError(f"{command} failed without an error object")
            raise YuranevoError(command, proc.returncode, result)
        return result

    def sounds(self, query: str = "") -> list[dict]:
        """Find sound IDs, labels and score fields using the installed sound bank."""
        result = self.call("sounds", query) if query else self.call("sounds")
        return result["sounds"]

    def candidates(self, brief: dict, *, count: int = 4, vary: str = "all") -> dict:
        """Return validated briefs, scores and all pairwise similarities.

        Use vary="temperature" to sweep 0 through 1 with a single seed.
        A brief with seed="random" resolves once per batch.
        Inspect warnings, unique_scores and duplicate_groups before auditioning.
        Duplicate groups contain one-based take numbers for identical scores.
        """
        return self.call("candidates", "--count", str(count), "--vary", vary,
                         data={"version": 1, **brief})

    def revise(self, score: dict, action: str, **options) -> dict:
        """Edit inclusive, one-based bars. Returns a new score and a revision report."""
        return self.call("revise", data={"score": score, "action": action, **options})

    def diagnose(self, score: dict) -> dict:
        """Return listening suggestions with part IDs and bar numbers."""
        return self.call("diagnose", data=score)

    def search(self, score: dict, library: list[dict], **options) -> dict:
        """Look for a phrase in an explicit list of scores, in any key."""
        return self.call("search", data={"score": score, "library": library, **options})

    def compare(self, left: dict, right: dict) -> dict:
        """Measure symbolic similarity. Missing features on both sides are None."""
        return self.call("compare", data={"left": left, "right": right})["similarity"]

    @cached_property
    def _parts(self) -> dict[str, dict]:
        # Cache only the sound definitions, never a rendered take or user score.
        return {sound["id"]: sound["part"] for sound in self.sounds()}

    def sound(self, name: str) -> dict:
        """Resolve a short name such as fm_keys to editable score fields."""
        if name == "synth":
            return {"instrument": "synth"}
        if name not in self._parts:
            raise ValueError(f"Unknown sound {name!r}. Use Engine().sounds() to list IDs.")
        return deepcopy(self._parts[name])

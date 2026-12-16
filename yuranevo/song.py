"""Build ordinary score-v1 documents. All synthesis stays in the engine."""

from __future__ import annotations

import json
import math
from copy import deepcopy
from pathlib import Path
from typing import Sequence

from .engine import Engine

# Each kit becomes three ordinary, individually editable percussion parts.
# Rows contain a sound ID, engine pattern and level in dB.
_KITS = {
    "jazz": (("concert_kick", "four", -14), ("brush", "brushes", -8), ("ride", "swing_ride", -9)),
    "rock": (("kick", "skip", -4), ("snare", "backbeat", -5), ("hat", "eighths", -10)),
    "club": (("sub_kick", "four", -4), ("clap", "backbeat", -7), ("open_hat", "offbeat", -10)),
}


def _spacing(value: float, name: str) -> None:
    if isinstance(value, bool) or not math.isfinite(value) or value <= 0:
        raise ValueError(f"{name} must be a positive number of beats")


def _melody(pitches: Sequence, step: float) -> list[list]:
    _spacing(step, "step")
    if isinstance(pitches, (str, bytes)):
        raise ValueError("Use a list of pitches with None for rests")
    rows = [[i * step, pitch, step] for i, pitch in enumerate(pitches) if pitch is not None]
    if not rows:
        raise ValueError("A melody needs at least one sounding note")
    return rows


def _kit(pattern: str, prefix: str, options: dict) -> list[dict]:
    if pattern not in _KITS:
        raise ValueError("Choose a drum kit pattern from jazz, rock or club")
    parts = []
    for sound, rhythm, gain in _KITS[pattern]:
        part = {"id": f"{prefix}_{sound}", "instrument": sound, "pattern": rhythm, "gain_db": gain}
        if pattern == "jazz":
            part["swing"] = 0.83
        parts.append({**part, **options})
    return parts


class Song:
    """A score in beats. Set beats to fix its length or let add() infer it."""

    def __init__(
        self,
        bpm: float = 120,
        *,
        beats: float | None = None,
        seed: int = 1,
        engine: Engine | None = None,
        **settings,
    ):
        if {"parts", "version"} & settings.keys():
            raise ValueError("Use Song.from_dict() for a complete score")
        self.engine = engine if engine is not None else Engine()
        self._score = {"version": 1, "bpm": bpm, "seed": seed, "parts": [], **deepcopy(settings)}
        self._fixed_beats = beats
        self._length = 0.0
        self.info: dict = {}

    @property
    def beats(self) -> float:
        """A pattern with no specified duration defaults to a four-beat phrase."""
        if self._fixed_beats is not None:
            return self._fixed_beats
        return self._length or 4

    def to_dict(self) -> dict:
        """Return an independent JSON-compatible score, including inferred length."""
        return {**deepcopy(self._score), "beats": self.beats}

    def part(self, part_id: str) -> dict:
        """Get a live part for editing, e.g. song.part('piano')['pan'] = -0.3."""
        for part in self._score["parts"]:
            if part["id"] == part_id:
                return part
        raise KeyError(part_id)

    def add(
        self,
        sound: str,
        *,
        id: str | None = None,
        chords: Sequence[str] | None = None,
        chord_beats: float = 4,
        melody: Sequence[str | int | None] | None = None,
        step: float = 1,
        notes: Sequence[Sequence] | None = None,
        pattern: str | None = None,
        **options,
    ) -> Song:
        """Add one sound or a kit. Chords set shared harmony and default to hold."""
        if "instrument" in options:
            raise ValueError("Use the sound argument to select the instrument")
        if chords is None and chord_beats != 4:
            raise ValueError("chord_beats requires chords")
        if melody is None and step != 1:
            raise ValueError("step requires melody")
        changes = None
        length = 0.0
        if chords is not None:
            if (
                isinstance(chords, (str, bytes))
                or not chords
                or not all(isinstance(c, str) for c in chords)
            ):
                raise ValueError("Use a nonempty list of chord names")
            if sound == "drums" or melody is not None or notes is not None:
                raise ValueError("Put chords on a separate pitched accompaniment part")
            _spacing(chord_beats, "chord_beats")
            changes = [[i * chord_beats, chord] for i, chord in enumerate(chords)]
            if self._score.get("chords", changes) != changes:
                raise ValueError(
                    "Harmony is shared. Reuse it with pattern= instead of replacing it."
                )
            length = len(chords) * chord_beats
            if pattern is None:
                pattern = "hold"

        if sum(x is not None for x in (melody, notes, pattern)) != 1:
            raise ValueError("Choose one of melody, notes, pattern or chord accompaniment")
        if melody is not None:
            notes = _melody(melody, step)
        start = options.get("start", 0)
        used = {part["id"] for part in self._score["parts"]}
        name = id if id is not None else sound
        if sound == "drums":
            if pattern is None:
                raise ValueError("Use a kit pattern or add an individual drum such as kick")
            parts = _kit(pattern, name, options)
        else:
            if id is None:
                index = 2
                while name in used:
                    name = f"{sound}_{index}"
                    index += 1
            fields = self.engine.sound(sound)
            if "patch" in fields and "patch" in options:
                raise ValueError("Use 'synth' as the sound when supplying a patch")
            part = {"id": name, **fields, **options}
            if notes is not None:
                if not notes or any(
                    not isinstance(row, (tuple, list)) or len(row) < 3 for row in notes
                ):
                    raise ValueError("Use note rows [beat, pitch, duration, ...]")
                part["notes"] = [list(row) for row in notes]
                phrase = (
                    len(melody) * step
                    if melody is not None
                    else max(row[0] + row[2] for row in notes)
                )
                length = max(length, start + max(phrase, options.get("cycle", 0)))
            else:
                part["pattern"] = pattern
            parts = [part]

        # Check the whole addition before mutating the current arrangement.
        for part in parts:
            if part["id"] in used:
                raise ValueError(
                    f"Duplicate part ID {part['id']!r}. Give the new part a unique id."
                )
        length = max(self._length, length, options.get("end", 0))
        new_parts = deepcopy(parts)
        if changes is not None:
            self._score["chords"] = changes
        self._score["parts"].extend(new_parts)
        self._length = length
        return self

    @classmethod
    def _from_result(cls, engine: Engine, result: dict) -> Song:
        song = cls(engine=engine)
        song._score = result.pop("score")
        song._fixed_beats = song._score["beats"]
        song.info = result
        return song

    @classmethod
    def from_dict(cls, score: dict, *, engine: Engine | None = None) -> Song:
        """Validate and copy a complete v1 score without making it executable configuration."""
        engine = engine if engine is not None else Engine()
        result = engine.call("validate", data=score)
        return cls._from_result(engine, {**result, "score": deepcopy(score)})

    @classmethod
    def load(cls, path: str | Path, *, engine: Engine | None = None) -> Song:
        """Load a JSON score. Validate the original bytes to catch duplicate keys."""
        engine = engine if engine is not None else Engine()
        data = Path(path).read_bytes()
        result = engine.call("validate", data=data)
        return cls._from_result(engine, {**result, "score": json.loads(data)})

    @classmethod
    def compose(cls, brief: dict | None = None, *, engine: Engine | None = None, **fields) -> Song:
        """Generate a score from a brief dict or keyword fields."""
        if brief is not None and fields:
            raise ValueError("Pass either a brief dictionary or keyword fields")
        engine = engine if engine is not None else Engine()
        data = {"version": 1, **(brief if brief is not None else fields)}
        return cls._from_result(engine, engine.call("compose", data=data))

    @classmethod
    def from_midi(cls, path: str | Path, *, engine: Engine | None = None) -> Song:
        """Import a MIDI file. Read conversion counters at song.info['midi']."""
        engine = engine if engine is not None else Engine()
        return cls._from_result(engine, engine.call("import", Path(path).resolve()))

    def revise(self, action: str, **options) -> Song:
        """Return a separate Song. Read its info['revision'] for the affected range."""
        return self._from_result(self.engine, self.engine.revise(self.to_dict(), action, **options))

    def diagnose(self) -> dict:
        """Find repeated bars, wide leaps and possible register clashes."""
        return self.engine.diagnose(self.to_dict())

    def search(self, library: list[Song], **options) -> dict:
        """Search other songs for a transposed or rhythmically similar phrase."""
        return self.engine.search(self.to_dict(), [other.to_dict() for other in library], **options)

    def validate(self) -> dict:
        """Return the engine's summary or raise YuranevoError at the first invalid field."""
        return self.engine.call("validate", data=self.to_dict())

    def save(self, path: str | Path) -> Path:
        """Validate and write UTF-8 JSON to a new file."""
        score = self.to_dict()
        text = json.dumps(score, ensure_ascii=False, allow_nan=False, indent=2) + "\n"
        # Validate the bytes we will write, including the engine's input size limit.
        self.engine.call("validate", data=text.encode("utf-8"))
        path = Path(path)
        with path.open("x", encoding="utf-8", newline="\n") as output:
            output.write(text)
        return path

    def arrange(self) -> Song:
        """Return a separate score with patterns expanded to editable notes."""
        return self._from_result(self.engine, self.engine.call("arrange", data=self.to_dict()))

    def fit(
        self,
        *,
        seconds: float | None = None,
        frames: int | None = None,
        fps: str | int | None = None,
    ) -> Song:
        """Return a tempo-adjusted copy for a duration or video frame count."""
        if seconds is not None and frames is None and fps is None:
            args = ["--seconds", str(seconds)]
        elif seconds is None and frames is not None and fps is not None:
            args = ["--frames", str(frames), "--fps", str(fps)]
        else:
            raise ValueError("Use seconds alone or frames with fps")
        return self._from_result(self.engine, self.engine.call("fit", *args, data=self.to_dict()))

    def render(
        self,
        path: str | Path,
        *,
        stems: str | Path | None = None,
        jobs: int | None = None,
        buffer_mib: int | None = None,
    ) -> dict:
        """Write a new stereo WAV and optionally one WAV per part. Return mix metrics."""
        args = ["-o", path]
        if stems is not None:
            args.extend(["--stems", stems])
        if jobs is not None:
            args.extend(["--jobs", str(jobs)])
        if buffer_mib is not None:
            args.extend(["--buffer-mib", str(buffer_mib)])
        return self.engine.call("render", *args, data=self.to_dict())

    def midi(self, path: str | Path, *, bends: bool = False) -> dict:
        """Write a new Type 1 MIDI file."""
        args = ["-o", path]
        if bends:
            args.append("--bends")
        return self.engine.call("midi", *args, data=self.to_dict())

# Agent guide · engine 0.3.0 · score v1

This is a local executable with a UTF-8 JSON protocol. Any agent with permission to run a local process can use it, including Codex, Claude Code and Antigravity. No agent SDK, account, language model, network access or background process is needed by the engine.

Use `build/lac.exe` on Windows or `./build/lac` on Linux x86-64. Build at the repository root with `.\build.cmd` on Windows. On Ubuntu 24.04, use the following with G++ installed.

```sh
mkdir -p build
g++ -std=c++17 -O2 -pthread src/*.cpp -o build/lac
./build/lac --version
```

See the [Linux checks and memory measurements](linux.md). For Python 3.10+ use the [Song and Engine API](python.en.md) or the standalone subprocess example below. The engine accepts the same bytes from any language.

## Rights and publication

A successful `validate` or `render` confirms a technical result. Yuranevo does not check for similarity to existing works or clear third-party rights. When handing off a track, identify any external inputs and permissions that remain unverified. Do not describe a track as cleared for commercial use based on an engine result. See the [disclaimer and support policy](../DISCLAIMER.md#english).

## Typical job

1. Use `styles` to get a starting brief, `sounds` to choose a lead and `compose` to generate a score. For an exact melody, use [a score](../examples/sketch.json) directly. `import` is another starting point if you have a MIDI file.
2. Run `validate`. Fix the first error at its JSON Pointer. Use `arrange` to inspect timing and voice leading.
3. Run `render` with a new path. Read `frames`, `seconds`, `metrics`, `elapsed_ms` and, where available, `peak_memory_bytes`. Listen before judging musical quality.
4. Preserve the score, seed, engine build and output together. Change one musical variable per A/B comparison. Use `--jobs 1` when CPU contention matters.

| Invocation | Result |
|---|---|
| `lac --version` | Engine and score versions |
| `lac help` | Command list and playable object in `score` |
| `lac catalog` | Instruments, accompaniment patterns, articulations, parameter choices and the full synth bank |
| `lac sounds [WORD]` | `sounds[]` with Japanese label, ID, kind, family, MIDI address and a ready-to-merge `part` object |
| `lac audition SOUND -o preview.wav` | Short stereo preview and its editable `score` |
| `lac styles` | `styles`, `scales` and a starter `brief` |
| `lac compose BRIEF [-o song.json]` | Seeded composition from a [brief](../schema/brief.v1.schema.json) |
| `lac fit SCORE --seconds 15 [-o timed.json]` | Adjusts only BPM, including the existing tail in the target |
| `lac fit SCORE --frames 360 --fps 30000/1001` | Matches video duration to the closest audio sample |
| `lac import INPUT.mid [-o song.json]` | Score plus `midi` counters for notes and conversions |
| `lac gesture scoop` | Editable expression in `expression` |
| `lac tuning just D` | Twelve offsets in `tuning_cents`, indexed from C |
| `lac patch choir` | Fully expanded patch in `patch` |
| `lac validate SCORE` | Summary including rendered length and maximum concurrent voices |
| `lac arrange SCORE` | Summary plus a playable expanded object in `score` |
| `lac arrange SCORE -o notes.json` | Writes the bare score to a new file, returns a summary |
| `lac render SCORE -o mix.wav [--stems NEW_DIR] [--jobs 1..8] [--buffer-mib 1..64]` | Stereo PCM24 mix, optional stems and level measurements |
| `lac midi SCORE -o notes.mid [--bends]` | Type 1 MIDI with 960 ticks per quarter, optional per-note pitch |

`SCORE` and `BRIEF` are paths or `-` for UTF-8 JSON on stdin. `import` accepts a path or binary MIDI on stdin. With `compose`, `fit`, `import` or `arrange`, omit `-o` to get the result in `score`. With `-o` the file is a bare score and stdout contains a summary. Supply output paths as separate arguments. The parent directory must exist. Existing files and existing stem directories are rejected. The score itself cannot specify paths. A command emits one JSON object on stdout. Exit status 0 indicates success.

## Developing a melody over a longer form

With the **v0.3.0 engine**, check `lac styles` for `generators` and `sections`. The older v0.2 executable does not accept the new brief fields. Start with [After Hours](after-hours.json), a 56-bar jazz example. Run `lac compose docs/after-hours.json -o take.json` from the repository root, then validate and render the score. In the editor, open the same brief and choose **Compose** to inspect it.

- **Harmony** · Omit `progression` for automatic changes. A list such as `["Dm7","G7"]` intentionally cycles every two bars, one chord per bar. Check `composition.progression_repeats` on stdout. With automatic harmony, `complexity` (0–1, default 0.52) adjusts chord colour, inversions and passing dominants. A bar can contain two chords. Use the beat offsets in `score.chords`.
- **Melody** · A short `motif` uses scale degrees relative to 0. Strong notes follow chords. `variation` (0–1, default 0.65) governs changes in contour, rhythm and rests. At zero, chords, section roles and the ending can still alter the line. Keep the seed fixed to compare changes. For literal pitches or a specific rhythm, edit `theme.notes` in the score.
- **Form** · Use `form` (two bars per A–D letter, default `AABA`) or `structure`. The latter holds 1–64 objects with `section`, integer `bars` and an optional local `key`. Omit global `bars` or match the sum of 2–64. The next section defaults to the global key. Local keys require automatic harmony. The scale applies to the whole piece.
- **Roles** · `intro` and `outro` thin the theme. `theme` and `verse` introduce it. `variation` develops it, `chorus` lifts the register, `solo` increases activity and `bridge` adds contrast. `reprise` recalls the opening gesture. In the GUI, type `theme:8 bridge:4@G reprise:8` into **Sections and bars**. This shorthand is only for the GUI.
- **Accompaniment** · Keep the seed and melody controls fixed and change only `arrangement`. Choose `adaptive` (default), `sparse`, `full` or `steady`. The last keeps fixed backing with the new melody. For the first three, use optional `energy` from 0 to 1 inside a section to override its backing intensity, e.g. `{"section":"bridge","bars":4,"key":"G","energy":0.35}`. In the GUI use `bridge:4@G!0.35`. Zero retains the melody and harmony.
- **Read the arrangement** · For changing arrangements, inspect `composition.bars` for bar-level decisions and `composition.ensemble` for actual part IDs and sounds. An instrument may sit out the whole song. `answer` plays in written gaps and `sustain` adds a chord layer. Discover parts before exporting stems.
- **Edit a pattern** · Optional `phrases` are ordered cues such as `[[0,"rest"],[4,"root"],[12,"base",0.8]]` on a bass pattern. Start at beat zero relative to the part. Each cue selects a pattern of the same family, the part's base pattern or a rest. The velocity factor defaults to 1 (0.01–2). Chord edits affect these patterns. Lead and answer notes remain explicit. For v0.2 readers use `arrange` in v0.3 to expand cues to notes, or generate with `steady`.
- **Result** · Stdout includes `composition.generator`, `beats_per_bar` and `sections` with one-based `start_bar`. Score beats remain zero-based. In Python, read `Song.compose(brief).info["composition"]`. Save the score and the brief separately.
- **Compatibility** · The default is `"generator":"develop"`. To reproduce a v0.2 brief with the new engine, add `"generator":"classic"` and omit `structure`, `complexity`, `variation` and `arrangement`. Saved v1 scores play directly without recomposing. To compare generation on your machine see [the repeatability checks](verification-v03.md).

## Small reproducible input

```json
{
  "version": 1,
  "title": "Blue Steps",
  "bpm": 120,
  "beats": 8,
  "loop": true,
  "seed": 714,
  "chords": [[0,"Dm7"],[4,"G7"]],
  "parts": [
    {"id":"line","instrument":"synth","patch":"fm_keys",
     "notes":[[0,"F4",1,0.7],[1,"A4",0.5,0.55],[1.5,"C5",1.75,0.82],
              [4,"B4",1.4,0.76],[5.5,"A4",0.5,0.58],[6,"G4",1.5,0.78]]},
    {"id":"low","instrument":"upright","pattern":"walk","octave":2,"gain_db":-4},
    {"id":"time","instrument":"hat","pattern":"eighths","pan":0.31}
  ]
}
```

Expect 192000 frames at the default 48 kHz. Beats are zero-based quarter notes. A row is `[beat, pitch, duration, velocity?, articulation?, expression?]`. Use a note name, MIDI integer 21–108, or `"x"` for drums. Velocity is in (0,1]. Repeat the same beat for a chord. `cycle` repeats a local phrase. `start` and `end` are absolute beat boundaries. A part has exactly one of `notes` or `pattern`. Pitched patterns use the score's chord changes starting at zero. See the [schema](../schema/score.v1.schema.json) for all fields and the [score manual](score.md) for timing.

## A client that edits a generated note

Run at the project root in a new Python process (`python3` on Ubuntu). This example uses a fresh directory for each take and never invokes a shell.

```python
import json
import os
from pathlib import Path
import subprocess
import tempfile

exe = Path("build", "lac.exe" if os.name == "nt" else "lac").resolve()
out = Path("out")
out.mkdir(exist_ok=True)
take = Path(tempfile.mkdtemp(prefix="take-", dir=out))

def call(op, score, *options):
    data = json.dumps(score, allow_nan=False, ensure_ascii=False).encode("utf-8")
    proc = subprocess.run([exe, op, "-", *options], input=data, capture_output=True, timeout=120)
    result = json.loads(proc.stdout)
    if proc.returncode or not result["ok"]:
        raise ValueError(result["error"])
    return result

source = json.loads(Path("examples/sketch.json").read_bytes())
call("validate", source)
expanded = call("arrange", source)["score"]
keys = next(p for p in expanded["parts"] if p["id"] == "keys")
keys["notes"][2][3] = 0.42
(take / "score.json").write_text(json.dumps(expanded, indent=2), encoding="utf-8")
result = call("render", expanded, "-o", take / "mix.wav", "--stems", take / "parts")
call("midi", expanded, "-o", take / "notes.mid")
print(result["file"], result["frames"], result["metrics"]["peak"])
```

`arrange` resolves patterns, timing, velocity, transposition, patch defaults and per-part overrides. The result retains synthesis seeds and automation. Its `score` member alone is valid input. Editing the chord list of a source score regenerates the accompaniment. Editing expanded notes keeps previous accompaniment decisions fixed.

## From a request to a timed cue

For a 15-second dance loop, use [this brief](../tools/club-brief.json). With `call` defined as above, the full round trip is short.

```python
brief = json.loads(Path("tools/club-brief.json").read_bytes())
score = call("compose", brief)["score"]
timed = call("fit", score, "--frames", "360", "--fps", "24")
assert timed["frames"] == timed["target_samples"] == 720000
call("validate", timed["score"])
call("render", timed["score"], "-o", take / "loop.wav", "--buffer-mib", "16")
```

- A minimal brief is `{"version":1}`. For explicit control use `style`, `bars`, `key`, `scale`, `seed`, `lead` and optional `progression` (one symbol per bar). `form` uses letters A–D, two bars each. The `motif` is a list of signed scale steps from the tonic. Anchors can resolve to chord tones. A scored note preserves an exact pitch.
- Pass the single sound ID as `lead`. When editing a part directly, merge the `part` returned by `sounds`. Remove a stale `patch` when switching away from `synth`, and use `"x"` for drum notes. `catalog.instruments` includes the editable synthesizer as a generic instrument. It is not a separate preset.
- Try `[0,"D4",2,0.8,"normal","scoop"]`. Field 6 replaces the entire inherited `part.expression`. Use `"plain"` to clear it. For curves, positions range from 0 to 1 over the played gate. Read `catalog.expression` and the instrument's `expression` keys before adding breath or phones. `arrange` makes these overrides explicit.
- Send `inserts` as a list of up to six effect objects. `catalog.inserts[type].controls` maps each knob to `[min,max,default]`. For example, `[{"type":"highpass","hz":90},{"type":"compressor","mix":0.5}]` runs in that order.
- After MIDI import check `midi.skipped_notes`, `forced_offs`, `resampled_bends` and `clipped_points` in the nested `midi` object. Keep the original MIDI. Tempo changes are flattened to elapsed time. Programs select approximations. `--bends` uses extra channels for overlapping pitches. If `midi_limit` occurs, reduce overlaps or export plain notes.
- `--buffer-mib` optionally keeps the measured stereo samples for one render. The limit applies to the audio buffer, not the entire process. `buffered_bytes` is zero for regular two-pass rendering or when the requested mix and stems exceed the budget. Memory use is `frames * 16 * output_count` bytes for the optional buffer. It never persists between commands.
- `duration` means the target cannot be reached within 30–300 BPM or the length limit. Change `bars` or `tail` and try again. A frame count in the result always refers to audio unless named `video_frames`.

## Errors and reproducibility

| Exit | Meaning | Recovery |
|---|---|---|
| 2 | Invalid command or flags | Read `help` |
| 3 | JSON, musical or output-format constraint | Fix `error.path` or `error.byte`, then validate again |
| 4 | I/O failure | Choose an accessible new target and check its parent |
| 5 | Internal processing failure | Preserve the input and report the failure |

For example, setting `bpm` to 0 yields `{"ok":false,"error":{"code":"range","path":"/bpm","message":"Expected value in 30..300"}}` plus engine metadata. Empty pointer means the document root. Syntax offsets count bytes from zero. Unknown keys and duplicate JSON keys are errors. The schema describes structure. The CLI also validates time spans, generated pitches, voice count, meter-independent chord positions and loop boundaries.

`metrics.peak` and `metrics.rms` are amplitudes relative to digital full scale before 24-bit quantization. `boundary_step` is the largest absolute channel difference from the last sample to the first. Use it alongside `max_step` and listening. `elapsed_ms` measures the command inside the process, excluding launch and final JSON serialization. Timings and RAM vary.
With an identical executable, score, CPU environment and seed, output audio should be byte-identical across runs and worker counts. Compiler, platform or DSP revisions can change samples. Stable part IDs isolate the random streams. Global normalization can change all stems when the mix changes. MIDI approximates the notes and does not carry the engine's exact timbre, tuning or automation.

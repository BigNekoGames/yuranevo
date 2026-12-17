# Agent guide · engine 0.7.1 · score v1

## Use the prebuilt CLI for music

Yuranevo runs locally and exchanges UTF-8 JSON. Codex, Claude Code, Antigravity and other agents can use it from a shell. The engine needs no agent SDK, account, model, network connection or background service.

1. **Reuse a trusted local copy.** Respect a requested version or executable path. In a release folder, run the appropriate version check below. If the engine is compatible, continue with [a typical job](#typical-job) offline. The `build/` directory already contains the executable.
2. **If missing**, use the requested release or [the latest GitHub Release](https://github.com/BigNekoGames/yuranevo/releases/latest) when downloads are allowed. Under **Assets**, select `Yuranevo-<tag>-Windows-x64.zip` or `Yuranevo-<tag>-Linux-x64.tar.gz` for the environment that will run the CLI. The tag includes the leading `v`. A Git clone, **Download ZIP** and GitHub's **Source code** archives lack the executable.
3. **Verify before extracting.** Use `Get-FileHash` or `sha256sum` to compare the archive's SHA-256 with the entry for its exact filename in the same release's `SHA256SUMS.txt`. Extract the complete package into a fresh directory. Open the folder containing `START_HERE.txt`, run the version check and inspect the JSON fields `ok` and `engine`.
4. **If no compatible package is available**, report the OS, architecture and blocker. Ask for a trusted local copy. Stop on a checksum mismatch. Do not install a compiler or start a source build as a fallback. Reserve [source builds](build.md) for explicit requests and engine development.

| Environment | Version check |
|---|---|
| Windows x64 · PowerShell | `.\build\lac.exe --version` |
| Linux x64 · including x64 Ubuntu on WSL | `./build/lac --version` |

In the examples, replace `lac` with the selected executable path. For Python 3.10+ see the [Song and Engine API](python.en.md). To use an existing engine from a separate Python project, set `YURANEVO_ENGINE` to its full path. See also the [Linux checks and memory measurements](linux.md).

## Choose the musical approach

Use `performance: "expressive"` for repeated strikes, joined bow and wind lines or shared instrument resonance. Try [Stone Steps](touch.json) and [compare modes](expressive.md#english). Keep the same score and seed during a comparison. Preserve the selected mode when revising approved material.

See [world instruments](world.md#play-and-edit) for the new scales, tuning, drone backing and ornament controls. Audition the same score with `performance` set to `acoustic` and `live`. Check the instrument's supported expression keys before assigning a gesture.

Query `lac styles` for the [style index](styles.md), methods, rhythms and available drum lanes. See [methods and performance](methods.en.md) for the [editable example](crossing.json). Select the form, chord movement, motif and rests before changing seed or temperature. For revisions, preserve a saved score and record the engine version, resolved brief and seed. Use each style as a starting point and check historical details separately.

To preserve approved passages, start from a saved score. Use [revise, diagnose and search](revision.en.md) with one-based inclusive bar ranges. Inspect `revision`, compare attacks outside the selection and preview both boundaries. Keep prior source files for rollback.

## Rights and publication

A successful `validate` or `render` confirms a technical result. `compare` checks the two scores you supply. It cannot search published music or clear rights. When handing off a track, identify any external inputs and permissions that remain unverified. Do not describe a track as cleared for commercial use based on an engine result. See the [disclaimer and support policy](../DISCLAIMER.md#english).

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
| `lac candidates BRIEF [--count 4] [--vary all] [-o batch.json]` | Editable alternatives and pairwise measurements |
| `lac compare LEFT RIGHT` or `lac compare -` | Symbolic similarity between two scores. For stdin send `{"left":scoreA,"right":scoreB}` |
| `lac fit SCORE --seconds 15 [-o timed.json]` | Adjusts only BPM, including the existing tail in the target |
| `lac fit SCORE --frames 360 --fps 30000/1001` | Matches video duration to the closest audio sample |
| `lac import INPUT.mid [-o song.json]` | Score plus `midi` counters for notes and conversions |
| `lac gesture scoop` | Editable expression in `expression` |
| `lac tuning just D` | Twelve offsets in `tuning_cents`, indexed from C |
| `lac patch choir` | Fully expanded patch in `patch` |
| `lac validate SCORE` | Summary including rendered length and maximum concurrent voices |
| `lac revise REQUEST [-o edited.json]` | One-based bar range, new score and revision summary. See [request example](revise.json) |
| `lac diagnose SCORE` | Bar and part IDs for repeated bars, large leaps and register overlaps |
| `lac search REQUEST` | Transposition-aware phrase matches in a supplied array of scores |
| `lac arrange SCORE` | Summary plus a playable expanded object in `score` |
| `lac arrange SCORE -o notes.json` | Writes the bare score to a new file, returns a summary |
| `lac render SCORE -o mix.wav [--stems NEW_DIR] [--jobs 1..8] [--buffer-mib 1..64]` | Stereo PCM24 mix, optional stems and level measurements |
| `lac midi SCORE -o notes.mid [--bends]` | Type 1 MIDI with 960 ticks per quarter, optional per-note pitch |

`SCORE` and `BRIEF` are paths or `-` for UTF-8 JSON on stdin. `import` accepts a path or binary MIDI on stdin. With `compose`, `revise`, `fit`, `import` or `arrange`, omit `-o` to get the result in `score`. With `-o` the file is a bare score and stdout contains a summary. Supply output paths as separate arguments. The parent directory must exist. Existing files and existing stem directories are rejected. The score itself cannot specify paths. A command emits one JSON object on stdout. Exit status 0 indicates success.

## Write a piece

Choose the level of control before generating audio.

- **Plain demo** · Keep the generated score intact. Give the listener the brief and engine version. For a fair style comparison keep length and other constraints consistent.
- **Co-writing** · Write a short motif, place the high point and decide which instruments answer the lead. Use `compose` for a first draft or `candidates` for alternatives. Keep an original and edit a copy.
- **Exact composition** · Write a v1 score directly for a supplied tune, precise hits or sync points. Use explicit notes for authored lines and patterns for the parts that should follow chord changes. A seed cannot preserve an exact melody through a reharmonization.

For a request such as “an uneasy rock verse that opens into a chorus”, first decide what changes. For example, write a low repeated note with a leap and a rest, bring the bass onto guitar accents, then start the chorus on a longer high note. Try [this brief](contrast.json). It has an eight-bar verse, four bars of contrast, an eight-bar chorus and a short return. Play it once with the supplied settings, then audition changes to the rhythm alone.

```sh
./build/lac candidates docs/contrast.json --count 4 --vary rhythm -o ideas.json
```

Read `candidates[i].score` in the file and save that object as a score. Each entry also contains a replayable `brief`, a one-based `index` and a `composition` report. `pairs` uses those same one-based indices. The default is four takes, allowed range 2–12. Without `-o` the full bundle goes to stdout. With `-o` stdout retains the comparisons and file path. See [Python](python.en.md) for extraction and playback.

Before choosing a take, play the opening, the transition and the last bars. Can you still recognize the hook on its return? Does the bass answer or double the lead on purpose? If the brief repeats two chords, decide whether the repetition supports the song. Check `composition.bars`, `composition.ensemble` and `composition.progression_repeats`. Replace the weakest phrase in `parts` (find `id == "theme"`, then edit `notes`), or revise the brief for a broader change. Validate and listen again. Keep manual edits in the score because recomposing from the brief discards them.

For a collection, vary actual musical decisions across pieces. A new seed alone can leave the same meter, tempo, harmonic language and instrumentation. Compare the shortlist against saved scores, including other batches. If two takes share their hook, change the intervals or where the line breathes. When the groove repeats, change the accents, bass pattern or meter. If a requested theme must recur, high melodic similarity may be exactly right.

### Independent seeds and form

`seed` accepts an unsigned 32-bit integer (default 1) or `"random"`. It drives the form, automatic ending and any missing members of `seeds`. Each override uses the same range, including 0. Read the resolved values in `composition.seeds`. `--vary all` increments the main seed and respects explicit overrides. A named domain increments only that domain from its effective value. Values wrap to 0 after 4294967295. A fixed input can make two takes identical. Random streams are separate, while musical choices still interact.

| Control | What changes | How to constrain it |
|---|---|---|
| `seeds.melody` | Contour, interval choices and melodic variation | Write a `motif` or specify exact notes in the score |
| `seeds.harmony` | Chord routes, colors and passing chords | Omit `progression` to vary harmony. Strong notes may move with the chords |
| `seeds.rhythm` | Pickups, gaps, note placement and drum figures | Changing the number of notes can change the contour |
| `seeds.arrangement` | Trio and accompaniment figures | Pin `ensemble` to 0, 1 or 2. An explicit `lead` wins. Read `composition.band` for the index |

The default `ending` is `auto`. Try `resolve` for a tonic return, `plagal` for IV–I, `hold` for a sustained note, `stop` for two short hits or `open` for a dominant ending. Explicit chords take priority. A short last section can limit the cadence. Loops accept only `auto` and report `loop`. For a controlled comparison across main seeds, also specify `form` or `structure` and an ending when applicable.

### Temperature and random seeds

Use [this jazz brief](temperature.json) as a starting point. In a brief, `"seed":"random"` draws an unsigned 32-bit seed once per invocation. Read `composition.seed` or `score.seed`, then replace `"random"` with that number in the saved brief. A batch reports its starting `seed` and contains numeric seeds in each candidate brief. Score files and individual seed overrides always use integers. An omitted seed is still 1 in the CLI and Python. The GUI chooses a number for a new song and retains it for preview, save and editing.

A numeric seed makes composition deterministic for a given engine and brief, even at `temperature: 1`. The seed determines the sequence of draws. Temperature changes the relative weights of the choices. Two temperatures can still select the same notes.

`temperature` ranges from 0 to 1, default 0.4. Lower values favor conventional choices. Higher values increase the odds of wider leaps, displaced accents, passing chords and alternative accompaniment. The existing voice-leading, register, strong-beat and ending rules still apply. Zero keeps the seed for basic material and ties. It can yield different music for different seeds. The engine uses finite musical choices with relative weights, without a language model. Higher temperature does not guarantee more notes, higher quality or more difference.

`temperatures` can override `melody`, `harmony`, `rhythm` and `arrangement`. The remaining domains inherit `temperature`. Inspect `composition.temperatures` for the effective values. Use `variation` to control how much a returning phrase changes, `complexity` to shape chord vocabulary and `humanize_ms` in the **score** for performance timing. Fixed notes, progressions or ensembles take precedence over generation choices. The legacy generators do not accept temperature fields.

```sh
./build/lac candidates docs/temperature.json --count 4 --vary temperature -o temperatures.json
```

This command generates four takes with one resolved seed, at 0, 0.333, 0.667 and 1. The sweep replaces the main temperature, preserves individual overrides and samples both endpoints evenly to three decimals. Overrides on every domain can make all takes identical. Compare the results within the saved batch. Starting this command again with a random seed will create a new batch.

### Checking a comparison in v0.4.1

Read the top-level `warnings` array even when `ok` is true. The requested candidates and pairs stay in order. `unique_scores` counts distinct score objects, including the seed and note velocities. Each entry in `duplicate_groups` lists the one-based take numbers sharing an identical score. For example, `[[2, 4]]` means takes 2 and 4 match. Similarity measures selected features and can reach 1 even for different scores.

| Warning code | What to do |
|---|---|
| `temperature_overridden` | All four individual temperatures override the global value. Omit one such as `temperatures.rhythm` to let it follow the sweep. A single `compose` also warns when the global value is explicitly supplied alongside all four overrides. |
| `duplicate_scores` | Check the groups before rendering. A fixed chord progression can prevent a harmony-only change. When all four temperatures are pinned, the sweep gives the more specific warning above once. |
| `same_notation` | Across the batch only score seeds or note velocities differ. Listen for performance changes. To explore a new phrase, change its motif or rhythm. |

**Avoid accidental repeats.** For a new track write a new hook and choose its rhythm, harmonic arc, instrumentation and ending before generating. Changing only `seed` or `temperature` can reproduce the same tune. Check the hook, chorus and ending against earlier scores and listen, even if overall similarity is low. When two songs sound alike, rewrite the shared material. See [the agent checklist](../AGENTS.md#avoid-accidental-repeats).

### Read similarity

`compare` compiles both scores before measuring. Values run from 0 to 1, higher for more overlap. The main line is the part named `theme`, falling back to the first pitched part. The weighted mean `overall` combines signed melodic intervals in groups of 1–3 (35), lead timing and gates (20), chord changes relative to the first root with quality and inversion (15), drum hits (12), the part named `bass` relative to its first note (10), sounds and synth patches (5), and the ratio of slower to faster BPM (3). A single lead note uses its pitch class. Time is quantized to 12 ticks per beat. Other than tempo, each measure uses twice the shared fragment count divided by the two totals, counting repetitions.

Features missing from both scores are `null` and have zero weight. Missing from one side gives zero similarity for that feature. Chords come from `chords`, without inferring harmony from notes. Transpositions can score 1. Mix, detailed articulation, effects and human perception can differ at the same score. There is no universal pass threshold. See [measurements](verification-v04.md).

## Developing a melody over a longer form

With the **v0.4.0 engine**, check `lac styles` for `generators` and `sections`. The older v0.2 executable does not accept the new brief fields. Start with [After Hours](after-hours.json), a 56-bar jazz example. Run `lac compose docs/after-hours.json -o take.json` from the extracted folder, then validate and render the score. In the editor, open the same brief and choose **Compose** to inspect it.

- **Harmony** · Omit `progression` for automatic changes. A list such as `["Dm7","G7"]` intentionally cycles every two bars, one chord per bar. Check `composition.progression_repeats` on stdout. With automatic harmony, `complexity` (0–1, default 0.52) adjusts chord colour, inversions and passing dominants. A bar can contain two chords. Use the beat offsets in `score.chords`.
- **Melody** · A short `motif` uses scale degrees relative to 0. Strong notes follow chords. `variation` (0–1, default 0.65) governs changes in contour, rhythm and rests. At zero, chords, section roles and the ending can still alter the line. Keep the seed fixed to compare changes. For literal pitches or a specific rhythm, edit `theme.notes` in the score.
- **Form** · Use `form` (two bars per A–D letter, automatic layout when omitted) or `structure`. The latter holds 1–64 objects with `section`, integer `bars` and an optional local `key`. Omit global `bars` or match the sum of 2–64. The next section defaults to the global key. Local keys require automatic harmony. The scale applies to the whole piece.
- **Roles** · `intro` and `outro` thin the theme. `theme` and `verse` introduce it. `variation` develops it, `chorus` lifts the register, `solo` increases activity and `bridge` adds contrast. `reprise` recalls the opening gesture. In the GUI, type `theme:8 bridge:4@G reprise:8` into **Sections and bars**. This shorthand is only for the GUI.
- **Accompaniment** · Keep the seed and melody controls fixed and change only `arrangement`. Choose `adaptive` (default), `sparse`, `full` or `steady`. The last keeps fixed backing with the new melody. For the first three, use optional `energy` from 0 to 1 inside a section to override its backing intensity, e.g. `{"section":"bridge","bars":4,"key":"G","energy":0.35}`. In the GUI use `bridge:4@G!0.35`. Zero retains the melody and harmony.
- **Read the arrangement** · For changing arrangements, inspect `composition.bars` for bar-level decisions and `composition.ensemble` for actual part IDs and sounds. An instrument may sit out the whole song. `answer` plays in written gaps and `sustain` adds a chord layer. Discover parts before exporting stems.
- **Edit a pattern** · Optional `phrases` are ordered cues such as `[[0,"rest"],[4,"root"],[12,"base",0.8]]` on a bass pattern. Start at beat zero relative to the part. Each cue selects a pattern of the same family, the part's base pattern or a rest. The velocity factor defaults to 1 (0.01–2). Chord edits affect these patterns. Lead and answer notes remain explicit. For older readers use `arrange` in the current engine to expand new patterns to notes.
- **Result** · Stdout includes `composition.generator`, `beats_per_bar` and `sections` with one-based `start_bar`. Score beats remain zero-based. In Python, read `Song.compose(brief).info["composition"]`. Save the score and the brief separately.
- **Compatibility** · `develop` selects the current generator. When replaying a v0.3 brief, set `generator` to `develop03`. For v0.2, use `classic` and omit `structure`, `complexity`, `variation` and `arrangement`. Both older modes exclude `seeds`, `ensemble`, `ending`, `temperature` and `temperatures`. Existing v1 scores can be played directly.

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

Run in the extracted folder in a new Python process (`python3` on Ubuntu). This example uses a fresh directory for each take and never invokes a shell.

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

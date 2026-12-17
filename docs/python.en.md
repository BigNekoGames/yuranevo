# Yuranevo for Python

[日本語](python.md) · **English**

Build a score in Python and let the local Yuranevo engine synthesize the audio. The wrapper uses the Python 3.10+ standard library. It needs no account, network or background service.

For v0.5.0 see [revising a passage](revision.en.md) for `song.revise()`, `song.diagnose()` and `song.search()`. Each revision returns a new song and leaves the source untouched.

## First track

1. Reuse a local package or get the Windows x64 or Linux x64 package from [GitHub Releases](https://github.com/BigNekoGames/yuranevo/releases/latest). Follow the [quick start](../README.en.md#quick-start-recommended) and open the folder containing `START_HERE.txt`. The release includes both the engine and Python wrapper. No build or pip install is needed.
2. Run `python python_demo.py` there. On Ubuntu use `python3` instead of `python` throughout this guide. Each run saves a new take of *Pavilion at Dusk*, a seven-part piece for shakuhachi, koto and a small jazz ensemble, in `out/pavilion-…/`. Listen to the WAV, open the JSON in the editor, or import the MIDI into a DAW.
3. To write your own music, save this as `my_song.py` in the same folder and run `python my_song.py`. Create parent directories first. Choose new filenames and a fresh stem directory for every take.

```python
from yuranevo import Song

song = Song(bpm=106, title="Night Bus", seed=12)
song.add("fm_keys", chords=["Dm7", "G7", "Cmaj7", "Am7"], pattern="comp")
song.add("upright", pattern="walk")
song.add("violin", id="lead", melody=["A4", None, "C5", "E5"], step=0.5, cycle=2)
song.add("drums", pattern="jazz")
song.part("lead")["inserts"] = [{"type": "highpass", "hz": 120}]

print(song.validate()["seconds"])
song.save("night.json")
song.midi("night.mid")
mix = song.render("night.wav", stems="night-parts", jobs=2)
print(mix["frames"], mix["metrics"]["peak"])
```

## Edit a phrase

- `chords` sets the shared progression. Each chord lasts four beats by default. Use `chord_beats=2` to change twice as often. The default chord pattern is `hold`. Other parts can follow the same progression with a pattern such as `walk`.
- Each `melody` entry takes one beat by default. Use `None` for a rest, `step` for the duration of one entry and `cycle` to repeat a phrase. The example repeats the violin line every two beats.
- For finer control use `song.add("koto", notes=[[0, "D4", 0.75, 0.8], [1, "A4", 1]])`. Rows specify onset in beats from zero, pitch, duration and optional velocity, articulation and expression.
- If you omit `beats`, the progression, phrases, notes and explicit part ends determine the length. A pattern alone defaults to four beats. To fix the length use `Song(beats=32)`. The default tail is 1.5 seconds. Set `loop=True` for a loop.
- Pass any sound ID directly, including synth presets. For a custom `patch`, choose `"synth"`. The `jazz`, `rock` and `club` drum kits each expand to three editable parts. Jazz applies swing to the percussion. You can also use individual drums, e.g. `song.add("kick", pattern="four")`.
- `song.add()` returns the same song. The sound ID becomes the default part ID, with suffixes such as `piano_2` for repeats. Give repeated kits distinct IDs. Edit a live part with `song.part("lead")` or take an independent snapshot with `song.to_dict()`. When extending a score manually, update the snapshot's `beats` and revalidate with `Song.from_dict(score)`.

## Compose, fit to video and edit

```python
from yuranevo import Song

cue = Song.compose(style="silk", bars=4, key="D", seed=19)
timed = cue.fit(seconds=10)
timed.render("cue.wav")

notes = timed.arrange()
notes.save("expanded.json")
```

For sections, try `cue = Song.compose(style="bossa", seed=17, arrangement="full", variation=0.7, structure=[{"section":"theme","bars":8},{"section":"reprise","bars":4}])`. Read `cue.info["composition"]["sections"]` for the plan. See [brief controls](agent-guide.md).

`Song.compose(brief)` also accepts a dictionary. Both `fit` and `arrange` preserve the original and return new songs. For video, use a frame count and rate, e.g. `cue.fit(frames=300, fps="30000/1001")`. Once expanded, the notes can be edited independently of the chord progression.

| Operation | Result |
|---|---|
| `Song.load("night.json")` / `Song.from_dict(score)` | Validated song |
| `Song.from_midi("night.mid")` | Imported song with conversion counters under `song.info["midi"]` |
| `song.validate()` | Dictionary with duration, audio frames, simultaneous voices and more |
| `song.save(path)` | Path to a newly created, validated JSON score |
| `song.render(path, stems=..., jobs=..., buffer_mib=...)` | Write a 24-bit stereo WAV and optional stems. Return mix measurements |
| `song.midi(path, bends=True)` | Write a MIDI file and return a summary. Use WAV to preserve the exact timbre |

## Compare four arrangements

With v0.4.0, generate four takes and save the first two as scores and audio. Set `vary` to `all`, `melody`, `harmony`, `rhythm`, `arrangement` or `temperature`. Take indices start at 1. Keep each selected `brief` for recomposition. See [how to read similarity](agent-guide.md#read-similarity).

```python
from yuranevo import Engine, Song

engine = Engine()
batch = engine.candidates({"style": "rock", "seed": 37}, count=4, vary="arrangement")
a, b = batch["candidates"][:2]
print(engine.compare(a["score"], b["score"]))
for take in (a, b):
    piece = Song.from_dict(take["score"], engine=engine)
    piece.validate()
    name = "take-" + str(take["index"])
    piece.save(name + ".json")
    piece.render(name + ".wav")
```

Use `batch = engine.candidates({"style": "jazz", "seed": "random"}, vary="temperature")` for one random seed across the sweep. Save `batch["seed"]` for replay. For one song try `Song.compose(style="jazz", seed=284719, temperature=0.4, temperatures={"melody": 0.8})`. For distinct songs write different hooks and forms, then check for overlap. Changing seed and temperature alone can repeat a tune.

In v0.4.1 check `batch["warnings"]` and `batch["unique_scores"]` before rendering. If `batch["duplicate_groups"]` is `[[1, 2, 3, 4]]`, all four scores match. Setting every individual temperature prevents the global sweep from changing the score. For a single composition read `song.info["warnings"]`. See [comparison warnings](agent-guide.md#checking-a-comparison-in-v041).

## Agent access

```python
from yuranevo import Engine, Song, YuranevoError

engine = Engine(timeout=180)
print([s["id"] for s in engine.sounds("flute")])
try:
    Song(bpm=0, engine=engine).add("piano", melody=["C4"]).validate()
except YuranevoError as error:
    print(error.code, error.path, error.exit_code)  # range /bpm 3
```

Engine errors retain the complete reply in `error.result`. Conflicting builder inputs raise `ValueError`. Missing executables raise `FileNotFoundError`. Timeouts raise `subprocess.TimeoutExpired`. Reach the entire CLI with `engine.call("styles")` or `engine.call("validate", data=score)`. Each call starts a local child process. The engine instance caches only the mapping from sound IDs to part fields.

## Support and disclaimer

Yuranevo comes without warranty or individual support. Before publishing or monetizing a track, check the rights to your inputs and outputs, including music composed by an AI agent. Neither `validate()` nor `render()` checks originality or clears third-party rights. To the fullest extent permitted by law, the developers disclaim liability for claims and damages arising from infringement of third-party rights by outputs.

## Use from another project

No installation is required in the extracted folder. To import the wrapper elsewhere, optionally run `python -m pip install .`. This installs only the wrapper. Point it at the executable from a trusted release. The wrapper uses this order of precedence.

1. Pass `Song(engine=Engine(executable=path))` to select an executable explicitly.
2. Set the `YURANEVO_ENGINE` environment variable from the extracted folder. In PowerShell use `$env:YURANEVO_ENGINE = (Resolve-Path .\build\lac.exe).Path`. On Linux use `export YURANEVO_ENGINE="$PWD/build/lac"`.
3. Otherwise the wrapper looks for `build/lac.exe` or `build/lac` adjacent to the `yuranevo/` package directory.

For offline installation with setuptools 77+ and wheel already available, use `python -m pip install --no-index --no-build-isolation .`. There are no third-party runtime dependencies.

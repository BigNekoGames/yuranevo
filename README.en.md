# Yuranevo · Local Agent Composer

[日本語](README.md)　|　**English**

**CPU-only composition and synthesis. The CLI used about 5–11 MiB of peak RAM across 15 example tracks in v0.2.0.**

Yuranevo is a lightweight, offline music engine for AI agents. Give it a JSON brief or score to compose and arrange music with 352 sounds, then export 24-bit stereo WAV, stems or MIDI. The engine needs no GPU, external model or network connection.

You can also compose in the browser-based GUI. Drag notes to edit a melody or switch instruments to hear how each one sounds.

**Musicians and AI agents** can reuse a compatible local executable or get a prebuilt package from [GitHub Releases](https://github.com/BigNekoGames/yuranevo/releases/latest). No clone or build is needed.

**v0.7.1** adds touch response to all 352 sounds. Set `"performance": "expressive"` at the top level of a score or brief. Hear piano and string resonance in [Stone Steps](docs/touch.json) and the synths and vowels in [Night Wire](docs/nightwire.json). [Expressive](docs/expressive.md#english) · [Instruments, scales and gestures](docs/world.md) · [128 styles](docs/styles.md) · [8 writing methods](docs/methods.en.md)

In v0.2.0, across three renders per track, peak RAM ranged from **4.96 to 10.00 MiB on Linux** and **4.96 to 10.79 MiB on Windows**. These measurements cover the CLI process only. They exclude the agent, Python and browser. Usage varies with the score and settings. [Measurement details by track](docs/linux.md)

[Agent guide](docs/agent-guide.md) · [Python](docs/python.en.md) · [Brief schema](schema/brief.v1.schema.json) · [Score schema](schema/score.v1.schema.json) · [352 sounds](docs/sounds.md) · [MIT License](LICENSE) · [Disclaimer](DISCLAIMER.md#english)

## Quick start (recommended)

The **[v0.7.1 release](https://github.com/BigNekoGames/yuranevo/releases/tag/v0.7.1)** includes the CLI. It runs without Python. Choose the package for the environment where the engine will run.

- **Windows x64** — [Yuranevo-v0.7.1-Windows-x64.zip](https://github.com/BigNekoGames/yuranevo/releases/download/v0.7.1/Yuranevo-v0.7.1-Windows-x64.zip)
- **Linux x64** (tested on Ubuntu 24.04 under WSL2) — [Yuranevo-v0.7.1-Linux-x64.tar.gz](https://github.com/BigNekoGames/yuranevo/releases/download/v0.7.1/Yuranevo-v0.7.1-Linux-x64.tar.gz)

Match the archive’s SHA-256 against [SHA256SUMS.txt](https://github.com/BigNekoGames/yuranevo/releases/download/v0.7.1/SHA256SUMS.txt) from the same release before extracting into a fresh folder. On Windows, right-click and choose **Extract All**. On Linux, run `tar -xzf Yuranevo-v0.7.1-Linux-x64.tar.gz`.

**Missing executable?** A Git clone, **Code → Download ZIP** and GitHub’s **Source code** archives omit the executable. Extract the package above separately. If a download is blocked or verification fails, agents should report the issue and stop. Do not compile or install build tools as a fallback.

## Compose your first track with an agent

Open the extracted folder containing `START_HERE.txt` in Codex, Claude Code, Antigravity or another shell-capable agent. The `build` folder already contains the executable.

> Compose a track from `tools/sand-brief.json` with Yuranevo. Check the local executable with `--version`. If missing, use the package from https://github.com/BigNekoGames/yuranevo/releases/latest for this OS. If unavailable, report the issue. Do not build from source. Save the score as `first.json`, validate it, then render `first.wav` if validation succeeds. Keep the original files and use fresh names if either output already exists.

To do this yourself, run the three commands for your OS in the same folder.

### Windows x64 (PowerShell)

```powershell
.\build\lac.exe compose tools\sand-brief.json -o first.json
.\build\lac.exe validate first.json
.\build\lac.exe render first.json -o first.wav
```

### Linux x64

```sh
./build/lac compose tools/sand-brief.json -o first.json
./build/lac validate first.json
./build/lac render first.json -o first.wav
```

The [brief](tools/sand-brief.json) produces a 7/8 score. Validate `first.json` before rendering `first.wav`. Read the JSON result after each command. If `ok` is `false`, fix the field identified in `error` and validate again. Choose fresh output names for each take.

For later Windows examples on Linux, use `./build/lac` in place of `.\build\lac.exe`, `/` for path separators and `python3` in place of `python`.

## Compose with Python

Run this example with Python 3.10 or newer in the folder containing `build` and `yuranevo`. No extra packages are required.

```python
from yuranevo import Song

song = Song(bpm=120)
song.add("piano", chords=["C", "Am", "F", "G"])
song.add("violin", melody=["C5", "E5", "G5"])
song.add("drums", pattern="jazz")
song.render("music.wav")
```

Each chord lasts four beats. The violin plays three opening notes and the jazz kit adds separate kick, brush and ride parts. Use a fresh filename for each render.

See the [Python guide](docs/python.en.md). The [demo](python_demo.py) saves each take in a new folder. Run `py -3 python_demo.py` on Windows or `python3 python_demo.py` on Linux.

**Yuranevo v0.5.0** lets you rewrite part of a verse while keeping the chorus. See the [revision guide](docs/revision.en.md) to harmonize a melody, diagnose repetition, search earlier scores and change tempo or meter. Choose **Revise** in the editor to preview the original and the new take before applying.

**Yuranevo v0.4.1** warns when all four individual temperatures override the global setting. To explore rhythm alone, leave only the rhythm temperature blank. If takes share an identical score, the comparison identifies them by number.

**Yuranevo v0.4.0** lets you audition four takes in the GUI or generate 2–12 with the CLI or Python. Set individual seeds and temperatures for melody, harmony, rhythm and arrangement. Use [this brief](docs/temperature.json) to compare temperatures with one seed. To avoid repeating a song, write a new hook and structure before varying seeds or temperature. Try [a rock brief](docs/contrast.json) or [56 bars of jazz](docs/after-hours.json). See the [agent guide](docs/agent-guide.md) and [300-score comparison](docs/verification-v04.md). Use `"generator":"develop03"` for v0.3 briefs or `"generator":"classic"` for v0.2.

## Listen and edit

[![Play all 28 tracks on YouTube](media/showcase.jpg)](https://www.youtube.com/watch?v=QHj8LoihV1E)

**[Play all 28 tracks on YouTube](https://www.youtube.com/watch?v=QHj8LoihV1E)**

Select a time to start at that track. The video includes 11 pieces, 15 studies and two edits. Examples under ten seconds play twice.

**[Download the single-file player · all 26 tracks · 23 MB](https://github.com/BigNekoGames/yuranevo/raw/refs/heads/main/Listen.html)**

Open the saved `Listen.html` in a browser. Search, skip, or let it play through offline. No extraction, build or per-song downloads. For the entire bilingual guide with the videos, choose **Code → Download ZIP**, extract the folder and open `README.html`. GitHub's file viewer shows HTML source.

[Build the 28-chapter listening video](tools/showcase/README.md)

Start with Lime on Ice for steel pan, or compare the two arrangements of The Orchard Beyond the Storm. MP3 files are listening copies. Render the score to make a 24-bit WAV.

| YouTube | Play MP3 | Arrangement | MP3 duration | Edit |
|---|---|---|---|---|
| [00:00](https://www.youtube.com/watch?v=QHj8LoihV1E&t=0s) | [Lime on Ice](media/audio/lime.mp3) | Calypso | 1:19 | [JSON](media/scores/lime.json) |
| [01:20](https://www.youtube.com/watch?v=QHj8LoihV1E&t=80s) | [月下の回廊](media/audio/corridor.mp3) | Court music inspired | 1:47 | [JSON](media/scores/corridor.json) |
| [03:08](https://www.youtube.com/watch?v=QHj8LoihV1E&t=188s) | [Dead Rail Signal](media/audio/rock.mp3) | Rock | 1:29 | [JSON](media/scores/rock.json) |
| [04:38](https://www.youtube.com/watch?v=QHj8LoihV1E&t=278s) | [Corner Table](media/audio/jazz.mp3) | Jazz blues | 1:32 | [JSON](media/scores/jazz.json) |
| [06:11](https://www.youtube.com/watch?v=QHj8LoihV1E&t=371s) | [The Orchard Beyond the Storm](media/audio/strings.mp3) | Strings | 1:38 | [JSON](media/scores/strings.json) |
| [07:50](https://www.youtube.com/watch?v=QHj8LoihV1E&t=470s) | [The Orchard Beyond the Storm](media/audio/orchard.mp3) | Mixed ensemble | 1:34 | [JSON](media/scores/orchard.json) |
| [09:25](https://www.youtube.com/watch?v=QHj8LoihV1E&t=565s) | [The Last Swallow - Andante in D minor](media/audio/swallow.mp3) | Chamber music | 1:29 | [JSON](media/scores/swallow.json) |
| [10:55](https://www.youtube.com/watch?v=QHj8LoihV1E&t=655s) | [Veranda Azul](media/audio/veranda.mp3) | Bossa nova | 1:25 | [JSON](media/scores/veranda.json) |
| [12:21](https://www.youtube.com/watch?v=QHj8LoihV1E&t=741s) | [Driftwood Radio](media/audio/dub.mp3) | Dub | 1:19 | [JSON](media/scores/dub.json) |
| [13:41](https://www.youtube.com/watch?v=QHj8LoihV1E&t=821s) | [Lagoon Lullaby](media/audio/lagoon.mp3) | Acoustic 6/8 | 1:21 | [JSON](media/scores/lagoon.json) |
| [15:03](https://www.youtube.com/watch?v=QHj8LoihV1E&t=903s) | [Neon Atoll](media/audio/neon.mp3) | Tropical house | 1:26 | [JSON](media/scores/neon.json) |

### Engine examples and edits

| YouTube | Play MP3 | Type | MP3 duration | Edit |
|---|---|---|---|---|
| [16:30](https://www.youtube.com/watch?v=QHj8LoihV1E&t=990s) | [Wind on the Terraces](media/audio/terraces.mp3) | Example | 0:17 | [JSON](examples/terraces.json) |
| [16:48](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1008s) | [The Vowel Post](media/audio/syllables.mp3) | Example | 0:16 | [JSON](examples/syllables.json) |
| [17:05](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1025s) | [Circuit Bloom](media/audio/circuit.mp3) | Example | 0:08 | [JSON](examples/circuit.json) |
| [17:22](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1042s) | [The Gilt Dial](media/audio/gilt.mp3) | Example | 0:14 | [JSON](examples/gilt.json) |
| [17:37](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1057s) | [One More Train](media/audio/last_train.mp3) | Example | 0:13 | [JSON](examples/last_train.json) |
| [17:51](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1071s) | [Reed Study A](media/audio/reed_plain.mp3) | Example | 0:09 | [JSON](examples/reed_plain.json) |
| [18:10](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1090s) | [Reed Study B](media/audio/reed_shape.mp3) | Example | 0:09 | [JSON](examples/reed_shape.json) |
| [18:29](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1109s) | [Lantern on Six](media/audio/lantern.mp3) | Example | 0:22 | [JSON](examples/lantern.json) |
| [18:52](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1132s) | [Courtyard, 4 PM](media/audio/courtyard.mp3) | Example | 0:24 | [JSON](examples/courtyard.json) |
| [19:17](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1157s) | [Switchback Avenue](media/audio/switchback.mp3) | Example | 0:19 | [JSON](examples/switchback.json) |
| [19:38](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1178s) | [Rain in the Eaves](media/audio/rain.mp3) | Example | 0:26 | [JSON](examples/rain.json) |
| [20:05](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1205s) | [Five Vowels, One Sky](media/audio/vowels.mp3) | Example | 0:21 | [JSON](examples/vowels.json) |
| [20:28](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1228s) | [Paper Carousel](media/audio/paper.mp3) | Example | 0:21 | [JSON](examples/paper.json) |
| [20:50](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1250s) | [Pocket Relay](media/audio/relay.mp3) | Example | 0:08 | [JSON](examples/relay.json) |
| [21:06](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1266s) | [Four steps](media/audio/sketch.mp3) | Example | 0:06 | [JSON](examples/sketch.json) |
| [21:19](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1279s) | [Four steps](media/audio/studio-edit.mp3) | Steel pan | 0:06 | [JSON](media/scores/studio-edit.json) |
| [21:32](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1292s) | [Four steps](media/audio/layers.mp3) | Four parts | 0:06 | [JSON](media/scores/layers.json) |

## Read and edit the JSON

A [brief](tools/sand-brief.json) gives `compose` a style, key, bar count and motif. A [score](examples/sketch.json) specifies tempo, parts and timing for `validate` and `render`. Save both as UTF-8.

[Listen to Four steps](media/audio/sketch.mp3) · [Open the score](examples/sketch.json)

```json
{
  "version": 1,
  "title": "Four steps",
  "bpm": 112,
  "beats": 8,
  "seed": 32,
  "chords": [
    [0,"Fmaj7"], [4,"Cadd9"]
  ],
  "parts": [
    {
      "id": "tune",
      "instrument": "vibes",
      "notes": [
        [0,"A4",1,0.74], [1,"C5",0.5,0.68], [1.5,"E5",1.5,0.83], [3.5,"D5",0.5,0.63],
        [4,"G4",1.4,0.71], [5.5,"E4",0.5,0.55], [6,"C5",2,0.8]
      ]
    },
    {"id":"keys","instrument":"felt","pattern":"arp","octave":3,"pan":-0.3,"gain_db":-5},
    {"id":"low","instrument":"upright","pattern":"root","gain_db":-3}
  ]
}
```

- `version` selects the format. Eight `beats` at 112 `bpm` last about 4.29 seconds plus the tail. Keep `seed` fixed for controlled comparisons.
- `chords` gives zero-based beat positions. Fmaj7 starts at beat 0 and Cadd9 replaces it four beats later.
- Each entry in `parts` has a unique `id` and an `instrument`. Here `tune` plays the melody, `keys` arpeggiates the chords and `low` plays their roots. Change `pan` for stereo position and `gain_db` for level.
- Each note is [start beat, pitch, duration in beats, velocity, articulation, expression]. Only the first three entries are required. `[1.5,"E5",1.5,0.83]` starts 1.5 beats in and lasts 1.5 beats. Velocity is greater than 0 and at most 1. Use `"x"` for drum pitch.
- Run `arrange` to turn a `pattern` into editable notes. Preserve the source score to regenerate accompaniment after changing chords.

**Try it**  Save the JSON as `take.json`. Replace `"vibes"` with `"steel_pan"`, then change `"E5"` to `"F5"` to raise the third note a semitone. Use fresh output names each time.

```powershell
.\build\lac.exe validate examples\sketch.json
.\build\lac.exe render examples\sketch.json -o before.wav
.\build\lac.exe validate take.json
.\build\lac.exe render take.json -o after.wav
```

## Find sounds, revise and export

```powershell
.\build\lac.exe sounds 竹
.\build\lac.exe audition shakuhachi -o flute.wav
.\build\lac.exe validate examples\terraces.json
.\build\lac.exe fit examples\terraces.json --frames 360 --fps 30000/1001 -o timed.json
.\build\lac.exe arrange timed.json -o notes.json
.\build\lac.exe render notes.json -o mix.wav --stems parts
.\build\lac.exe midi notes.json --bends -o play.mid
.\build\lac.exe import play.mid -o imported.json
```


Pass `-` for stdin. Each command prints one JSON result. Check `ok` and use the path and message in `error` to repair invalid input. For short cues, `--buffer-mib 16` can avoid a second synthesis pass. Longer cues fall back to two passes.

## More listening rooms

```powershell
python -B tools/listen.py out/quick --featured
python -B tools/listen.py out/styles --styles
python -B tools/listen.py out/listening
```


Open the generated index.html. The three commands build a selection of seven tracks and 15 sounds (~45 MB), a comparison across 128 styles, and the full 15 examples and 352 sounds.

## Edit a score in the optional GUI

The editor needs Python 3.10 or newer and a web browser. On **Windows**, double-click `Yuranevo.cmd` and select **English** in the header. On **Linux**, run `./Yuranevo.sh --lang en` in the prebuilt package or `python3 -B studio/studio.py --lang en` in a source build. If WSL does not open a browser, add `--no-browser` and open the printed `http://127.0.0.1` URL in a browser on the same PC. Yuranevo serves only on loopback while open. Choose **Compose** to compose, **Open** to open a score, **Instrument** to change an instrument, and Space to play or stop. Drag a note to change its pitch or start time, or drag its right edge to resize it. **Save** saves JSON. **Export** exports audio or MIDI.

[![Yuranevo · Automation](media/demo-en.gif)](media/studio-en.mp4)

**[Watch the English walkthrough with sound](media/studio-en.mp4)** · [Source score](examples/sketch.json) · [Final score](media/scores/layers.json)

Solo the keys, bring in the bass, then change the lead to steel pan and drag E5 to F5. Duplicate the part and use bamboo flute for the new layer. Compare the dry flute with chorus and reverb, draw its left-to-right pan in Automation and hear the four parts together. The last step saves JSON and exports a 24-bit WAV.

Compare [original](media/audio/sketch.mp3) → [steel pan](media/audio/studio-edit.mp3) → [four layers](media/audio/layers.mp3). The [short edit](media/scores/studio-edit.json) matches the JSON exercise above.

## Scope and documentation

160 pitched instruments, 128 editable synth patches and 64 percussion sounds are synthesized locally. The rule-based composer offers 128 styles, 8 writing methods, 25 scales and 33 accompaniment patterns. People or agents interpret natural language. Output includes stereo 24-bit PCM WAV, stems and Standard MIDI Files. Automatic lyric pronunciation, external plug-ins and low-latency live performance are outside this version.

Read the [English agent guide and runnable client](docs/agent-guide.md). Further references in Japanese cover [Yuranevo](docs/studio.md), [composition and timing](docs/compose.md), [score fields](docs/score.md), [sound design](docs/synth.md), [expression](docs/expression.md), [engine internals](docs/engine.md), [verification](docs/verification-v02.md), [comparison](docs/comparison.md) and [provenance](docs/provenance.md).

## Build from source

Use the [developer instructions](docs/build.md) for engine development or an explicit request to build from source.

To run the tests, use `python -B -m unittest discover -s tests -v` on Windows or `python3 -B -m unittest discover -s tests -v` on Linux.

## License

You can use, modify and redistribute Yuranevo under the [MIT License](LICENSE), including for commercial purposes. Keep the copyright and permission notices in all copies or substantial portions of the software. You can do this by including the LICENSE file when you redistribute it.

**Music you render from your own scores** requires no Yuranevo credit, even in commercial games or videos. If you use third-party scores, MIDI files or other material, check the terms for those inputs.

Copyright (c) 2026 Big Neko Games

## Support and disclaimer

Yuranevo comes without warranty or individual support. Before publishing or monetizing a track, check the rights to your inputs and outputs, including music composed by an AI agent.

To the fullest extent permitted by law, the developers disclaim liability for claims and damages arising from infringement of third-party rights by outputs. [Read the full disclaimer and support policy](DISCLAIMER.md#english).

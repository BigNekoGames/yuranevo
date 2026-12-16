# Revise a passage · v0.5.0

[日本語](revision.md) · **English**

The [example request](revise.json) replaces the melody and bass in bars 3–4, keeping the chorus from bar 5 and all the percussion. The input nests a complete score under `score`. Run each command from the project root using a fresh destination. On Windows use `.\build\lac.exe` and `py -3`.

```sh
python3 -B tools/revise_demo.py out/listen05
./build/lac diagnose out/listen05/01-train-original.json
./build/lac revise docs/revise.json -o edited.json
./build/lac render edited.json -o edited.wav
```

- **01 → 02** · Listen at 3.81–7.62 seconds for the change in the vibraphone and bass.
- **03 → 04** · Compare two harmonizations of [the same guitar melody](harmonize.json).
- **05** · [Reed Lanterns](mixed-meter.json) combines changes in meter with a slowing final phrase.

In the GUI open a score from the output folder, choose **Revise**, click a bar and Shift-click the other end. Select only the parts to replace. Choose **Create take** and preview **A Original** and **B Revised**. Close to discard or **Apply** to keep the new take. Undo restores the previous score. The CLI request files wrap a score. Open the inner score or a generated JSON score in the editor.

## Working from Python

```python
from yuranevo import Song

song = Song.compose(style="jazz", bars=8, seed=284719)
print(song.diagnose()["findings"])
take = song.revise("regenerate", parts=["bass"], bars=[3, 4],
                   lock=["theme"], density=0.9, seed=19)
print(take.info["revision"])
assert song.part("theme") == take.part("theme")
answer = take.revise("imitate", source="theme", source_bars=[1, 2],
                     bars=[5, 6], target="answerLine", instrument="clarinet")
print(answer.search([song], source="answerLine", bars=[5, 6], limit=3))
answer.render("answer.wav")
```

## Protocol

Use `lac revise REQUEST [-o score.json]`, `lac diagnose SCORE` and `lac search REQUEST`. A dash reads UTF-8 JSON on stdin. The Python `Engine` methods return the full replies. `Song.revise` returns a separate song. Keep the original source and each request for replay.

Every revision has a `score`, an `action`, optional `bars` (one-based, inclusive, whole piece by default) and optional `lock` (part IDs). An attack at the start belongs to the edit. An attack at the end belongs to the next bar. A sustained note from before the selection remains intact. The response includes `revision.changed_parts`, `revision.beats` and `revision.seconds`. With `-o` the new file contains only the score. Otherwise the reply includes `score`.

Edited tracks may expand into explicit notes with swing and humanization baked in. When harmony changes, locked patterns are frozen as notes and listed in `revision.frozen_parts`. Musical isolation applies to notes. Reverb, normalization and voice randomness can affect samples outside the selection.

| Action | Meaning |
|---|---|
| `regenerate` | Choose `parts` or leave all unlocked parts eligible. `density` is 0–1. The edit `seed` defaults to the original seed plus one modulo 2³². Without chords, each pitched part uses a major triad on its first note. Supply chords first for harmonic control. |
| `invert` | Mirror pitches around the first note. |
| `augment` / `diminish` | Double or halve the onset offsets and lengths. Allow enough destination bars. |
| `imitate` | Copy into another voice, one octave down by default. Choose a later destination for an echo. |
| `counter` | Add a lower chord-tone response following the original rhythm. |
| `reprise` | Bring the motif back in a new passage. |
| `harmonize` / `reharmonize` | Choose a chord path from a written melody or favor alternatives to existing chords. |

For a motif choose `source` (defaults to `theme` or the first pitched part), `source_bars` (defaults to the edited range) and `target` (destination ID). By default imitation and counterpoint use their own tracks. Other transforms replace the source range in the original part. Set `instrument` when adding a new part, default `clarinet`. Unsupported gestures appear in `omitted_gestures`. Except for counterpoint, `semitones` shifts the phrase by up to 48 semitones either way. Excess notes are clipped. Any unused space in the destination becomes a rest.

For harmony set `source`, `key` (default C), `mode` (`major` or `minor`) and `color` (`plain` or `jazz`). The engine chooses one chord per bar, weighing note duration, downbeats, transitions and cadences. It updates pitched patterns and parts named `chords` or `bass`, adding felt piano when no chord part exists. Start with the full melody. Edit individual sections once there is a progression. The engine does not infer key changes or enforce formal counterpoint.

## Listen and check

- `diagnose` returns up to 128 `findings` and the full `total`. Check three or more repeated pitched bars, leaps wider than an octave within two beats, and unisons or semitones overlapping between parts for at least half a beat. Intentional doubling and repetition can be useful.
- `search` takes a query `score`, optional `source` and `bars`, and a `library` array of up to 64 complete scores. Select 3–64 consecutive attacks, preferably a single melodic line. Signed intervals contribute 68% and onset gaps 32%. The default `threshold` is 0.8 and `limit` is 10. Results include a zero-based `library_index`, one-based `bar`, beat and transposition. The input limit is 8 MiB and at most 300,000 windows. No library is indexed in the background. Neither analysis establishes originality.

## Time and meter

In a score, `bpm` sets the initial tempo. With 120 BPM and `"tempo":[[24,120],[32,76]]`, the first 24 quarter notes stay steady, then the period in seconds per quarter increases linearly. Use `[16,140,"step"]` for an instant change at beat 16. Allow at least 1/960 of a beat between points, starting after beat zero. Up to 512 targets are supported at 30–300 BPM. `fit` scales the entire curve while preserving the tail.

`"meter":[[0,7,8],[7,3,4]]` gives two bars of 7/8 then 3/4. Start at zero and change only at bar lines. Use a numerator of 1–32 and denominator of 1, 2, 4, 8 or 16, up to 512 entries. Old scores with no meter default to 4/4. Set the correct grid before editing older waltzes or odd meters. Meter defines bar selection, display and MIDI events. It keeps existing notes and accompaniment patterns at their written positions.

MIDI export approximates ramps with average periods over at most 1/16 of a quarter note. MIDI import preserves elapsed timing at a fixed tempo, so keep JSON for editable curves. Delay spacing follows the initial tempo.

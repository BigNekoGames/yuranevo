# Choosing a writing method and a style · v0.6.0

[日本語](methods.md) · [Style index](styles.md) · [Agent guide](agent-guide.md)

Open [Crossing at Four](crossing.json) in the editor. Listen for the answering instrument in even-numbered bars. In Compose, search by style, instrument ID or accompaniment pattern. For the CLI, replace `lac` with `.\build\lac.exe` on Windows or `./build/lac` on Linux.

```sh
lac styles
lac compose docs/crossing.json -o crossing.score.json
lac validate crossing.score.json
lac render crossing.score.json -o crossing.wav
```

## Develop an idea

Hold the key, motif, tempo, ensemble and progression fixed while comparing methods. For a new piece, choose a different phrase length, rests, form and harmonic destination. Changing only the seed and temperature can still produce similar music.

| method | What to listen for |
|---|---|
| `sectional` | Related phrases within sections and a return to the opening in a reprise |
| `sequence` | A recurring rhythm with a contour moving up or down the scale |
| `call_response` | A `theme` in odd bars and a second player, `response`, in even bars |
| `ostinato` | A short riff of up to four notes with a turn every fourth bar |
| `variations` | Two bars each of the original contour, inversion, retrograde and a slower version |
| `canon` | A lower voice one bar behind, adjusting strong or sustained notes to the harmony |
| `additive` | Gradually filling the style’s attack positions, restarting every eight bars |
| `through` | Fresh material each bar, or rotations of a supplied motif |

Use `method` and `grid` with the default `develop` generator. The original 16 styles default to `sectional` with classic sound. The other 112 use style-specific methods and live resonance. Read `composition.method` and `composition.performance` to see the resolved settings.

## Supply a rhythm

Use the following object as the value of `grid` in a brief.

```json
{"call":[0,3,6,9,12],"answer":[2,5,8,14],"low":[0,7,10],"mid":[4,12],"high":[0,2,4,6,8,10,12,14]}
```

Count sixteenths from zero in each bar. Use 0–15 for 4/4, 0–11 for 3/4 or 6/8, 0–13 for 7/8, and 0–19 for 5/4. Provide one or more nonempty arrays of strictly increasing integers. The melodic lanes `call` and `answer` set the attacks for odd and even bars. The drum lanes `low`, `mid`, `high` match the three entries of `drums` in `lac styles`. An empty string means that lane is unavailable.

The supplied lanes override automatic rhythm before swing and performance timing. A non-looping final bar follows the ending. The editor preserves imported grids within the same style. Change the grid in JSON. Switching styles discards it.

## Listen for differences

- Try twelve bars of `blues` for the turnaround, the alternating three and two clave strokes of `salsa`, short offbeats in `reggae`, compound meter in `jig`, muted notes in `thrash` or rapid repeated attacks in `power_metal`.
- New styles use two harmonic routes in their native scale. Changing the scale selects general harmony. An explicit `progression` always wins. These designs approximate selected musical features. Historical performance, regional tuning and improvisation require further choices.
- Set `"performance":"live"` or `"performance":"classic"` at score level or in editor settings. Render the same score twice. The new resonance applies to dedicated guitar, bass and orchestra voices such as `drive_guitar`, `violin`, `tenor_sax` and `horn`. Piano, the original `brass` and synth patches keep their existing sound. MIDI does not carry the audio processing.
- Scores without a performance field retain the original sound. Use v0.6.0 or later for new accompaniment patterns and the performance field.

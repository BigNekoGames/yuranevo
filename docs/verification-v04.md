# v0.4.0 · 作曲の多様性と互換性 / Composition checks

各スタイル100曲、計300曲。入力は `version: 1` とスタイル、シード1〜100だけです。8小節、主音D、テンポと音階は各スタイルの初期値です。譜面の手直しや候補の選別はしていません。同じ条件で v0.3.0 配布版の楽譜と `develop03` の楽譜が **300件すべて一致** しました。生成時間などのメタデータは対象外です。

Each cell counts distinct sequences across 100 unedited eight-bar scores per style, from v0.3.0 to the v0.4.0 default. The compatibility generator reproduced all 300 original JSON scores. Counts capture differences in notation. A small change can produce a new sequence without sounding like a new song.

| 指標 / Metric | Rock | Jazz | Silk |
|---|---:|---:|---:|
| 冒頭2小節の旋律の音程差 / Opening intervals | 97 → 100 | 96 → 100 | 91 → 100 |
| 冒頭2小節の旋律の発音位置 / Opening rhythm | 92 → 100 | 82 → 99 | 56 → 100 |
| 各小節頭のコード根音列 / Downbeat roots | 50 → 68 | 43 → 63 | 43 → 58 |
| 低い打楽器の発音位置 / Low percussion | 1 → 100 | 1 → 99 | 1 → 97 |
| 中域の打楽器の発音位置 / Mid percussion | 1 → 95 | 1 → 99 | 1 → 95 |
| 高い打楽器の発音位置 / High percussion | 76 → 94 | 37 → 65 | 53 → 92 |
| 伴奏と低音の小節ごとの型 / Backing and bass pattern sequences | 4 → 82 | 4 → 100 | 3 → 93 |
| 主旋律・伴奏・低音の編成 / Trios | 1 → 3 | 1 → 3 | 1 → 3 |
| 区間の並び / Section sequences | 1 → 6 | 1 → 6 | 1 → 6 |
| 終わりの2小節の根音列 / Final two roots | 1 → 5 | 1 → 4 | 1 → 5 |
| 最終小節の旋律の発音位置 / Last-bar lead rhythm | 1 → 6 | 1 → 6 | 1 → 6 |

全8小節の主旋律を音高・位置・長さで比較すると、旧版でも新版でも各100通りでした。そこで冒頭、伴奏、終止を別々に測りました。打楽器は楽譜の `low`、`mid`、`high` です。ロックの `low` はキック、`mid` はスネアです。伴奏型の数は曲全体の並びの数で、単体のパターン数は全24種です。

## 再測定 / Reproduce

Build the engine, then run the following from the repository root.

```sh
python -B tools/measure_diversity.py
python -B tools/check_variations.py
python -B tools/check_variations.py --temperature
python -B -m unittest discover -s tests -v
```

Pass `--baseline PATH` to the measurement script with a v0.3.0 executable to check every compatibility score against that binary. Without it, the script compares both generators in the current binary. To audition the first three seeds, use `candidates` with count 3 and only `version` and `style` set in the brief. Render each returned `score` directly. See [the agent guide](agent-guide.md) and [作曲ガイド](compose.md).

The second script compiles four takes for each of 16 styles and 12 keys, varying length (2–64 bars), density, arrangement and looping. Windows x64 (MSVC) and Ubuntu 24.04 x64 under WSL2 (G++ 13) produced the same SHA-256 for the 768 scores, `15a85317306b48d3f0082bb8c12439769b566b36ac3bd905648b2dbc1da92c4a`. Both also compiled 144 extra 64-bar rock takes at maximum harmony complexity. The digest excludes those extra cases.

With `--temperature`, the same checks sweep the whole range while keeping each seed fixed. Both platforms returned `bb9919e513e347413b11e8e1a7005fcb2c6aec92e36538fb3e97e99d01a4d62d` for the 768 scores and compiled the additional 144 cases. The default 0.4 retained the earlier digest above.

For a listening comparison, use `{"version":1,"style":"jazz","seed":284719,"bars":8,"ensemble":0,"ending":"resolve","temperature":0.4}` and change only the temperature to 0 or 1. Repeat with `rock` and `silk`. All nine stereo 48 kHz PCM24 renders reported zero clipped samples. The same seed, lineup, length and section order within each style isolate the effect of the temperature control.

## v0.4.1 · 温度と再現性 / Temperature and replay

上の標準設定と温度比較の楽譜ハッシュは、Windows x64 と Linux x64 の両方で v0.4.0 と一致しました。Windows で上記のジャズを温度1で3回作曲・出力し、楽譜と16.8秒のWAVが毎回 v0.4.0 の試聴例と一致することを確認しました。

Both builds retained the two v0.4.0 score digests above. On Windows, three runs of the jazz example at temperature 1 matched the earlier score and WAV byte for byte. The tests in `tests/test_candidate_warnings.py` cover full and partial duplicates, performance-only differences and a single note compared with a repeated note.

## 互換性と限界 / Limits

- 比較の対象は楽譜です。聴感上の品質や独自性、第三者の著作物との関係を数値で保証する機能はありません。
- Past scores can be played directly. For previous briefs use `develop03` or `classic` with the older fields. Expand a new score with `arrange` to turn the new backing patterns into explicit notes for older readers.
- Existing synthesis and MIDI limitations still apply. Different builds can render different audio samples from the same score.

# 自動作曲の比較 · Composition checks for v0.3.0

16スタイルすべてで主音 D、32小節、シード1〜10を使いました。その他は初期値です。Windows 版 v0.2.0 の実行ファイルでも同じ指示を実行し、v0.3.0 の `classic` と160曲すべてで楽譜 JSON が一致しました。演奏時間やプロセス情報は比較から除いています。

We tested 32 bars in D for every style with seeds 1–10 and otherwise default settings. We compared the full parsed scores against the Windows v0.2.0 executable. All 160 classic scores matched. These checks measure repetition and reproducibility. Listening is still needed to judge musical quality.

| 指標 / Measure | classic | develop |
|---|---:|---:|
| 曲数 / Songs | 160 | 160 |
| 異なるコード記号列 / Distinct chord symbol sequences | 4 | 131 |
| 最初の8小節が3回同じリズム / Same rhythm in bars 1–8, 9–16 and 17–24 | 160 | 0 |
| 上記で音高も一致 / Same rhythm and pitches in those blocks | 147 | 0 |
| 2小節単位の異なる旋律数の平均 / Mean distinct two-bar phrases out of 16 | 4.21 | 15.89 |
| 1オクターブを超える跳躍の総数 / Total melodic steps larger than an octave | 51 | 0 |

主旋律 `theme` の発音位置を区間の先頭から測り、音の長さと音高を比較します。強弱や奏法の違いは数えません。コード記号は転回形やテンションも区別し、時刻を除いて並べます。構成を測るための条件であり、意図したリフやループ自体を問題としていません。

Rhythm means exact local onset positions and durations in the lead part. Pitch comparisons add MIDI numbers. Velocity and articulation are ignored. Chord sequences include inversions and extensions and ignore timestamps. The script also counts distinct timelines with timestamps. Different chord spellings or colours can share a root progression.

Ubuntu 24.04 under WSL2, seeds 1–100 per style, develop only · 1,600 scores, 1,355 chord symbol sequences, 100 distinct chord timelines per style. No exact triple repetition of the opening eight-bar rhythm in this set. This result covers the tested settings. Short custom chord lists are deliberately repeated.

## 伴奏だけの比較 / Isolating accompaniment

`python -B tools/measure_backing.py` では32小節を Dm と G7 の2コードに固定しました。同一シードで `steady` と `adaptive` を切り替え、160組すべてで主旋律の音符が一致しました。最初の8小節の伴奏リズムが続く2区間でも完全一致した曲は固定伴奏で160曲、自動編成で0曲でした。

For each style with seeds 1–10 we fixed a two-chord vamp and compared the same lead under steady and adaptive backing. We expanded each score without swing or humanization. We counted each backing part's attacks on a sixteenth-note grid, ignoring pitch, velocity, duration and simultaneous voice count. The first three eight-bar blocks matched in 160/160 steady scores and 0/160 adaptive scores. Instrument entrances also affect this measure.

## 再現手順 / Reproduce

Build the engine from this source tree, then run these from the repository root. Use `python3` on Linux. The baseline option is optional and takes a path to your original v0.2.0 executable. The script uses the Python standard library and does not render audio or overwrite scores.

```sh
python -B tools/measure_composition.py
python -B tools/measure_composition.py --baseline /path/to/v0.2.0/build/lac
python -B tools/measure_composition.py --mode develop --seeds 100
```

For listening, start with [the jazz brief](after-hours.json). For a direct A/B test, keep `style`, `bars`, `key`, `seed` and `bpm` fixed and switch only `generator`. For example, use bossa, 24 bars, F, 17 and 126 BPM. Omit `structure`, `complexity` and `variation` for this comparison.

[作曲指示](compose.md) · [Agent guide](agent-guide.md)

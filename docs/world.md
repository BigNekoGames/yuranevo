# 世界の楽器と奏法 · World instruments

## 鳴らしてみる

v0.7.0の開発版では、旋律を弾ける楽器160種、シンセパッチ128種、打楽器64種を使えます。楽器名は合成で目指した響きの目安です。音階や装飾も創作用の近似で、地域や時代ごとの音律・曲の約束事をすべて再現するものではありません。

GUIで [藤の門](wisteria.json) を開きます。龍笛のソロを聴いた後で篳篥のパートを選び、音符の「塩梅風」を「まっすぐ」に変えると、音の入り方と伸ばしている間の揺れ方を比べられます。「設定」の演奏音源は曲全体と単音の試奏に反映されます。

[胡桃の舟](walnut.json) は作曲指示です。GUIの作曲画面で「雅楽風」「律風」「篳篥」「塩梅風」を選ぶか、次のコマンドを実行してください。Windowsでは `./build/lac` を `.\build\lac.exe` に読み替えます。出力先は未使用のファイル名にしてください。

```sh
./build/lac compose docs/walnut.json -o walnut-score.json
./build/lac render walnut-score.json -o walnut.wav
./build/lac render docs/wisteria.json -o wisteria.wav
./build/lac tuning rast D
./build/lac gesture enbai
```

## 音の作り方

- `performance` は楽譜と作曲指示の両方で指定できます。`classic` と `live` は従来設定です。`acoustic` では弓弦・管の高次倍音の立ち上がりや息圧、アコースティック撥弦とピアノの胴鳴りを変えます。シンセや打楽器などには効果がありません。楽譜で省略すれば従来の `classic` を使います。
- 下表の14音色は `acoustic` で音域と強弱に応じて倍音のバランスが変わります。例えば `violin` に `"notes": [[0,67,1.9,0.42],[2,67,1.9,0.88]]` を指定すると、弱く弾いたときのゆっくりした立ち上がりと強い発音を聴き比べられます。4番目の値が強さです。短い音では発音が遅れすぎないように立ち上がりを短縮します。
- `lead_gesture` は主旋律の音ごとの装飾を置き換えます。設定BPMで長さ220ミリ秒以上の音に適用し、短音は装飾を外します。`plain` は全部の装飾を外します。アクセントや音価は残ります。追奏は装飾を引き継ぎ、掛け合いの応答は引き継ぎません。細かく指定する場合は楽譜の各音の6番目を編集します。
- 新しい8音階では `acoustic` を使い、コード進行を省略すると主音と五度を保つ伴奏になります。`drone: false` で通常の和声に戻せます。明示したコード進行と `drone: true` は併用できません。旋律を単純に移調するだけでなく、音域や息継ぎも楽譜で調整してください。
- 微分音の設定は曲全体で固定です。転調時も最初の調律を保ち、音階由来の自動設定では `fixed_tuning` を返します。調律の聴き比べにはWAVを使ってください。

## Play and edit

Open [Wisteria Gate](wisteria.json) as a score. Hear the flute entrance, select the reed part and change an `enbai` note to `straight`. Compare the same passage with **Acoustic** and **Live resonance** in Settings. [Walnut Boat](walnut.json) is a composition brief for the commands above. On Windows replace `./build/lac` with `.\build\lac.exe`. Use new output filenames.

These sounds and scales are creative approximations. Choose a comfortable register, add rests and adjust individual notes for the intended phrase. Listen to WAV for tuning and timbre. MIDI programs approximate the instrument families.

| New scale | Semitone slots | Default tuning relative to the tonic |
|---|---|---|
| `ritsu` | 0 2 5 7 9 | Equal |
| `kumoi` | 0 2 3 7 9 | Equal |
| `bhairav` | 0 1 4 5 7 8 11 | Equal |
| `todi` | 0 1 3 6 7 8 11 | Equal |
| `hamsadhwani` | 0 2 4 7 11 | Equal |
| `rast` | 0 2 4 5 7 9 11 | 350 and 1050 cents for slots 4 and 11 |
| `bayati` | 0 2 3 5 7 8 10 | 150 cents for slot 2 |
| `slendro` | 0 2 5 7 10 | 0, 240, 480, 720 and 960 cents |

- Use `lac styles` for `scale_defaults` and `lac catalog` for compatible expression keys, presets and instrument IDs. New scales default to `performance: "acoustic"` and a tonic/fifth backing unless a progression is given. Set `drone: false` for style harmony. Explicit `drone: true` conflicts with a progression.
- Override automatic tuning with `"temperament":{"system":"equal"}`, another system with an optional root (default C), or a `tuning_cents` array of 12 numbers from −100 to 100 in C–B order. Choose only one tuning field. Named tunings keep A4 at the reference frequency. The table stays fixed through modulation. Check `warnings` for `fixed_tuning`.
- Set `lead_gesture` to a compatible preset. It replaces the generated ornament on notes of at least 220 ms at the written tempo and clears ornaments on shorter notes. Use `plain` to clear all. Articulations remain. A canon copies the ornament, a response drops it. Check `composition.ornamented_notes` and the `short_notes` warning. Omit the field to keep automatic phrasing.
- `acoustic` changes upper partials and pressure on wind and bowed instruments, plus body resonance on acoustic plucks and piano. It has no effect on synth patches or drums. Existing score defaults stay unchanged.
- For the 14 sounds below, `acoustic` blends harmonic profiles across pitch and velocity. Try `"notes": [[0,67,1.9,0.42],[2,67,1.9,0.88]]` on `violin`. The fourth value controls velocity. Listen for a slower attack on the soft note. Short notes use a shorter attack to stay audible.

| 楽器群 / Family | Instrument IDs |
|---|---|
| 弓弦 / Bowed strings | `violin`, `viola`, `cello`, `contrabass`, `strings` |
| 金管 / Brass | `horn`, `trumpet`, `muted_trumpet`, `trombone`, `tuba` |
| 木管 / Woodwinds | `flute`, `oboe`, `clarinet`, `bassoon` |

| Preset | 用途 | Suggested use |
|---|---|---|
| `enbai` | 塩梅風の緩い音程変化 | Slow reed bend with breath |
| `reed_attack` | 息の強い発音 | Firm reed attack |
| `suri` | 下からすり上げる | Slide up from below |
| `meend` | 長く滑らかに上げる | Long upward glide |
| `andolan` | ゆっくり不均等に揺らす | Slow uneven sway |
| `mordent` | 下の音に短く触れる | Short lower neighbour |
| `upper_turn` | 上下の音を経由する | Turn from above |
| `plectrum` | 撥の強調 | Pick accent with a brief pitch rise |

`enbai` と `reed_attack` は管・声専用です。These two presets use breath and require wind or voice. See the [sound index](sounds.md) for all 352 IDs.

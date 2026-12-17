# 奏法と余韻 · Expressive

[English](#english)

## 10秒で聴き比べる

v0.7.1 から、[石段](touch.json) をGUIで開き、「設定」の「演奏音源」を「生楽器の響き」と「奏法と余韻」で切り替えられます。音量を揃え、次の3か所を聴いてください。

- **冒頭**　ピアノのミを同じ強さで8回弾きます。次の打鍵が同じ弦の振動を抑え、低音は響き続けます。
- **約2秒から**　ギターのレを通常、ミュート、アクセント、テヌートで弾きます。弾いた瞬間の硬さと、音を止める速さを比べます。
- **約4秒から**　ヴァイオリンが同じ4音を短く区切ってから、つないで弾きます。直前の音との隙間で弓の立ち上がりが変わります。

### CLI と作曲指示

楽譜または作曲指示の最上位に `"performance": "expressive"` を指定します。Pythonの `Song` でも同じJSONを使えます。以下の2つ目のコマンドは比較用の楽譜を別名で作成します。Windowsでは `./build/lac` を `.\build\lac.exe` に読み替えてください。

```sh
./build/lac validate docs/touch.json
python -c "import json,pathlib; s=json.loads(pathlib.Path('docs/touch.json').read_bytes()); s['performance']='acoustic'; pathlib.Path('baseline.json').open('x', encoding='utf8').write(json.dumps(s))"
./build/lac render baseline.json -o before.wav
./build/lac render docs/touch.json -o after.wav
```

### 何が変わるか

- 同じパート内の同じ音高について、前回からの秒数と交互の打点を追跡します。間が空くと連打の影響は消えます。テンポが変化する場合も実際の経過時間を使います。
- `short` は短い余韻、`accent` は強い立ち上がり、`mute` は早い減衰、`tenuto` は丸い立ち上がりになります。音符は `[0, "D4", 0.95, 0.66, "mute"]` のように書きます。[装飾カーブ](expression.md)と併用できます。
- 鍵盤・撥弦・ベース・弓弦・管・音板・打楽器の217音色に適用します。楽器群や構造に応じた合成で、全音色の奏法を個別に実測したものではありません。パッチ、シンセ、合成声の135音色は従来の音のままです。
- 同じパートの音は3つの共鳴帯を共有します。別パート間の共鳴、ペダル機構、指使い、実際の運弓の判定には対応していません。残響をゼロにしても楽器本体の響きは残ります。
- 同じエンジン、楽譜とシードなら再現できます。楽譜の時刻、音程、強弱記号は書き換えません。MIDIには合成した響きが入らないため、確認にはWAVを使います。以前の3モードと省略時の選択は維持します。

## English

Open [Stone Steps](touch.json) in the editor and switch **Settings → Performance** between **Acoustic** and **Expressive**. Listen for eight piano strikes over sustained bass notes, then four guitar attacks at the same velocity, followed by the same violin figure played separately and connected. The CLI example above makes a separate baseline file and renders both versions.

Set `"performance": "expressive"` at the top of a score or brief. This mode builds on Acoustic. Each part tracks elapsed time between strikes on the same key, including tempo changes. Fast repeats alternate contact and change damping. Bowed and wind voices can join nearby notes. The three resonances of each instrument respond to the sum of its voices before effects. Other parts do not drive them.

Try `short`, `accent`, `mute`, or `tenuto` in the fifth note field. Use the sixth field for [gesture curves](expression.md). The mode covers 217 sounds across keyboards, plucks, basses, bowed strings, winds, mallets and drums. The other 135 synth, patch and vocal sounds are unchanged. These are family-based synthesis models. They do not reconstruct fingering, bow direction, pedals or an individual player's technique.

The written notes and timings remain intact. Use the same engine, score and seed for replay. Compare WAV files to hear the changes. MIDI does not carry the rendered resonance. Older modes and their defaults are unchanged.

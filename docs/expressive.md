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
- 352音色すべてで使えます。音色群ごとの合成モデルで、全音色の奏法を個別に実測したものではありません。
- 鍵盤・撥弦・ベース・弓弦・管・音板・打楽器の217音色では、同じパートの音が3つの共鳴帯を共有します。残響をゼロにしても楽器本体の響きは残ります。別パート間の共鳴、ペダル機構、指使い、実際の運弓の判定には対応していません。
- 同じエンジン、楽譜とシードなら再現できます。楽譜の時刻、音程、強弱記号は書き換えません。MIDIには合成した響きが入らないため、確認にはWAVを使います。以前の3モードと省略時の選択は維持します。

### 電子音と合成声を試す

[夜の電線](nightwire.json) の冒頭でFM鍵盤が同じ音を4回、少しずつ強く弾きます。約2秒からパッドとサブベース、約4秒から合成声が重なります。音量差を小さくして聴き比べてください。

- 128のシンセパッチと自作パッチは、各パッチの設定に応じてフィルター、FMの深さ、パルス幅、ユニゾンの広がりが変化します。ゆっくり立ち上がる音は時間をかけて広がります。設定値は楽譜に書き戻しません。
- 内蔵の `pad`、`lead`、`pulse`、`sub` は、それぞれ音の重なり、出だしの倍音、波形の幅、低音の立ち上がりが変化します。
- `vox_solo` と `vox_air` は息の立ち上がり、`vox_machine` は声の波形が変化します。続けて鳴らすと次の母音への入り方が変わります。発音は `phones` で指定します。歌詞の自動読み上げはありません。

## English

Open [Stone Steps](touch.json) in the editor and switch **Settings → Performance** between **Acoustic** and **Expressive**. Listen for eight piano strikes over sustained bass notes, then four guitar attacks at the same velocity, followed by the same violin figure played separately and connected. The CLI example above makes a separate baseline file and renders both versions.

Set `"performance": "expressive"` at the top of a score or brief. This mode builds on Acoustic. Each part tracks elapsed time between strikes on the same key, including tempo changes. Fast repeats alternate contact and change damping. Bowed and wind voices can join nearby notes. For the 217 keyboard, plucked, bass, bowed, wind, mallet and drum sounds, three body resonances respond to the sum of a part's voices before effects.

Try `short`, `accent`, `mute`, or `tenuto` in the fifth note field. Use the sixth field for [gesture curves](expression.md). All 352 sounds respond to touch through family-based synthesis models. They do not reconstruct fingering, bow direction, pedals or an individual player's technique.

Open [Night Wire](nightwire.json). Listen to four increasingly strong FM key strikes. The pad and sub bass join around two seconds in, followed by the voice around four seconds.

- The 128 factory patches and custom patches respond through their own filter, FM, pulse and unison settings. Slow attacks let the sound spread over time. The engine leaves the underlying patch data intact.
- The built-in `pad`, `lead`, `pulse` and `sub` vary beating, attack harmonics, pulse width and bass attacks respectively.
- Connected vowels share a softer entry. Listen for breath in `vox_solo` and `vox_air` and changes in the pulse shape of `vox_machine`. Use `phones` to specify sounds. There is no automatic lyric pronunciation.

The written notes and timings remain intact. Use the same engine, score and seed for replay. Compare WAV files to hear the changes. MIDI does not carry the rendered resonance. Older modes and their defaults are unchanged.

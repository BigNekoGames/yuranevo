# 指示から作曲する

## 1. 最初の8小節

`compose` は **作曲指示 → 楽譜** の変換です。指示の仕様は [brief.v1.schema.json](../schema/brief.v1.schema.json)、出てくる楽譜は [score.v1.schema.json](../schema/score.v1.schema.json) です。最小の指示は `{"version":1}`。まず次を `idea.json` として保存してください。

```json
{
  "version": 1,
  "style": "silk",
  "key": "D",
  "bars": 8,
  "form": "AABA",
  "motif": [0, 1, 3, 2, 0],
  "seed": 19
}
```

```powershell
.\build\lac.exe styles
.\build\lac.exe compose idea.json -o song.json
.\build\lac.exe validate song.json
.\build\lac.exe render song.json -o song.wav
```

生成された `song.json` の `theme` は主旋律、`chords` は和音、`bass` は低音です。全区間休みのパートは省きます。打楽器を使う編成ではさらに `low`、`mid`、`high` のうち最大3パートが加わります。シードとエンジンの版を固定すれば、同じ指示で同じ楽譜になります。指示ファイルも保存しておくと別の編成を試せます。

[7/8の笛](../tools/sand-brief.json) · [息の多い合成声](../tools/vocal-brief.json) · [15秒の四つ打ちループ](../tools/club-brief.json)

## 2. 変える場所

| キー | 値 | 作用 |
|---|---|---|
| `version` | 1、必須 | 作曲指示の版 |
| `title` | UTF-8、256バイト以内 | 省略時はスタイルの日本語名 |
| `style` | 下表の ID | 編成、小節の長さ、発音の候補、標準テンポ、和声と伴奏を選ぶ。初期値 `chamber` |
| `lead` | 有音程の[音色 ID](sounds.md) | 主旋律を別の音色で演奏する。シンセの場合もパッチ名を直接書く |
| `key` | `D`、`F#`、`Bb` など | 主音。初期値 D |
| `scale` | 下記の ID | 主旋律の材料。省略時はスタイルの音階 |
| `bpm` / `swing` | 30〜300 / 0〜1 | 四分音符単位のテンポと裏拍の遅れ。省略時はスタイルの値 |
| `bars` | 整数2〜64 | 全体の小節数。初期値8 |
| `form` | 大文字 A〜D、1〜32文字 | 1文字は2小節。`AABA` が初期値。指定小節数まで反復または切り詰める |
| `motif` | −12〜12の整数を1〜16個 | 音階内で主音を0とする度数の並び。1は隣、−1は一つ下。未指定ならシードから生成 |
| `progression` | コード名を1〜64個 | 1小節に1個。足りないと先頭から反復。`key` を変えても明示した和音はそのまま |
| `density` | 0〜1、初期値0.64 | 旋律の細かな音を残す確率。0でも各小節の軸になる音は残す |
| `seed` | 整数0〜4294967295 | 音の選択、強弱、発音の細部を再現。初期値1 |
| `loop` | 真偽値、初期値 `false` | オンなら終止形と末尾の余白を省き、ループ処理を有効にする。通常の余韻は1.8秒 |

**v0.3.0**では、同じ文字が再登場すると同じ音型をもとにリズムや着地を変えます。強い拍はコードに合わせるので音階外の音も出ます。旋律を正確に決めたい場合は、楽譜の `theme.notes` を[音符](score.md)で置き換えます。

### 長い曲を組み立てる

[After Hours の作曲指示](after-hours.json) は56小節のジャズです。主題を変奏し、ソロの後で変イ調に移り、主題を元の調で再現します。GUI の「開く」でこのファイルを選び、「自動作曲」を押すと区間と設定を確認できます。コマンドでは次のように書き出せます。

```powershell
.\build\lac.exe compose docs\after-hours.json -o take.json
.\build\lac.exe validate take.json
.\build\lac.exe render take.json -o take.wav
```

まずは短い20小節で試せます。下の例は5音の音型を主題に、9小節目から4小節だけ主音を G に移し、13小節目に元の C に戻ります。

```json
{
  "version": 1, "style": "bossa", "key": "C", "seed": 17,
  "motif": [0, 2, 4, 3, 1], "variation": 0.7, "complexity": 0.55,
  "structure": [
    {"section": "theme", "bars": 8},
    {"section": "bridge", "bars": 4, "key": "G", "energy": 0.35},
    {"section": "reprise", "bars": 8}
  ]
}
```

| 追加キー | 使い方 |
|---|---|
| `generator` | 初期値は `develop`。旧版の指示を再現するときは `classic` を指定し、下の4項目を省く |
| `structure` | `form` といずれか一方。1〜64区間、各1小節以上、合計2〜64小節。全体の `bars` は省くか合計と一致させる |
| `complexity` | 0〜1、初期値0.52。自動和声にテンションや転回形、小節途中の経過和音を取り入れる度合い |
| `variation` | 0〜1、初期値0.65。音型の反転や移動、リズムと休符の変化量。0でも和音、区間の役割、終止で旋律は変わり得る |
| `arrangement` | 初期値 `adaptive` は区間に合わせて編成を変えます。`sparse` は薄め、`full` は厚め、`steady` は従来の固定伴奏です |

**同じ旋律で編成を聴き比べる。** シードとほかの条件を固定して `arrangement` だけ変えます。音数を抑えたい区間は `energy` を0〜1で指定します。指定値は編成の標準値に優先します。0でも主旋律と和音は残ります。`steady` と区間の `energy` は併用できません。

自動編成ではベースや打楽器が段階的に入り、主旋律に隙間があれば `answer` が短く応答します。盛り上がる箇所で `sustain` が和音を重ねる場合があります。標準出力の `composition.bars` で小節ごとの伴奏、`composition.ensemble` で実際に使う楽器を確認できます。コード変更に追従するのはパターンのパートです。主旋律と応答は音符として編集できます。

- **区間**　`intro` は導入、`theme` と `verse` は主題、`variation` はその変奏、`chorus` は高めの音域、`solo` は音を増やし、`bridge` は対照的な音型、`reprise` は主題の回帰、`outro` は音数を減らした結びです。音階は全区間共通です。伴奏のパートは区間に応じて出入りします。
- **コードを自動で展開する場合**　`progression` を省きます。たとえば `["Dm7","G7"]` を指定すると、全曲を通してこの2コードを交互に使います。区間の `key` は自動和声でのみ使え、指定を省いた区間は曲全体の主音に戻ります。
- **結果を読む場合**　標準出力の `composition` に方式、小節あたりの拍数、各区間の開始小節（1始まり）と主音が入ります。指定した進行が短く反復する場合は `progression_repeats` が真です。楽譜の `chords` は0拍目から始まり、1小節に複数の和音が入ることもあります。
- **旧版を使う場合**　旧版 v0.2.0 に新しいキーは渡せません。作成済みの楽譜 v1 はそのまま再生できます。旧方式との比較は[検証記録](verification-v03.md)にあります。

| ID | 拍子 | BPM | 主役 | 主な伴奏 |
|---|---|---:|---|---|
| `chamber` | 4/4 | 94 | バイオリン | チェンバロとガンバ |
| `waltz` | 3/4 | 131 | クラリネット | フェルトピアノとピチカート |
| `silk` | 4/4 | 84 | 尺八 | 箏とリラ |
| `sand` | 7/8 | 108 | ネイ | ウードとガンバ |
| `river` | 4/4 | 112 | バーンスリー | コラとコントラバス |
| `folk` | 4/4 | 104 | ハーモニカ | スチール弦ギターとフレットレスベース |
| `jazz` | 4/4 | 128 | テナーサックス | エレピとウォーキングベース |
| `bossa` | 4/4 | 124 | フルート | ナイロン弦ギターとベース |
| `odd` | 5/4 | 119 | ビブラフォン | リード式エレピとベース |
| `rock` | 4/4 | 137 | 歪んだギター | クリーンギターとピック弾きベース |
| `lofi` | 4/4 | 79 | フェルトピアノ | 帯域を絞ったエレピ |
| `electro` | 4/4 | 116 | 青いネオン | フェイザーを通した和音 |
| `club` | 4/4 | 126 | シンセリード | 刻むパッドとアシッドベース |
| `chip` | 4/4 | 152 | チップフルート | 細かな分散和音 |
| `ambient` | 4/4 | 68 | グラス | 持続する和音、打楽器なし |
| `vocal` | 4/4 | 98 | 合成声 | 鍵盤の分散和音 |

使える音階は `major`、`minor`、`harmonic_minor`、`melodic_minor`、`dorian`、`phrygian`、`lydian`、`mixolydian`、`pentatonic`、`minor_pentatonic`、`blues`、`whole_tone`、`octatonic`、`lantern`、`dusk`、`oasis`。`lac styles` の `scales` に各音の半音差があります。後ろの3つは創作用の名前です。音階で音を選び、[調律](expression.md)で各音の周波数を調整します。

## 3. 映像の長さに合わせる

```powershell
.\build\lac.exe fit song.json --seconds 15 -o timed.json
.\build\lac.exe fit song.json --frames 360 --fps 30000/1001 -o video.json
```

曲の拍数、音符、秒単位の余韻を維持し、BPM だけを合わせます。`--seconds` は0超〜600秒。`--frames` は1〜144000の整数で、`--fps` は1〜240の小数か整数の分数（分子と分母はそれぞれ1〜1000000）です。秒指定とフレーム指定のどちらか一方を選びます。

360フレームを毎秒30000/1001フレームで再生すると12.012秒です。48 kHz では各チャンネル576576サンプルになります。`video_frames` は映像枚数、`frames` と `target_samples` は WAV の片チャンネルあたりのサンプル数です。最も近いサンプルに丸めます。`duration` エラーなら、目標尺に対して拍数が多すぎる場合は小節を減らし、少なすぎる場合は増やします。全体で30〜300 BPM の範囲が必要です。

## 4. MIDI と行き来する

```powershell
.\build\lac.exe midi song.json --bends -o performance.mid
.\build\lac.exe import performance.mid -o return.json
```

- 書き出しは Standard MIDI File 形式1、四分音符960ティック。打楽器はチャンネル10、ほかは最大15チャンネルです。通常は各パートに1つを割り当て、同音の重なりを調整します。`merged_unisons` を確認してください。`program` は0始まりの整数で、外部で使いたい音色を指定できます。
- `--bends` は `a4`、調律、明示したベンドとビブラートを14ビットのピッチベンドへ近似します。動く区間は約6ミリ秒間隔で、変化のある値だけを記録します。対象パートの同時発音は別チャンネルを使い、RPN 0 で±24半音を指定します。受け手の設定も確認してください。`midi_limit` なら和音を減らすか通常出力で試してください。
- 読み込みは形式0・1の PPQ、8 MiB まで。音符、強さ、発音時の音色・パン、サステイン、ピッチベンドとその感度を解釈します。テンポ変化は再生時間を保つように一定テンポの拍位置へ変換します。音色は内蔵バンクへ割り当てます。チャンネル・音色または打楽器キー・パンの組み合わせは最大32です。
- 音域外、長さゼロ、未対応の打楽器は `midi.skipped_notes`、終端補完は `forced_offs`、対応する発音がない終了は `unmatched_offs` に出ます。ベンドは1音32点で滑らかに補間し、±1200セントに収めます。`resampled_bends` と `clipped_points` を確認してください。省略した制御情報は `other_messages` も参考にします。
- 歌詞、バンクの切替、SysEx の内容、パッチ、エフェクト、息、圧力などの表現は引き継げません。SMPTE 時間形式と形式2は対象外です。同じ曲を完全に再現したいときは楽譜とエンジンを保存します。

仕様の参考は [MIDI Association の SMF 資料](https://midi.org/standard-midi-files-specification)、[制御メッセージ表](https://midi.org/midi-1-0-control-change-messages)、[SMF の構造](https://museinfo.sapp.org/doc/formats/midifile/) です。

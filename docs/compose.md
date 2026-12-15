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

生成された `song.json` の `theme` は主旋律、`chords` は和音、`bass` は低音です。打楽器を使う編成ではさらに `low`、`mid`、`high` のうち最大3パートが加わります。シードとエンジンの版を固定すれば、同じ指示で同じ楽譜になります。指示ファイルも保存しておくと別の編成を試せます。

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

同じ文字は同じ2小節の型を使います。たとえば `AABA` の B は指定モチーフを `4 − 度数` で反転します。C、D はそれぞれ2、3度数分だけ上げます。リズムの候補から音を間引き、強い位置で和音の構成音に寄せるので、指定音階外の音も出ます。通常再生では最終小節を着地させます。厳密に旋律を指定する場合は、出力楽譜の `theme.notes` を[音符](score.md)で置き換えます。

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

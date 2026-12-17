# Yuranevo · Local Agent Composer

**日本語**　|　[English](README.en.md)

**CPUだけで作曲・音声合成。v0.2.0 の15曲のテストで、CLIのピークRAMは約5〜11 MiB。**

Yuranevo（ユラネヴォ）は、AIエージェントから使える超軽量のローカル作曲ツールです。作曲指示や楽譜を JSON で渡すと、352音色を使って編曲し、ステレオ24ビット WAV、パート別 WAV、MIDI を書き出せます。エンジンは GPU・外部モデル・ネット接続なしで動きます。

ブラウザーのGUIでも作曲できます。音符をドラッグしてメロディーを編集したり、楽器を切り替えて音色を聴き比べたりできます。

**作曲する方・AIエージェントへ**　手元に使える実行ファイルがあればそのまま使えます。初めてなら [GitHub Releases](https://github.com/BigNekoGames/yuranevo/releases/latest) の配布版を選んでください。クローンもビルドも不要です。

**v0.7.1** では、楽譜や作曲指示の最上位に `"performance": "expressive"` を指定すると、全352音色で連打の間隔や奏法に合わせて響きが変わります。[石段](docs/touch.json) でピアノと弦の余韻を、[夜の電線](docs/nightwire.json) でシンセと合成声の変化を試せます。[奏法と余韻](docs/expressive.md) · [楽器・音階・奏法](docs/world.md) · [128スタイル](docs/styles.md) · [8つの作曲法](docs/methods.md)

v0.2.0 で同梱15曲を各3回レンダリングしたときのピークRAMは **Linux 4.96〜10.00 MiB**、**Windows 4.96〜10.79 MiB**。AIエージェント、Python、ブラウザーを除く CLI 単体の実測例です。曲や設定によって変わります。[測定条件と曲別の結果](docs/linux.md)

[Agent guide](docs/agent-guide.md) · [Python](docs/python.md) · [Brief schema](schema/brief.v1.schema.json) · [Score schema](schema/score.v1.schema.json) · [352 sounds](docs/sounds.md) · [MIT License](LICENSE) · [免責事項](DISCLAIMER.md#日本語)

## すぐに使う

**[v0.7.1 の配布ファイル](https://github.com/BigNekoGames/yuranevo/releases/tag/v0.7.1)** には作曲用の実行ファイルが入っています。CLI だけなら Python も不要です。実行する環境に合うファイルを選びます。

- **Windows x64** — [Yuranevo-v0.7.1-Windows-x64.zip](https://github.com/BigNekoGames/yuranevo/releases/download/v0.7.1/Yuranevo-v0.7.1-Windows-x64.zip)
- **Linux x64**（WSL2 の Ubuntu 24.04 で検証）— [Yuranevo-v0.7.1-Linux-x64.tar.gz](https://github.com/BigNekoGames/yuranevo/releases/download/v0.7.1/Yuranevo-v0.7.1-Linux-x64.tar.gz)

同じリリースの [SHA256SUMS.txt](https://github.com/BigNekoGames/yuranevo/releases/download/v0.7.1/SHA256SUMS.txt) と SHA-256 が一致したら、新しいフォルダーに展開します。Windows では右クリックで **すべて展開**、Linux では `tar -xzf Yuranevo-v0.7.1-Linux-x64.tar.gz` を使います。

**実行ファイルがないとき**　Git クローン、**Code → Download ZIP**、**Source code** には含まれません。上の配布版を別の場所に展開してください。エージェントは入手できない場合や検証に失敗した場合、理由を伝え、ビルドやコンパイラーの導入に進まないでください。

## エージェントで最初の一曲を作る

`START_HERE.txt` があるフォルダーを Codex、Claude Code、Antigravity などで開きます。`build` は実行ファイルの保存先です。

> Yuranevo で `tools/sand-brief.json` から一曲作ってください。手元の実行ファイルを `--version` で確認し、なければ https://github.com/BigNekoGames/yuranevo/releases/latest の配布版を使ってください。入手できなければビルドせずに知らせてください。楽譜を `first.json` に保存し、検証に成功したら `first.wav` に書き出してください。元のファイルは残し、同名のファイルがあれば新しい名前を使ってください。

手動で作曲するには、同じフォルダーでお使いの OS に合う3行を順に実行します。

### Windows x64（PowerShell）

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

[作曲指示](tools/sand-brief.json)から、7/8拍子の楽譜 `first.json` を作り、検証して `first.wav` に書き出します。各コマンドは JSON を返します。`ok` が `false` なら `error` の指す箇所を直して再検証します。別テイクには新しい出力名を付けてください。

以降の Windows 用コマンドを Linux で実行するときは、`.\build\lac.exe` を `./build/lac`、パスの `\` を `/`、`python` を `python3` に置き換えます。

## Pythonで作曲する

`build` と `yuranevo` があるフォルダーで、次の例を Python 3.10 以降で実行します。追加パッケージは不要です。

```python
from yuranevo import Song

song = Song(bpm=120)
song.add("piano", chords=["C", "Am", "F", "G"])
song.add("violin", melody=["C5", "E5", "G5"])
song.add("drums", pattern="jazz")
song.render("music.wav")
```

4拍ごとにコードが変わり、ヴァイオリンが冒頭の3音を弾きます。ジャズのドラムはキック、ブラシ、ライドに分かれます。再実行時は新しい出力名を選んでください。

[Python ガイド](docs/python.md) · [デモ](python_demo.py)は毎回新しいフォルダーに曲を保存します。Windows では `py -3 python_demo.py`、Linux では `python3 python_demo.py` で実行します。

**v0.5.0**では、サビを残してAメロの後半だけ直せます。[部分編集ガイド](docs/revision.md)で、旋律を保った和声付け、反復の診断、過去曲のフレーズ検索、テンポと拍子の変更を試せます。GUIの「部分編集」では変更前と変更後を聴き比べてから適用できます。

**v0.4.1**では、個別の温度を4項目とも固定して共通の温度が効かないときに警告します。リズムだけ試すなら、リズムの温度だけを空欄にしてください。同じ楽譜が複数あれば、候補番号で確認できます。

**v0.4.0**では、同じ指示からGUIで4案、CLI・Pythonで2〜12案を作り、旋律やリズムの類似度を見ながら聴き比べられます。旋律・和声・リズム・編曲に別々のシードと温度を指定できます。[同じシードで温度を比較](docs/temperature.json)する場合は「4案の比較方法」を切り替えます。別の曲を作るときは、シードや温度の変更だけに頼らず、主題や構成から作り分けてください。[ロックの作曲指示](docs/contrast.json)や[56小節のジャズ](docs/after-hours.json)を「自動作曲」で試せます。[作曲ガイド](docs/compose.md) · [300曲の比較](docs/verification-v04.md)。v0.3の指示を再現するときは `"generator":"develop03"`、v0.2には `"generator":"classic"` を使います。

## 試聴と楽譜

[![YouTube で全28本を聴く](media/showcase.jpg)](https://www.youtube.com/watch?v=QHj8LoihV1E)

**[YouTube で全28本を聴く](https://www.youtube.com/watch?v=QHj8LoihV1E)**

表の時刻を押すとその曲から再生します。11曲、15の作例、編集例2本を収録。10秒未満の作例は動画内で2回演奏します。

**[26曲入りプレーヤーをまとめて取得（HTML 1ファイル・約23 MB）](https://github.com/BigNekoGames/yuranevo/raw/refs/heads/main/Listen.html)**

保存した `Listen.html` をブラウザで開くと、そのまま検索・曲送り・連続再生ができます。展開も曲ごとのダウンロードも不要です。録画と日英タブ付きのガイドは **Code → Download ZIP** で取得し、展開後に `README.html` を開いてください。GitHub のファイル表示では HTML のソースが表示されます。

[全28チャプターの試聴動画を生成する](tools/showcase/README.md)

南国風なら Lime on Ice、編成の違いを聴くなら The Orchard Beyond the Storm の弦楽版と管弦版をどうぞ。試聴用は MP3 です。24ビット WAV は楽譜から生成できます。

| YouTube | MP3 を聴く | 編成・スタイル | MP3の長さ | 編集 |
|---|---|---|---|---|
| [00:00](https://www.youtube.com/watch?v=QHj8LoihV1E&t=0s) | [Lime on Ice](media/audio/lime.mp3) | カリプソ | 1:19 | [JSON](media/scores/lime.json) |
| [01:20](https://www.youtube.com/watch?v=QHj8LoihV1E&t=80s) | [月下の回廊](media/audio/corridor.mp3) | 雅楽風 | 1:47 | [JSON](media/scores/corridor.json) |
| [03:08](https://www.youtube.com/watch?v=QHj8LoihV1E&t=188s) | [Dead Rail Signal](media/audio/rock.mp3) | ロック | 1:29 | [JSON](media/scores/rock.json) |
| [04:38](https://www.youtube.com/watch?v=QHj8LoihV1E&t=278s) | [Corner Table](media/audio/jazz.mp3) | ジャズブルース | 1:32 | [JSON](media/scores/jazz.json) |
| [06:11](https://www.youtube.com/watch?v=QHj8LoihV1E&t=371s) | [The Orchard Beyond the Storm](media/audio/strings.mp3) | 弦楽版 | 1:38 | [JSON](media/scores/strings.json) |
| [07:50](https://www.youtube.com/watch?v=QHj8LoihV1E&t=470s) | [The Orchard Beyond the Storm](media/audio/orchard.mp3) | 管弦版 | 1:34 | [JSON](media/scores/orchard.json) |
| [09:25](https://www.youtube.com/watch?v=QHj8LoihV1E&t=565s) | [The Last Swallow - Andante in D minor](media/audio/swallow.mp3) | 室内楽 | 1:29 | [JSON](media/scores/swallow.json) |
| [10:55](https://www.youtube.com/watch?v=QHj8LoihV1E&t=655s) | [Veranda Azul](media/audio/veranda.mp3) | ボサノヴァ | 1:25 | [JSON](media/scores/veranda.json) |
| [12:21](https://www.youtube.com/watch?v=QHj8LoihV1E&t=741s) | [Driftwood Radio](media/audio/dub.mp3) | ダブ | 1:19 | [JSON](media/scores/dub.json) |
| [13:41](https://www.youtube.com/watch?v=QHj8LoihV1E&t=821s) | [Lagoon Lullaby](media/audio/lagoon.mp3) | 島の子守歌 | 1:21 | [JSON](media/scores/lagoon.json) |
| [15:03](https://www.youtube.com/watch?v=QHj8LoihV1E&t=903s) | [Neon Atoll](media/audio/neon.mp3) | トロピカルハウス | 1:26 | [JSON](media/scores/neon.json) |

### エンジンの作例と編集比較

| YouTube | MP3 を聴く | 種別 | MP3の長さ | 編集 |
|---|---|---|---|---|
| [16:30](https://www.youtube.com/watch?v=QHj8LoihV1E&t=990s) | [Wind on the Terraces](media/audio/terraces.mp3) | 作例 | 0:17 | [JSON](examples/terraces.json) |
| [16:48](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1008s) | [The Vowel Post](media/audio/syllables.mp3) | 作例 | 0:16 | [JSON](examples/syllables.json) |
| [17:05](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1025s) | [Circuit Bloom](media/audio/circuit.mp3) | 作例 | 0:08 | [JSON](examples/circuit.json) |
| [17:22](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1042s) | [The Gilt Dial](media/audio/gilt.mp3) | 作例 | 0:14 | [JSON](examples/gilt.json) |
| [17:37](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1057s) | [One More Train](media/audio/last_train.mp3) | 作例 | 0:13 | [JSON](examples/last_train.json) |
| [17:51](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1071s) | [Reed Study A](media/audio/reed_plain.mp3) | 作例 | 0:09 | [JSON](examples/reed_plain.json) |
| [18:10](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1090s) | [Reed Study B](media/audio/reed_shape.mp3) | 作例 | 0:09 | [JSON](examples/reed_shape.json) |
| [18:29](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1109s) | [Lantern on Six](media/audio/lantern.mp3) | 作例 | 0:22 | [JSON](examples/lantern.json) |
| [18:52](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1132s) | [Courtyard, 4 PM](media/audio/courtyard.mp3) | 作例 | 0:24 | [JSON](examples/courtyard.json) |
| [19:17](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1157s) | [Switchback Avenue](media/audio/switchback.mp3) | 作例 | 0:19 | [JSON](examples/switchback.json) |
| [19:38](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1178s) | [Rain in the Eaves](media/audio/rain.mp3) | 作例 | 0:26 | [JSON](examples/rain.json) |
| [20:05](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1205s) | [Five Vowels, One Sky](media/audio/vowels.mp3) | 作例 | 0:21 | [JSON](examples/vowels.json) |
| [20:28](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1228s) | [Paper Carousel](media/audio/paper.mp3) | 作例 | 0:21 | [JSON](examples/paper.json) |
| [20:50](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1250s) | [Pocket Relay](media/audio/relay.mp3) | 作例 | 0:08 | [JSON](examples/relay.json) |
| [21:06](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1266s) | [Four steps](media/audio/sketch.mp3) | 作例 | 0:06 | [JSON](examples/sketch.json) |
| [21:19](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1279s) | [Four steps](media/audio/studio-edit.mp3) | 音色と音高の変更 | 0:06 | [JSON](media/scores/studio-edit.json) |
| [21:32](https://www.youtube.com/watch?v=QHj8LoihV1E&t=1292s) | [Four steps](media/audio/layers.mp3) | 竹笛とエフェクト | 0:06 | [JSON](media/scores/layers.json) |

## JSON 楽譜を読んで音を変える

作曲指示（[brief](tools/sand-brief.json)）は、スタイル、調、小節数、音型などを指定して `compose` に渡します。楽譜（[score](examples/sketch.json)）は、テンポ、パート、各音の位置まで決めて `validate` や `render` に渡します。どちらも UTF-8 で保存します。

[Four steps を聴く](media/audio/sketch.mp3) · [JSON を開く](examples/sketch.json)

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

- `version` は楽譜の形式、`bpm` はテンポ、`beats` は余韻を除く拍数です。112 BPM の8拍は約4.29秒です。`seed` を固定して他の変更を比較できます。
- `chords` の先頭の数字は0から数える開始拍です。最初は Fmaj7、4拍後に Cadd9 に切り替わります。
- `parts` の各パートには固有の `id` と音色名 `instrument` を付けます。`tune` は旋律、`keys` は分散和音、`low` はコードの根音です。`pan` は左右の位置、`gain_db` は音量です。
- `notes` は [開始拍, 音高, 長さ（拍）, 強さ, 奏法, 表現] の配列です。先頭3項目は必須です。`[1.5,"E5",1.5,0.83]` は1.5拍後にミを鳴らし、1.5拍保ちます。強さは0より大きく1以下です。打楽器の音高は `"x"` です。
- 自動伴奏の `pattern` を個別の音符に変えるには `arrange` を使います。コードから伴奏を再生成するときのために原本を残します。

**試してみる**　上の JSON を `take.json` として保存し、最初の `"vibes"` を `"steel_pan"` に変えます。さらに `"E5"` を `"F5"` にすると、3音目だけ半音上がります。次のコマンドで聴き比べます。出力名は毎回新しくしてください。

```powershell
.\build\lac.exe validate examples\sketch.json
.\build\lac.exe render examples\sketch.json -o before.wav
.\build\lac.exe validate take.json
.\build\lac.exe render take.json -o after.wav
```

失敗したら標準出力の JSON の `error` を見て、指摘された場所を修正してください。[音符と値の範囲](docs/score.md) · [エラーと自動化](docs/agent-guide.md)

## 探す、直す、書き出す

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

短い曲の試作では `render` に `--buffer-mib 16` を加えると、最大16 MiBの一時バッファを使って再合成を省けます。指定量に収まらない場合は通常の2回合成で続行します。出力音声は同じです。

`arrange` で自動伴奏を音符に展開すると、ベースの1音だけを直せます。コード進行から伴奏も作り直すなら展開前の楽譜を使います。入力に `-` で標準入力を選べます。各コマンドは標準出力に1件の JSON を返します。出力先は新しいファイルまたは新しいステム用ディレクトリを指定してください。

## 試聴室を作る

```powershell
python -B tools/listen.py out/quick --featured
python -B tools/listen.py out/styles --styles
python -B tools/listen.py out/listening
```

最初のコマンドは新しい7曲と15音色を収めた約45 MBの試聴室を作ります。2つ目は同じ音型を128スタイルで作曲する比較ページです。小節の位置を保ったまま切り替え、作曲指示も取り出せます。3つ目は全15曲と全352音色を収録します。必要なものだけ選べます。生成先の `index.html` を開くと、オフラインで再生、検索、WAV・楽譜の保存、曲の MIDI の取得ができます。この試聴室の生成先は Git の対象外です。

| 楽譜 | 聴きどころ |
|---|---|
| [Wind on the Terraces](examples/terraces.json) | ネイと三味線の掛け合いにコラ、サントゥール、ウドゥとダルブッカ |
| [The Vowel Post](examples/syllables.json) | 子音と母音を指定した合成声の二重唱 |
| [Circuit Bloom](examples/circuit.json) | 波形モーフとリング変調を使った8秒のループ |
| [The Gilt Dial](examples/gilt.json) | 中全音律、チェンバロとガンバの三拍子 |
| [One More Train](examples/last_train.json) | 回転スピーカー風のオルガンと管楽器 |
| [Reed Study A](examples/reed_plain.json) · [B](examples/reed_shape.json) | 同じ10音で息遣いと音程の変化だけを聴き比べる |
| [Lantern on Six](examples/lantern.json) | ビブラフォン、エレピ、ベースとブラシのスウィング |
| [Courtyard, 4 PM](examples/courtyard.json) | 同じ旋律をフルートとギターに移したボサノバ |
| [Switchback Avenue](examples/switchback.json) | 同じ旋律をリード、パッド、分散和音で編曲 |
| [Rain in the Eaves](examples/rain.json) | 撥弦と竹笛、異なる調律、太鼓 |
| [Five Vowels, One Sky](examples/vowels.json) | マクロで母音が移り変わるコーラス |
| [Paper Carousel](examples/paper.json) | 3拍子の鍵盤と弦 |
| [Pocket Relay](examples/relay.json) | 7.5秒で一周する電子音のループ |
| [Four steps](examples/sketch.json) | 手で読める最小限の3パート |

## 目的別ガイド

| やりたいこと | 開くページ |
|---|---|
| スタイル、モチーフ、コード進行から作曲する | [作曲指示と映像尺、MIDI](docs/compose.md) |
| 手でメロディーや伴奏を書く | [楽譜の仕様](docs/score.md) |
| どんな音があるか調べる | [352音色の一覧](docs/sounds.md) |
| しゃくり、息、音節、調律、エフェクトを加える | [演奏表現と音作り](docs/expression.md) |
| 波形や変調経路からシンセを組む | [シンセの使い方](docs/synth.md) |
| 任意のエージェントから動かす | [CLI とエラー処理](docs/agent-guide.md) |
| コードを読む、新しい音源を足す | [処理の流れと実装](docs/engine.md) |
| 実測値、制約、他のツールとの違いを知る | [0.2 の検証](docs/verification-v02.md) · [比較の範囲](docs/comparison.md) |
| 音の由来と依存を確認する | [制作記録と権利の扱い](docs/provenance.md) |

## GUI で楽譜を編集する

Yuranevo（ユラネヴォ）は同じ JSON 楽譜を扱う任意のエディターです。Python 3.10 以降の標準ライブラリとブラウザを使い、起動中だけこの PC のループバックアドレスで動作します。

**Windows** では `Yuranevo.cmd` をダブルクリックします。**Linux** ではビルド済み版なら `./Yuranevo.sh`、ソースからビルドした場合は `python3 -B studio/studio.py` を実行します。WSL で自動的に開かない場合は `--no-browser` を付け、表示された `http://127.0.0.1` から始まる URL を同じ PC のブラウザーで開いてください。

「自動作曲」でスタイルと小節数を選び、曲を作って再生します。メロディーの音色を変えたり、音符をドラッグしたりしてみてください。[Yuranevo の操作](docs/studio.md)に保存までの流れをまとめました。

[![Yuranevo で音の変化を描く](media/demo-ja.gif)](media/studio-ja.mp4)

**[日本語の編集実演を音声付きで見る](media/studio-ja.mp4)** · [変更前の楽譜](examples/sketch.json) · [完成した楽譜](media/scores/layers.json)

鍵盤だけを聴き、ベースを足して伴奏を確認します。主旋律をスティールパンにして E5 を F5 に移し、複製したパートに竹笛を重ねます。竹笛だけでコーラスと残響の前後を聴き比べ、「音の変化」で左右の動きを描きます。最後に全4パートを再生し、JSON と24ビット WAV を保存します。

[原曲](media/audio/sketch.mp3) → [音色と音高の変更](media/audio/studio-edit.mp3) → [全4パート](media/audio/layers.mp3) の順に聴き比べられます。[途中の楽譜](media/scores/studio-edit.json) は上の JSON の練習と同じ内容です。

## できることと制約

固定の有音程楽器160、編集可能なシンセパッチ128、打楽器64を収録しています。音色名は合成で目指した響きの目安です。作曲は128スタイル、8つの作曲法、25音階、33の伴奏パターンを使う規則ベースです。自然言語の解釈は人やエージェントが担当します。出力はステレオ24ビット PCM WAV、パート別 WAV、編集用の Standard MIDI File。歌詞の自動発音、外部プラグインの読み込み、ライブ演奏用の低遅延処理は未対応です。

## ソースからビルドする

エンジンを開発する場合や、ソースからのビルドを明示的に依頼された場合は、[開発者向けの手順](docs/build.md)を参照してください。

```powershell
python -B -m unittest discover -s tests -v
```

Linux では `python3 -B -m unittest discover -s tests -v` を使います。テストは CLI を別プロセスで起動し、出力を読み直します。聴感の評価には試聴室を使ってください。

## ライセンス

Yuranevo は [MIT ライセンス](LICENSE) で利用・改変・再配布できます。商用利用も可能です。ソフトウェアの全部または重要な部分を複製する場合は、著作権表示と許諾文を残してください。再配布時は LICENSE を同梱すると、両方をまとめて記載できます。

**自作の楽譜から書き出した曲**は、ゲームや動画などで商用利用する場合も、Yuranevo のクレジット表記は不要です。第三者の素材やサービスには、それぞれの利用条件が適用されます。

Copyright (c) 2026 Big Neko Games

## サポートと免責事項

Yuranevo は無保証で提供し、個別サポートは行いません。AI エージェントが作った曲も、公開や商用利用の前に、利用者ご自身で入力素材や出力物の権利を確認してください。

適用法令で認められる最大限の範囲で、開発者等は出力物による第三者の権利侵害に関する請求や損害について責任を負いません。 [免責事項とサポート方針の全文](DISCLAIMER.md#日本語)

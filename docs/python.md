# Python で Yuranevo を使う

**日本語** · [English](python.en.md)

Python で音符やコードを組み立て、手元の Yuranevo エンジンに音声合成を任せます。Python 3.10 以降の標準ライブラリだけで動きます。通信、アカウント、常駐プロセスは不要です。

v0.5.0では `take = song.revise("regenerate", parts=["bass"], bars=[3, 4], lock=["theme"])` で原曲を残してベースの3〜4小節を作り直せます。`take.diagnose()` で診断し、`take.search([song], source="theme", bars=[1, 2])` で過去曲と比べます。[部分編集ガイド](revision.md)

## 最初の一曲

1. 手元の配布版を使います。初めてなら [GitHub Releases](https://github.com/BigNekoGames/yuranevo/releases/latest) の Windows x64 版または Linux x64 版を [README の手順](../README.md#すぐに使う) で展開し、`START_HERE.txt` があるフォルダーを開きます。Python ラッパーも同梱されているので、ビルドや pip でのインストールは不要です。
2. 同じ場所で `python python_demo.py` を実行します。Ubuntu では、この例以降も `python` の代わりに `python3` を使います。尺八、箏、エレピなど7パートの曲が、毎回新しい `out/pavilion-…/` に保存されます。WAV で聴き、JSON をエディターで開き、MIDI を他の音楽制作ソフトに渡せます。
3. 自分で書く場合は、以下を同じフォルダーの `my_song.py` に保存し、`python my_song.py` で実行します。出力先の親フォルダーを用意し、毎回新しいファイル名とパート別フォルダー名を指定してください。

```python
from yuranevo import Song

song = Song(bpm=106, title="Night Bus", seed=12)
song.add("fm_keys", chords=["Dm7", "G7", "Cmaj7", "Am7"], pattern="comp")
song.add("upright", pattern="walk")
song.add("violin", id="lead", melody=["A4", None, "C5", "E5"], step=0.5, cycle=2)
song.add("drums", pattern="jazz")
song.part("lead")["inserts"] = [{"type": "highpass", "hz": 120}]

print(song.validate()["seconds"])
song.save("night.json")
song.midi("night.mid")
mix = song.render("night.wav", stems="night-parts", jobs=2)
print(mix["frames"], mix["metrics"]["peak"])
```

## フレーズを変える

- `chords` は全パート共通。1コードは既定で4拍です。`chord_beats=2` で半分にできます。省略時の伴奏は `hold` です。別のパートは `pattern="walk"` などで同じ進行を使えます。
- `melody` は1要素1拍。`None` は休符、`step` は1要素の拍数です。繰り返す場合は `cycle` にフレーズ全体の拍数を設定します。上の旋律は2拍ごとに戻ります。
- より細かく指定する場合は `song.add("koto", notes=[[0, "D4", 0.75, 0.8], [1, "A4", 1]])` のように書きます。各行は開始拍、音高、長さ、任意の強さ・奏法・表情の順です。開始は0拍目です。
- `beats` を省くと、コード列、旋律、音符、指定した終了拍などから長さを決めます。パターンだけなら4拍です。`Song(beats=32)` のように指定すれば固定できます。既定の余韻は1.5秒。ループには `loop=True` を使います。
- [音色ID](sounds.md)はシンセも直接指定できます。`"synth"` には独自の `patch` を渡せます。ドラムセットは `jazz`、`rock`、`club`。各セットは3パートに展開され、ジャズでは各打楽器にスウィングを設定します。個別に `song.add("kick", pattern="four")` と書くこともできます。
- `song.add()` は同じ曲を返します。楽器名を省略時のIDに使い、重複時は `piano_2` のように採番します。セットを複数回使う場合は固有の `id` を渡してください。`song.part("lead")` は編集用、`song.to_dict()` は独立したコピーです。音符を直接編集して曲を延ばすときはコピーの `beats` も変更し、`Song.from_dict(score)` で再検証してください。

## 自動作曲、映像合わせ、編集

```python
from yuranevo import Song

cue = Song.compose(style="silk", bars=4, key="D", seed=19)
timed = cue.fit(seconds=10)
timed.render("cue.wav")

notes = timed.arrange()
notes.save("expanded.json")
```

区間指定の例は `cue = Song.compose(style="bossa", seed=17, arrangement="full", variation=0.7, structure=[{"section":"theme","bars":8},{"section":"reprise","bars":4}])` です。`cue.info["composition"]["sections"]` から区間を取得できます。[作曲指示](compose.md)も参照してください。

`Song.compose(brief)` は作曲指示の辞書も受け付けます。`fit` と `arrange` は元の曲を保ったまま別の曲を返します。映像合わせには `cue.fit(frames=300, fps="30000/1001")` のような指定もできます。展開後はコード進行に連動せず、音符ごとに編集できます。

| 操作 | 戻り値 |
|---|---|
| `Song.load("night.json")` / `Song.from_dict(score)` | 検証済みの曲 |
| `Song.from_midi("night.mid")` | MIDI から変換した曲。変換結果は `song.info["midi"]` |
| `song.validate()` | 尺、フレーム数、同時発音数などを持つ辞書 |
| `song.save(path)` | 検証し、新規作成した JSON のパス |
| `song.render(path, stems=..., jobs=..., buffer_mib=...)` | 24ビットステレオ WAV と任意のパート別 WAV を保存し、計測結果を辞書で返す |
| `song.midi(path, bends=True)` | MIDI を保存し、結果を辞書で返す。音色の完全な再現には WAV を使用 |

## 4つの伴奏を比べる

v0.4.0の例です。4案を一括で作り、最初の2案を比べて楽譜と音声を保存します。`vary` は `all`、`melody`、`harmony`、`rhythm`、`arrangement`、`temperature` を選べます。候補番号は1から始まります。再生成するなら各案の `brief` も残してください。[比較値の読み方](compose.md)

```python
from yuranevo import Engine, Song

engine = Engine()
batch = engine.candidates({"style": "rock", "seed": 37}, count=4, vary="arrangement")
a, b = batch["candidates"][:2]
print(engine.compare(a["score"], b["score"]))
for take in (a, b):
    piece = Song.from_dict(take["score"], engine=engine)
    piece.validate()
    name = "take-" + str(take["index"])
    piece.save(name + ".json")
    piece.render(name + ".wav")
```

同じシードで温度だけを変えるには `batch = engine.candidates({"style": "jazz", "seed": "random"}, vary="temperature")` を使います。`batch["seed"]` が実際に使った整数です。単曲なら `Song.compose(style="jazz", seed=284719, temperature=0.4, temperatures={"melody": 0.8})` のように指定できます。別の曲を依頼されたら、シードと温度を変えるだけで済ませず、主題や構成を設計して既存曲との重複を確認します。

v0.4.1では、試聴の前に `batch["warnings"]` と楽譜の種類数 `batch["unique_scores"]` を確認します。`batch["duplicate_groups"]` が `[[1, 2, 3, 4]]` なら4案とも同じ楽譜です。個別温度をすべて指定した場合、共通温度を変えても差は出ません。単曲の警告は `song.info["warnings"]` で読めます。[警告の意味と対処](compose.md#比較結果の読み方v041)も参照してください。

## エージェントからの利用

```python
from yuranevo import Engine, Song, YuranevoError

engine = Engine(timeout=180)
print([s["id"] for s in engine.sounds("flute")])
try:
    Song(bpm=0, engine=engine).add("piano", melody=["C4"]).validate()
except YuranevoError as error:
    print(error.code, error.path, error.exit_code)  # range /bpm 3
```

エンジン側のエラーでは `error.result` に応答全体が入ります。入力の組み立て方が矛盾した場合は `ValueError`、エンジンが見つからない場合は `FileNotFoundError`、時間切れは `subprocess.TimeoutExpired` です。`engine.call("styles")` や `engine.call("validate", data=score)` で CLI の全機能も呼び出せます。呼び出しごとに子プロセスを起動します。音色IDから楽譜の項目への対応だけを Engine ごとに再利用します。

## サポートと免責事項

Yuranevo は無保証で提供し、個別サポートは行いません。AI エージェントが作った曲も、公開や商用利用の前に、利用者ご自身で入力素材や出力物の権利を確認してください。 `validate()` と `render()` は独創性や第三者の権利を侵害しないことを保証しません。適用法令で認められる最大限の範囲で、開発者等は出力物による第三者の権利侵害に関する請求や損害について責任を負いません。

## 別のプロジェクトから呼ぶ

展開先での実行にインストールは不要です。別のプロジェクトで使う場合は、任意で `python -m pip install .` も使えます。pip で入るのはラッパーだけです。実行ファイルには信頼できる配布版のものを指定してください。

1. `Song(engine=Engine(executable=path))` の明示指定を最優先します。
2. 次に環境変数 `YURANEVO_ENGINE` を参照します。配布版のフォルダーで、PowerShell では `$env:YURANEVO_ENGINE = (Resolve-Path .\build\lac.exe).Path`、Linux のシェルでは `export YURANEVO_ENGINE="$PWD/build/lac"` と設定できます。
3. どちらもない場合は `yuranevo/` の隣の `build/lac.exe` または `build/lac` を使います。

オフラインでパッケージをビルドする場合は setuptools 77 以降と wheel を用意し、`python -m pip install --no-index --no-build-isolation .` を使います。実行時の追加パッケージはありません。

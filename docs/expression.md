# 1音の表情とパートの響き

[Reed Study A](../examples/reed_plain.json) と [Reed Study B](../examples/reed_shape.json) を聴き比べてください。どちらもネイの同じ10音です。B だけに音ごとの表現を付けました。まずは長い音の入りと終わりに注目してください。

## 1音をしゃくり上げる

```json
[0, "D4", 2, 0.8, "normal", "scoop"]
```

最後の `"scoop"` が表現です。`lac gesture scoop` を実行すると、どこで音程を持ち上げ、いつ揺らすかを数値で読めます。形を自分で作るときは6番目の要素をオブジェクトにします。

```json
{
  "version": 1, "bpm": 96, "beats": 6,
  "parts": [{
    "id": "solo", "instrument": "ney",
    "expression": "breathy",
    "notes": [
      [0, "D4", 2, 0.8, "normal", {
        "bend": [[0,-110],[0.16,0],[1,0]],
        "pressure": [[0,0.5],[0.4,1.25],[1,0.64]],
        "vibrato": {"cents":21,"hz":5.5,"delay":0.36},
        "breath": [[0,0.7],[0.18,0.12],[1,0.32]]
      }],
      [2, "F4", 1],
      [3, "E4", 1, 0.72, "normal", "plain"],
      [4, "D4", 2, 0.75, "tenuto", "fall"]
    ]
  }]
}
```

パートの `expression` は明示した音符とパターンの両方に使えます。2音目は `breathy` を継承します。3音目の `plain` はこの音だけ標準に戻します。1音目・4音目のように個別指定があると、パートの表現を**丸ごと置き換えます**。楽器自体の揺れや音色は残ります。

### カーブの読み方

`[位置, 値]` の順で1〜32点を置きます。位置は音を出している時間に対する割合です。0が発音開始、1が離鍵。`short` などで発音が短くなると一緒に縮みます。位置が厳密に増えるように並べます。数値は点と点の間を滑らかに移動し、前後では端の値を保ちます。

| 項目 | 値 | 対応する音源 |
|---|---|---|
| `pressure` | 0〜2、通常1。発音後の強弱 | 全音源 |
| `bend` | −1200〜1200セント。100で半音上げる | 有音程楽器とシンセ |
| `vibrato` | オブジェクト。`cents` は0〜100で必須。`hz` は0.1〜12、初期値5.5。開始位置 `delay` は0〜0.95、初期値0.2 | 有音程楽器とシンセ |
| `breath` | 0〜1、息の量 | `wind` と `voice` |
| `phones` | 位置と音素記号。母音や子音の響きをつなぐ | `vox_solo`、`vox_air`、`vox_machine` |

`catalog.instruments[].expression` から使用可能な項目を取得できます。`catalog.expression.presets` は以下の15種と[世界の楽器向けの8種](world.md)を合わせた23種です。

| 使う場面 | 指定名 |
|---|---|
| 音を押し上げる、下から入る、終わりを下げる | `press`、`scoop`、`fall` |
| 揺れを加える、明示した揺れを止める | `shake`、`straight` |
| ふくらませる、細く収める | `swell`、`taper` |
| 息を多くする、細かく震わせる | `breathy`、`flutter` |
| 合成声の音節、母音移動 | `ma`、`sha`、`nei`、`hu`、`so`、`vowels` |

## 子音から母音へ

[The Vowel Post](../examples/syllables.json) では2種類の声が交互に応えます。次の指定は声を伸ばす間に「シ」から「ア」に移ります。`sh` を最初の8%の間保ち、次に `i` へ移るのがポイントです。

```json
[0, "A4", 2, 0.76, "normal", {"phones":[[0,"sh"],[0.08,"sh"],[0.22,"i"],[0.46,"i"],[0.84,"a"]]}]
```

母音は `a e i o u`、子音は `m n s sh f h`。声帯に相当する振動や息を、口の形を模した複数の共鳴帯で加工します。歌詞から発音を自動生成する機能はありません。シンセパッチ `choir` は別の方法で、[マクロで母音を動かします](synth.md)。オルガンの `vox_humana` に音節は指定できません。

## 調律

曲の直下に `"temperament":{"system":"quarter_comma","root":"D"}` と書くと [The Gilt Dial](../examples/gilt.json) と同じ設定になります。`root` の初期値は C。`a4` を基準にするため A の差は0セントです。全パートに共通で、コードが変わっても固定です。

| `system` | しくみ |
|---|---|
| `equal` | 十二平均律、初期値 |
| `just` | 主音からの整数比を固定した純正律の一例 |
| `pythagorean` | 3対2の五度を積み重ねる |
| `quarter_comma` | 五度の周波数比を5の4乗根とする1/4コンマ中全音律 |

五度の連鎖は主音から下に3回、上に8回で区切ります。`lac tuning just D` で固有のセント差を確認できます。`tuning_cents` で12個の差を直接指定する場合は `temperament` を外します。`arrange` すると明示的な配列になります。音程比の参考は [The Mathematics of Tuning Systems](https://math.ucr.edu/home/baez/tuning_book/) です。

## エフェクトの順番

パートに `inserts` を置きます。先頭から順に最大6個まで適用した後、シンセ固有のコーラス、幅・音量・パン、ディレイ、残響へ進みます。同じ種類を複数回使えます。共通の `mix` は0〜1で、0にすればその段をバイパスします。下の例は、こもった低域を整理し、音量差を抑え、回転するような響きを加えます。

```json
[
  {"type":"highpass","hz":88},
  {"type":"compressor","threshold_db":-18,"ratio":2.4},
  {"type":"rotary","rate_hz":3.7,"depth":0.54,"mix":0.66}
]
```

| `type` | 変化 | 主要な設定 |
|---|---|---|
| `highpass` / `lowpass` | 低域 / 高域を落とす | `hz` は25〜16000 / 25〜20000、`q` は0.25〜8 |
| `eq` | 特定の帯域を強調・抑制 | `hz` は40〜18000、`q` は0.25〜8、`db` は−18〜18 |
| `compressor` | 大きいところを抑える | `threshold_db`、`ratio`、`attack_ms`、`release_ms`、`makeup_db` |
| `drive` | 飽和による歪み | `drive_db`、`tone_hz` |
| `crusher` | 量子化とサンプル保持 | `bits` は整数3〜16、`hold` は整数1〜64 |
| `tremolo` / `autopan` | 音量 / 左右を揺らす | `rate_hz`、`depth` |
| `phaser` / `flanger` | 位相 / 短い遅延を動かす | `rate_hz`、`depth`、`feedback` |
| `chorus` | 遅れた音を重ねる | `rate_hz`、`depth`、`delay_ms` |
| `rotary` | 回転スピーカー風の動き | `rate_hz`、`depth`、`split_hz` |

正確な範囲と初期値は `catalog.inserts[type].controls` に `[最小, 最大, 初期値]` で並びます。設定はパート内で固定です。ループでは、周期的な効果が一周で整数回になるように速度を少し丸めます。短いループで遅い揺れを設定すると速く聞こえることがあります。

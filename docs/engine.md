# 実装を読む

## v0.7.1 の演奏処理

- [奏法と余韻](expressive.md) のサンプルは [石段](touch.json) です。[render.cpp](../src/render.cpp) の各トラックに [Player](../src/player.cpp) を1つ持たせ、発音前に同音の前回の打点と、直前の音の終わりからの時間を調べます。
- 打点ごとの情報は [Stroke](../src/dsp.hpp) として楽器へ渡します。音ごとの減衰を処理してから、楽器本体を持つ音色ではパートの合計を3つの共鳴帯に通し、その後にエフェクトをかけます。以前のモードではこの処理を省きます。
- [パッチ](../src/synth.cpp) は設定の展開後にフィルターと発振器を制御します。[合成声](../src/vocal.cpp) は音のつながりに応じて息と母音の入り方を変えます。どちらも楽器本体の共鳴帯を使いません。[夜の電線](nightwire.json) で確認できます。

## v0.7.0 の入口

- [楽器・音階・奏法](world.md) の作例は `performance: "acoustic"` で鳴ります。[発音の調整](../src/response.cpp) は楽器・音域・強弱に応じて合成のパラメーターを変えます。弓弦と管は [orchestra.cpp](../src/orchestra.cpp)、撥弦は [plucked.cpp](../src/plucked.cpp) と [courses.cpp](../src/courses.cpp) を参照してください。
- [装飾](../src/gestures.cpp) で音程や強弱の時間変化を定義します。楽譜に `performance` がない場合は `classic` を維持します。

## v0.6.0 の入口

- [スタイル](../src/styles.hpp)で音色と発音位置を指定し、[和声進行](../src/idioms.cpp)で主音からの半音差と和音の種類を選びます。進行の明示指定が最優先です。旧スタイルと音階変更時は従来の和声生成を使います。
- [旋律](../src/develop.cpp)の `develop_cell` で音階上の形を変え、`connect` で実音を決めます。[編成](../src/orchestration.cpp)の `write_dialogue` は確定した旋律から応答や追奏を作ります。打点の指定は [groove.cpp](../src/groove.cpp) で扱います。
- [Waveguide](../src/waveguide.hpp) は1音ごとの小さな循環バッファです。励振を遅延させて戻し、高域の損失を2点平均で近似します。音程が動く間は16サンプルごとに目標の遅延を更新し、その間を補間します。帰還率は0.992以下です。対象は [ギター系](../src/guitars.cpp) と [オーケストラ系](../src/orchestra.cpp) です。

## 自動作曲の読み方

1. [plan.cpp](../src/plan.cpp) が主シードと4つの個別シードを解決し、曲の構成と終止を決めます。旧方式はここで分岐します。
2. [temperature.cpp](../src/temperature.cpp) が候補の選択確率を調整します。定石に近い候補から順に0〜2の順位を付け、元の重みに `(温度 / 0.4)^順位` を掛けて正規化します。順位0の重みは常に維持します。温度0では順位0の候補同士で選び、標準値では従来の選択を保ちます。シードの抽選は指示を読み込むときに1回だけ行い、同じバッチの温度比較に同一の数値を渡します。
3. [subjects.cpp](../src/subjects.cpp) が度数と発音位置の候補を作ります。[harmony.cpp](../src/harmony.cpp) と [develop.cpp](../src/develop.cpp) が区間の調、和音、主題の再登場を反映します。
4. [ensemble.cpp](../src/ensemble.cpp) で編成と伴奏型、[groove.cpp](../src/groove.cpp) で打楽器のリズムを決定します。[orchestration.cpp](../src/orchestration.cpp) が譜面用のパターンと音符を組み立てます。
5. [comparison.cpp](../src/comparison.cpp) は候補ごとに楽譜を展開し、集計済みの特徴を全組み合わせの比較に再利用します。音声合成を呼ばずに比較できます。[測定方法](verification-v04.md)

## 処理の全体像

```text
brief.json   → compose ┐
input.mid    → import  ├→ score.json → compile → Score → render → WAV / stems
handwritten score ─────┘                   │       ├───→ midi   → SMF
                               fit changes BPM     └───→ arrange → expanded score
```

各入口は同じ楽譜を作ります。Studio も [CLI](agent-guide.md) を呼び出します。作曲の規則、パラメーターの範囲、発音の実装は C++ 側に置きます。

## 1つの音符を追う

[sketch.json](../examples/sketch.json) の `[0,"A4",1,0.74]` は次の順に処理されます。

1. [main.cpp](../src/main.cpp) がファイルまたは標準入力を読みます。[json.cpp](../src/json.cpp) は UTF-8、構文、重複キー、深さを検査します。[fields.hpp](../src/fields.hpp) は JSON Pointer と型のエラーを組み立てます。
2. [score.cpp](../src/score.cpp) の `compile` が曲と各パートを確定します。[music.cpp](../src/music.cpp) で `A4` が MIDI 69になります。`pattern` を使うパートではコードの転回形とリズムから同じ `Note` 型を作ります。反復やスウィングを適用し、同時発音数を調べます。
3. [render.cpp](../src/render.cpp) の `Track` が該当サンプルで発音します。[dsp.hpp](../src/dsp.hpp) の `Voice` が基準音、調律、強さ、音の長さと余韻を決めます。この例の周波数は440 Hzです。
4. [instruments.cpp](../src/instruments.cpp) の `Melodic::mallet` は、ビブラフォンの基本音と異なる速度で消える高い振動、打音、周期的な揺れを合成します。パート内の各音がステレオバッファへ加算されます。
5. [bus.cpp](../src/bus.cpp) がインサート、音量、左右の位置、反響、残響、低域処理を担当します。全パートを楽譜の順番で合計し、同じマスターゲインでミックスと各パートのファイルを作ります。

別の出力も同じ `Score` から始まります。`arrange` は `Score::expanded` で音符に戻します。[midi.cpp](../src/midi.cpp) は960 PPQの Type 1 ファイルにします。トラック0はテンポ、以降はパートごとの演奏です。打楽器はチャンネル10を共有し、音高を持つパートは最大15です。通常出力で同一パートの同音重複は再発音で前の音を切り、同一ティックの同音はまとめます。`--bends` は [bends.cpp](../src/bends.cpp) で同時発音に別々のチャンネルを割り当てるため、[チャンネルの上限](compose.md)に注意します。

## どこを変えるか

| 目的 | 入り口 |
|---|---|
| 作曲指示と伴奏編成 | [composition.cpp](../src/composition.cpp) の `Brief`、`write`、旧方式の `fragment` と `melody`、[styles.hpp](../src/styles.hpp) の表 |
| 区間と主音 | [plan.cpp](../src/plan.cpp) で小節ごとの範囲を確定し、同じ主題に属する区間を分類 |
| 自動和声 | [harmony.cpp](../src/harmony.cpp) で終止から逆に進行を選び、転回形と経過和音を追加 |
| 主題と変奏 | [develop.cpp](../src/develop.cpp) で発音位置と音型を選び、和音、狙った旋律、前の音からの移動を考慮して小節単位で音高列を探索 |
| 伴奏と編成 | [orchestration.cpp](../src/orchestration.cpp) で区間別に伴奏、フィル、応答、持続音を決め、[score.cpp](../src/score.cpp) の `backing` でコード連動のパターンを音符に変換 |
| MIDI 取り込み、長さの調整 | [smf.cpp](../src/smf.cpp) が形式を読み、[import.cpp](../src/import.cpp) が演奏を解釈。[timing.cpp](../src/timing.cpp) は目標サンプル数から BPM を求める |
| 音色の検索、試奏、MIDI の対応 | [sounds.cpp](../src/sounds.cpp) の `sounds`、`audition`、`midi_sound` |
| 曲の調律と1音の変化 | [temperament.cpp](../src/temperament.cpp)、[expression.cpp](../src/expression.cpp)、[gestures.cpp](../src/gestures.cpp) |
| 固定音色の名前、音量補正、MIDI 番号 | [catalog.cpp](../src/catalog.cpp) と [score.hpp](../src/score.hpp) |
| ピアノ、金属、弦楽合奏、管 | [instruments.cpp](../src/instruments.cpp) と [resonance.hpp](../src/resonance.hpp) |
| ナイロン弦、ウード、箏など | [plucked.cpp](../src/plucked.cpp) の `StringLoop`、`Pluck` |
| 膜、シンバル、ブラシ | [drums.cpp](../src/drums.cpp) |
| 複弦・撥弦、エレキ、弦・管、鍵盤、打鍵、打楽器 | [courses.cpp](../src/courses.cpp)、[guitars.cpp](../src/guitars.cpp)、[orchestra.cpp](../src/orchestra.cpp)、[keyboards.cpp](../src/keyboards.cpp)、[struck.cpp](../src/struck.cpp)、[percussion.cpp](../src/percussion.cpp) |
| 合成声の音源、母音と子音の遷移 | [vocal.cpp](../src/vocal.cpp) と [expression.hpp](../src/expression.hpp) |
| 既存のシンセで新しい音色 | [presets.cpp](../src/presets.cpp) の初期パッチ、[designs.hpp](../src/designs.hpp) の設計表と [factory.cpp](../src/factory.cpp) の組み立て処理 |
| 波形、変調、フィルター | [patch.cpp](../src/patch.cpp)、[wavetable.hpp](../src/wavetable.hpp)、[synth.cpp](../src/synth.cpp) |
| 時間変化とエフェクト | [patch.hpp](../src/patch.hpp) と [bus.cpp](../src/bus.cpp)。[effects.cpp](../src/effects.cpp) は各段の定義と検査、[inserts.cpp](../src/inserts.cpp) はステレオ処理 |
| 並列処理、WAV、レベル測定 | [workers.hpp](../src/workers.hpp)、[render.cpp](../src/render.cpp)、[io.hpp](../src/io.hpp) |
| 画面 | [studio.py](../studio/studio.py) が CLI を起動。[studio.js](../studio/studio.js) が楽譜と履歴、[roll.js](../studio/roll.js) が音符、[patch.js](../studio/patch.js) が音作り、[api.js](../studio/api.js) が通信と試聴を担当 |
| 追加の画面 | [library.js](../studio/library.js) で音色・音律・作曲、[expression.js](../studio/expression.js) で音符の表現、[effects.js](../studio/effects.js) でエフェクト |

## 設計上の判断

**軽さと再現性**　C++17 と標準ライブラリを使い、合成に必要な波形は起動したプロセス内で計算します。セットアップを簡単にするために、CLI の処理にはモデルも別ランタイムも使いません。Studio とテストは保守しやすい Python 標準ライブラリで分けています。

**倍音と折り返し**　固定音色ではナイキスト周波数に近いモードを抑えます。シンセは異なる倍音数のテーブルを音高ごとに補間します。ドライブや位相変調の後に2倍の内部レートから FIR で間引きます。強い変調や極端な高音では折り返しが残る場合があります。

**シード**　曲のシードとパート ID から個別の乱数列を作り、音符ごとの合成にも独立した種を使います。パートの追加や並べ替えで別のパートの揺れが変わることを避けています。パート内で音符を追加した場合は、その後の音色のばらつきが変わることがあります。

**時間とメモリ**　音符の位置をサンプル単位で扱い、64フレームのブロックで計算します。既定では最大4本のワーカーがパート別に計算し、呼び出し元が一定の順番で合計します。`--jobs 1` で逐次実行できます。既定では曲全体の PCM を保持せず、最初のパスでピークと RMS を測って、2回目に同じ演奏を合成して書き込みます。余分な計算と引き換えに、再生時間が長くても音声バッファが膨らみにくい設計です。

**短い曲の試作**　`render --buffer-mib 16` は1〜64 MiBの範囲で追加の音声バッファの上限を指定します。実際には `frames × 16 ×（ミックス1本 ＋ 要求したステムの数）` バイトを使います。入り切る場合は [BounceBuffer](../src/render.cpp) が最初のパスで測定した倍精度の左右サンプルを保ち、ゲイン決定後に通常と同じ量子化器へ渡します。超えるときは一切保持せず既定の方式に戻ります。メモリ内だけの処理で、セッションを越えたキャッシュはありません。

**ミックス**　パートごとにコーラス、ディレイ、8経路のフィードバック残響を持ちます。マスターの固定ゲインは全パートと合計のサンプルピークが −2 dBFS 以下、全体 RMS は −17 dBFS 以下、増幅は最大4倍となるよう決めます。WAV 書き込み時に24ビットへ量子化し、無音以外に三角分布のディザーを加えます。各パートを同じ位置に置き、追加の正規化やパンをせずに足すと量子化誤差の範囲でミックスに戻ります。音量値はサンプルピークと RMS です。放送用のラウドネスメーターやトゥルーピーク制限は実装していません。

**ループ**　毎周同じ音符列と乱数を使い、離鍵後の音、残響とディレイが落ち着くまで前の周を計算します。最後の1周だけをファイルにします。連続した波の最後と最初のサンプルは少し異なるのが普通です。テストでは同じ演奏を長く続けたときの中央1周とサンプル単位で比較します。

## 新しい音を足すとき

1. まずシンセのパッチとして作れるか試し、発音の仕組み自体が違うなら音源ファミリーを選びます。音の由来を [制作記録](provenance.md) に残します。
2. 既存の音源ファミリーで表せる場合は対応する表に行を足します。[library.hpp](../src/library.hpp) の `append_family` は公開メタデータに表の位置を付け、発音側が同じ行を参照します。異なる発音方式が必要なら `Kind`、`instruments()`、`instrument_voice` に対応を追加します。シンセだけで作れる場合は設計表の音色を1行追加し、`lac patch ID` で展開後のパラメーターを確認します。
3. [楽譜](../schema/score.v1.schema.json)と[作曲指示](../schema/brief.v1.schema.json)の列挙、表示名、[試聴フレーズ](../tools/listen.py)を更新します。`python -B tools/sound_map.py` の UTF-8 出力を [音色表](sounds.md) に反映します。既存の楽器、シンセパッチ、楽曲の ID と重複させません。
4. [テスト](../tests)のカタログ件数と期待する対応表を確認し、`python -B -m unittest discover -s tests -v` を実行します。標準音域の強弱、低音、高音、短い発音、離鍵、同音反復を確かめます。新しい出力先で試聴室を作り、単音・和音と楽曲内での音量を比較します。

## 現在の境界

1曲で一定の BPM を使います。テンポマップや映像マーカーを保った編集、楽器ごとの運指や奏法の制約、歌詞の音素化、録音に近い個体差、ライブ用の低遅延処理は[次の検討対象](comparison.md)です。

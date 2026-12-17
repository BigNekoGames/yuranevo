# Linux · 動作確認とピークRAM / Verification and peak RAM

[日本語 README](../README.md) · [English README](../README.en.md)

## 検証した環境 / Tested environment

- Ubuntu 24.04.4 LTS, WSL2, x86-64, GCC 13.3.0, glibc 2.39, Python 3.12.3
- Yuranevo 0.2.0 · `169fde4` · 48 kHz · stereo PCM24 · CPU only

Ubuntu 上でネイティブの Linux 実行ファイルをビルドし、78件のテストを実行しました。コンパイラーと開発用ヘッダーは Ubuntu のパッケージから一時フォルダーに展開し、その場所に合わせて検索パスを設定しました。エンジンのソース変更は不要でした。GUI は WSL2 で動く Python サーバーに Windows 版 Chrome から接続し、日英切り替えと WAV 出力を確認しました。Linux デスクトップ上のブラウザー、ARM、他のディストリビューションは未検証です。

The x86-64 Linux executable passed all 78 tests under Ubuntu on WSL2. The compiler and headers came from Ubuntu packages unpacked into a temporary directory with local search paths. No engine source changes were needed. GUI checks used Chrome on Windows with the Python server running on Ubuntu, including language switching and WAV export. Native Linux desktop browsers, ARM and other distributions were outside this test.

## 曲別のピークRAM / Peak RAM per track

各曲につき、新規プロセスで原譜から2回、`arrange` で展開した楽譜から1回、ミックスを出力しました。ワーカー数は既定値（最大4）、ステムなし、`--buffer-mib` なし。各行は3回のうち最大の `peak_memory_bytes` を MiB に換算した値です。Linux では全15曲で3回の WAV が曲ごとにバイト単位で一致し、クリッピングは0でした。

Each row gives the highest `peak_memory_bytes` from three separate CLI processes, converted to MiB. Two runs rendered the source score and one rendered the expanded score from `arrange`. All used default worker counts (up to four), mix only, with no optional audio buffer. On Linux the three WAVs for each of the 15 tracks were byte-identical with no clipped samples.

| 楽譜 / Score | Linux (MiB) | Windows (MiB) |
|---|---:|---:|
| [circuit](../examples/circuit.json) | 9.47 | 10.33 |
| [courtyard](../examples/courtyard.json) | 6.71 | 7.24 |
| [gilt](../examples/gilt.json) | 5.93 | 6.30 |
| [lantern](../examples/lantern.json) | 7.27 | 7.83 |
| [last_train](../examples/last_train.json) | 6.80 | 7.31 |
| [paper](../examples/paper.json) | 6.16 | 6.55 |
| [rain](../examples/rain.json) | 8.50 | 9.27 |
| [reed_plain](../examples/reed_plain.json) | 4.97 | 4.96 |
| [reed_shape](../examples/reed_shape.json) | 4.96 | 4.99 |
| [relay](../examples/relay.json) | 8.80 | 9.49 |
| [sketch](../examples/sketch.json) | 5.55 | 5.92 |
| [switchback](../examples/switchback.json) | 10.00 | 10.79 |
| [syllables](../examples/syllables.json) | 9.70 | 10.12 |
| [terraces](../examples/terraces.json) | 7.43 | 7.87 |
| [vowels](../examples/vowels.json) | 8.52 | 9.10 |

Linux はプロセスの最大常駐メモリ（`ru_maxrss`）、[Windows の既存の測定](verification-v02.md)はピークワーキングセットを使います。OS によって集計方法が異なります。表の値は CLI 単体の実測例で、必要メモリの上限ではありません。AI エージェント、ブラウザー、Python、WSL 仮想マシン全体のメモリは含みません。音数、エフェクト、バッファー設定で使用量は変わります。

Linux reports peak resident set size (`ru_maxrss`). The [earlier Windows measurements](verification-v02.md) used peak working set. The OS metrics differ. These are observations for the CLI process, excluding the agent, browser, Python and the rest of the WSL virtual machine. Memory usage can exceed these values with different scores, effects or buffers.

## Ubuntu で再現する / Reproduce on Ubuntu

[GitHub Releases](https://github.com/BigNekoGames/yuranevo/releases/latest) の Linux x64 版を展開し、`START_HERE.txt` があるフォルダーで次を実行します。出力先には新しい名前を使います。エンジンの変更を検証する場合は [開発者向けの手順](build.md) でビルドしたフォルダーを使ってください。

Run these commands in the extracted Linux x64 release folder with fresh output names. To test engine changes, use your [development build](build.md) instead.

```sh
python3 -B -m unittest discover -s tests -v
./build/lac render examples/sketch.json -o take1.wav
./build/lac render examples/sketch.json -o take2.wav
./build/lac arrange examples/sketch.json -o expanded.json
./build/lac render expanded.json -o take3.wav
sha256sum take1.wav take2.wav take3.wav
```

`render` の JSON では `peak_memory_bytes` を 1,048,576 で割ると MiB になります。WAV の一致は同じビルドと実行環境で確認してください。

Divide `peak_memory_bytes` in each `render` response by 1,048,576 for MiB. Compare file hashes within the same build and environment.

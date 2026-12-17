# ソースからのビルド · Building from source

エンジンの開発や、明示的にソースからビルドしたい場合の手順です。作曲・編集・書き出しには [GitHub Releases](https://github.com/BigNekoGames/yuranevo/releases/latest) の配布版を使えます。[最初の一曲](../README.md#エージェントで最初の一曲を作る)

Use these steps for engine development or an explicit source build. For composing, editing or exporting, use a prebuilt package from [GitHub Releases](https://github.com/BigNekoGames/yuranevo/releases/latest). [First track](../README.en.md#compose-your-first-track-with-an-agent)

リポジトリをクローンするか、**Code → Download ZIP** からソースを取得して展開します。既存の配布版を上書きしないように別のフォルダーを使い、`src` と `tools` がある場所で実行します。

Clone the repository or extract **Code → Download ZIP** into a separate folder to preserve any prebuilt engine. Run the commands from the folder containing `src` and `tools`.

## Windows x64 · PowerShell

MSVC の C++ x64 ビルドツールと Windows SDK が必要です。

Requires the MSVC C++ x64 build tools and Windows SDK.

`Yuranevo.cmd` と `Studio.cmd` は GUI の起動用です。開発時は以下のコマンドでエンジンをビルドしてから起動してください。

`Yuranevo.cmd` and `Studio.cmd` launch the GUI. For a development build, run the commands below before opening the editor.

```powershell
.\build.cmd
.\build\lac.exe --version
```

## Linux x64 · Ubuntu 24.04

C++17 に対応した `g++` が必要です。Ubuntu のパッケージ名は `g++` です。

Use a C++17 compiler with thread support. The Ubuntu package for the command below is `g++`.

```sh
mkdir -p build
g++ -std=c++17 -O2 -pthread src/*.cpp -o build/lac
./build/lac --version
```

## 開発時のテスト · Developer tests

同じフォルダーで `python -B -m unittest discover -s tests -v` を実行します。Linux では `python3` を使います。

Run `python -B -m unittest discover -s tests -v` in the same folder. Use `python3` on Linux.

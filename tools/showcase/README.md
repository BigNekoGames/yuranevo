# Build the listening video / 試聴動画の作成

The generator renders the 28 scores behind the README audio samples, including both edits of *Four steps*. It draws each track's actual amplitude envelope, makes a 1080p video at 24 fps and writes chapter labels from the same timeline. It does not use YouTube credentials or upload any data.

日英 README で聴ける11曲、15の作例、Four steps の編集例2本を元の JSON から合成します。音声をつなぎ、各曲の波形、テンポ、パート数を表示する動画とチャプターを作ります。320音色を個別に試奏する場合は [試聴室の生成](../listen.py) を使ってください。

## Run / 実行

Use a built engine and Python 3.10+ with NumPy, Pillow and FFmpeg with libx264 and AAC. These dependencies apply only to video production. The default fonts are the Windows Segoe UI, Consolas, Meiryo and Yu Gothic families. The script uses the installed fonts without distributing them. Set `FFMPEG` to the executable path if it is not on PATH. Use `SHOWCASE_FONTS` for a different folder containing the same font files.

Windows ではリポジトリの先頭から実行します。作曲ツール本体に動画制作用の追加パッケージは不要です。生成先には毎回新しいフォルダ名を指定します。作業ファイルを含めて約1.2 GBの空きを用意してください。

```powershell
python -B tools/showcase/video.py out/showcase-01
python -B tools/showcase/check.py out/showcase-01
```

- `Yuranevo.mp4` contains the complete stereo mix and chapter markers. The checker decodes the audio and video, compares the mix with the master, and checks every timestamp and the frame count.
- `chapters.txt` contains the timestamps for the video description. Copy all lines, starting at 00:00. Short examples play twice so each section lasts at least 10 seconds.
- `cover.jpg` is the thumbnail. `timeline.json` records gain, timing and repeat counts. Gain is constant within each example, with a target of −16 LUFS and a true peak ceiling of −1.8 dBTP before AAC encoding.

[tracks.json](tracks.json) は試聴ファイルの識別子、英語の説明、日本語の説明の順です。音源を追加するときは同名の MP3 を `media/audio` に、JSON を `media/scores` または `examples` に用意します。動画の音は楽譜から新しく合成します。YouTube の説明欄には [チャプターの条件](https://support.google.com/youtube/answer/9884579?hl=ja) に沿って `chapters.txt` の全文を貼り付けます。

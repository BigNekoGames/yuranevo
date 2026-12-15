"""Encode the score gallery with a moving waveform, elapsed time and chapter metadata."""
from pathlib import Path
import json
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from art import card, FONTS, PALETTES, color
from audio import FF, RATE, clock, make_audio

FPS = 24


def clip(dst, row, samples, count):
    n = row["number"]
    bg = card(row, samples, count)
    base = f"track{n:02}"
    bg.save(dst / (base + ".png"))
    if n == 1:
        card(row, samples, count, cover=True).save(dst / "cover.jpg", quality=95, subsampling=0)
    # Only the instrument strip travels through the pipe. FFmpeg caches the large still.
    strip = bg.crop((84, 866, 1836, 1034))
    accent = color(PALETTES[(n - 1) % len(PALETTES)][0])
    pixels = np.asarray(strip).copy()
    mask = (pixels[:116, :, 0] > 44)
    pixels[:116][mask] = accent
    played = Image.fromarray(pixels)
    mono = ImageFont.truetype(str(FONTS / "consolab.ttf"), 28)
    cmd = [FF, "-v", "error", "-n", "-framerate", str(FPS), "-i", base + ".png",
           "-f", "rawvideo", "-s", "1752x168", "-pixel_format", "rgb24", "-framerate", str(FPS),
           "-i", "pipe:0", "-filter_complex_threads", "2", "-filter_complex",
           "[0]format=yuv420p,loop=loop=-1:size=1:start=0[bg];"
           "[1]format=yuv420p[strip];[bg][strip]overlay=84:866:shortest=1[out]",
           "-map", "[out]", "-threads", "5", "-c:v", "libx264", "-crf", "17",
           "-preset", "veryfast", "-g", "120", "-pix_fmt", "yuv420p", base + ".mp4"]
    frames = row["length"] * FPS
    rms = np.sqrt(np.mean(samples.reshape(frames, -1)**2, axis=1))
    levels = np.clip((rms / max(rms.max(), .001))**.7, 0, 1)
    with subprocess.Popen(cmd, cwd=dst, stdin=subprocess.PIPE) as p:
        for i in range(frames):
            cursor = 14 + round(1724 * i / frames)
            bar = strip.copy()
            bar.paste(played.crop((0, 0, cursor, 116)), (0,0))
            draw = ImageDraw.Draw(bar)
            draw.rectangle((cursor-1, 3, cursor+2, 117), fill="white")
            draw.ellipse((cursor-6, 2, cursor+6, 14), fill="white")
            draw.text((14,153), clock(i // FPS), font=mono, fill=accent, anchor="ls")
            for j in range(22):
                h = int(25 * levels[max(0,i-21+j)]) + 2
                draw.rectangle((115+j*7,151-h,119+j*7,151), fill=accent)
            p.stdin.write(bar.tobytes())
        p.stdin.close()
        if p.wait():
            raise RuntimeError("Encode failed: " + base)
    print("Encoded", base, row["key"], flush=True)


def titles(dst, rows):
    chapters, metadata = [], [";FFMETADATA1", "title=Yuranevo | BGM and Sound Studies"]
    for row in rows:
        label = f"{row['title']} / {row['style']} · {row['ja']}"
        chapters.append(f"{clock(row['start'])} {label}")
        metadata.extend(["[CHAPTER]", "TIMEBASE=1/1000", f"START={row['start']*1000}",
                         f"END={(row['start'] + row['length'])*1000}", "title=" + label])
    (dst / "chapters.txt").write_text("\n".join(chapters) + "\n", encoding="utf8")
    (dst / "chapters.ffmeta").write_text("\n".join(metadata) + "\n", encoding="utf8")


def movie(dst):
    rows = make_audio(dst)
    titles(dst, rows)
    files = []
    master = np.memmap(dst / "master.f32", mode="r", dtype="<f4").reshape(-1, 2)
    for row in rows:
        name = f"track{row['number']:02}.mp4"
        start = row["start"] * RATE
        stop = start + row["length"] * RATE
        clip(dst, row, master[start:stop], len(rows))
        files.append(f"file '{name}'")
    (dst / "list.txt").write_text("\n".join(files) + "\n")
    subprocess.run([FF, "-v", "error", "-n", "-f", "concat", "-i", "list.txt",
                    "-f", "f32le", "-ar", str(RATE), "-ac", "2", "-i", "master.f32",
                    "-i", "chapters.ffmeta", "-map", "0:v", "-map", "1:a", "-map_metadata", "2",
                    "-map_chapters", "2", "-c:v", "copy", "-c:a", "aac", "-b:a", "320k",
                    "-movflags", "+faststart", "Yuranevo.mp4"], cwd=dst, check=True)


if __name__ == "__main__":
    movie(Path(sys.argv[1]))

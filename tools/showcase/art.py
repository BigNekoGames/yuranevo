"""Original procedural line art and an amplitude envelope from each stereo mix."""
import math
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops

from audio import RATE, clock

FONTS = Path(os.environ.get("SHOWCASE_FONTS", "C:/Windows/Fonts"))
PALETTES = [
    ("9dffe4","15d4bc","3754ea"), ("fff0a5","f58b76","904abb"),
    ("ffcf91","ff5934","b21052"), ("ffe2aa","d79448","215177"),
    ("c4efff","67a5ec","4233b2"), ("ffdfbb","df7da5","583baa"),
    ("eefac4","94ce80","26676c"), ("9cecff","249cd8","163684"),
    ("c2fd86","31c197","176272"), ("fff1da","e69889","7f408d"),
    ("ffaef3","f350d3","4147e3")
]
INK = (243, 247, 250)
DIM = (178, 195, 212)
W, H = 1920, 1080
S = 2


def color(hexcode):
    return tuple(bytes.fromhex(hexcode))


def sculpture(index, palette):
    """Vary the twist, radius and tilt of a closed ribbon for each piece."""
    scale = 1640
    layer = Image.new("RGB", (scale, scale))
    pen = ImageDraw.Draw(layer)
    angle = np.linspace(0, math.tau, 700)
    loops = 2 + (index * 5 % 4)
    phase = angle * loops + index * .73
    a = angle + .12 * np.cos(phase) + index * .68
    for n in range(168):
        u = n / 167
        t = (u - .5) * 2
        r = .73 + .126 * np.cos(phase + .91 * t) + t * .155 * np.sin(phase + index)
        x = r * np.cos(a) + .14 * t * np.sin(phase)
        y = r * np.sin(a) * .82 + .19 * t * np.cos(phase * 2 + index)
        y = y + .16 * np.sin(a * 3) * np.cos(.5 * index)
        rot = index * .6 + .25
        x, y = x * math.cos(rot) - y * math.sin(rot), x * math.sin(rot) + y * math.cos(rot)
        points = np.column_stack((x, y)) * 670 + scale / 2
        k = 0 if u < .5 else 1
        v = 2 * u - k
        col = tuple(int(p * v + q * (1-v)) for p, q in zip(palette[1-k], palette[2-k]))
        pen.line([tuple(p) for p in points], col, width=2)
    glow = layer.resize((410,410)).filter(ImageFilter.GaussianBlur(26)).resize(layer.size)
    mask = Image.new("L", layer.size)
    ImageDraw.Draw(mask).rectangle((68,68,scale-69,scale-69),fill=255)
    glow = ImageChops.multiply(glow, mask.filter(ImageFilter.GaussianBlur(28)).convert("RGB"))
    return ImageChops.add(layer, glow)


def card(track, audio, total, cover=False):
    n = track["number"]
    palette = list(map(color, PALETTES[(n-1) % len(PALETTES)]))
    mint = palette[0]
    y, x = np.mgrid[0:270, 0:480]
    mist = np.exp(-((x-364)**2 + (y-110)**2) / 15300)
    base = np.array([9,14,23]) + mist[...,None] * np.array(palette[2]) * .17
    bg = Image.fromarray(base.astype("uint8")).resize((W*S,H*S))
    orb = sculpture(n, palette)
    bounds = (2050,100,3690,1740)
    bg.paste(ImageChops.add(bg.crop(bounds), orb), bounds)
    draw = ImageDraw.Draw(bg)

    def box(a,b,c,d,r=0,fill=INK):
        draw.rounded_rectangle(tuple(int(i*S) for i in (a,b,c,d)), int(r*S), fill=fill)

    def text(x,y,label,size,face="segoeuib.ttf",fill=INK,limit=944,anchor="ls"):
        while True:
            f = ImageFont.truetype(str(FONTS / face), size*S)
            if f.getlength(label) <= limit*S or size < 21:
                break
            size -= 1
        draw.text((x*S,y*S),label,font=f,fill=fill,anchor=anchor)

    for i, h in enumerate((22,40,58,30,15)):
        box(104+i*11,112-h/2,111+i*11,112+h/2,4,mint)
    text(175,130,"Yuranevo",48)
    box(418,94,420,131,1,(79,98,116))
    text(452,123,"LOCAL AGENT COMPOSER",27,"consolab.ttf",DIM)
    if cover:
        text(106,325,"BGM    /    SOUND STUDIES",36,"consolab.ttf",mint)
        text(96,538,"Yuranevo",186)
        text(107,683,f"{total} TRACKS",111,"segoeuib.ttf",mint)
        text(109,807,"オリジナル楽曲と音作りのサンプル",45,"meiryob.ttc")
    else:
        category = "SCORE" if n <= 11 else ("STUDY" if n <= total - 3 else "VARIATION")
        text(108,281,f"{n:02}  /  {total:02}     {category}",34,"consolab.ttf",mint)
        title = track["title"].split(" - ")[0]
        lines = {"The Orchard Beyond the Storm":["The Orchard","Beyond the Storm"],
                 "The Last Swallow":["The Last Swallow","Andante in D minor"],
                 "Wind on the Terraces":["Wind on the","Terraces"],
                 "月下の回廊":["月下の回廊","Moonlit Passage"]}.get(title, [title])
        for i, line in enumerate(lines):
            sub = i == 1 and title in ("The Last Swallow","月下の回廊")
            text(100,490 if len(lines)==1 else 432+124*i,line,75 if sub else 134,
                 "YuGothB.ttc" if line == "月下の回廊" else "segoeuib.ttf",INK)
        text(108,660,track["style"],48,"segoeuib.ttf",mint)
        text(108,723,track["ja"],36,"YuGothB.ttc",DIM)
        parts = track["parts"]
        label = f"{track['bpm']} BPM    /    {parts} PART" + ("S" if parts != 1 else "")
        if track["repeats"] > 1:
            label += "    /    PLAYED TWICE"
        text(108,820,label,28,"consola.ttf",DIM)
    power = np.abs(audio.reshape(-1, 2)).max(axis=1)
    peaks = np.maximum.reduceat(power,np.linspace(0,len(power),432,endpoint=False,dtype=int))
    for i,v in enumerate(peaks):
        h = max(2,int(49*(v/peaks.max())**.68))
        box(98+i*4,927-h,100+i*4,927+h,1,mint if cover else (96,121,145))
    if not cover:
        text(1822,1019,clock(track["length"]),28,"consolab.ttf",DIM,anchor="rs")
    return bg.resize((W,H),Image.Resampling.LANCZOS)

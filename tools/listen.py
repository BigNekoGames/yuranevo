"""Build an offline listening folder from the CLI and original examples."""

import argparse
import base64
import array
import json
import pathlib
import subprocess
import sys
import wave

ROOT = pathlib.Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / ("lac.exe" if sys.platform == "win32" else "lac")
# The first three cues share their melody and changes. Positions can be
# transferred between them in beats even though the tempos are different.
SONGS = {
    "lantern": ("ジャズ", "ビブラフォンとエレピ、歩くベース。ブラシが刻む小さなアクセント。"),
    "courtyard": ("ボサノバ", "フルートとナイロン弦。リズムを変えて同じ旋律をゆったりと。"),
    "switchback": ("シンセポップ", "リードの滑らかな音程変化と、左右を動く細かな分散和音。"),
    "terraces": (
        "7/8 拍子",
        "ネイと三味線の掛け合い。コラの分散和音の上でウドゥとダルブッカが合流します。",
    ),
    "syllables": ("合成声の二重唱", "マ、フ、ネイ。母音と子音を音ごとに配置し、柔らかな声で応えます。"),
    "circuit": ("モーフと変調", "波形の質感が移り変わるシンセのループ。後半はマクロで音色を開きます。"),
    "gilt": ("古楽風の三拍子", "中全音律のチェンバロとガンバ。リコーダーが主題を引き継ぎます。"),
    "last_train": (
        "小編成のスイング",
        "回転スピーカーのオルガンを背に、テナーサックスとミュートトランペットが応酬。",
    ),
    "reed_plain": (
        "ネイ・標準",
        "表現比較 1。ネイの元の音色です。再生中に Reed Study B に切り替えてください。",
    ),
    "reed_shape": (
        "ネイ・表現あり",
        "表現比較 2。同じ10音に息、しゃくり、音程の押し上げ、ビブラートを加えました。",
    ),
    "rain": ("撥弦と竹笛", "箏や二胡をイメージした音色と、太鼓、笛、金属の余韻。"),
    "vowels": ("合成声", "フィルターで母音を移り変わらせた声と、FMベルの重なり。"),
    "paper": ("室内楽", "3拍子のピアノに、弦楽合奏と小さなチェレスタを重ねて。"),
    "relay": ("ループ", "パルス波とベースを組み合わせた16拍。再生時は繰り返します。"),
    "sketch": ("入門", "8拍、3パート。最初に編集するのに向いた短い楽譜。"),
}


FEATURED = (
    "harpsichord",
    "gamba",
    "shamisen",
    "kora",
    "santur",
    "ney",
    "sho",
    "udu",
    "darbuka",
    "vox_solo",
    "vox_air",
    "vox_machine",
    "blue_neon",
    "waterwheel",
    "rotor",
)
NEW_SONGS = ("terraces", "syllables", "circuit", "gilt", "last_train", "reed_plain", "reed_shape")


def invoke(args, score=None):
    proc = subprocess.run([EXE, *args], input=json.dumps(score).encode(), capture_output=True)
    reply = json.loads(proc.stdout)
    if proc.returncode:
        raise RuntimeError(reply["error"])
    return reply


def phrase(sound, preset, family=None):
    """Short, original phrases in practical registers, shared within each family."""
    name = sound["id"]
    root = 60
    if name in (
        "vibes",
        "marimba",
        "piano",
        "celesta",
        "lead",
        "koto",
        "bonang",
        "brass",
        "kalimba",
        "bamboo",
        "panpipe",
        "flute",
        "harp",
        "erhu",
    ):
        root = 72
    if name in ("cello", "pizzicato", "duduk", "oud"):
        root = 48
    if (
        name in ("sub", "upright", "contrabass", "tuba", "baritone_sax")
        or (preset or "").startswith("bass")
        or family == "bass"
    ):
        root = 36
    part = {"id": "solo", "instrument": name, "room": 0.18}
    if preset:
        part["patch"] = preset
    if name in (
        "violin",
        "piccolo",
        "soprano_sax",
        "tin_whistle",
        "recorder",
        "glockenspiel",
        "xylophone",
    ):
        root = 72
    if name in ("gamba", "tenor_sax", "trombone", "bassoon", "bass_clarinet"):
        root = 48
    if sound["drum"]:
        hits = [
            (0, 0.89),
            (0.75, 0.44),
            (1, 0.57),
            (1.5, 0.78),
            (2.5, 0.55),
            (3, 0.94),
            (3.75, 0.36),
            (4, 0.81),
            (5, 0.61),
        ]
        part.update(room=0.075, notes=[[t, "x", 0.19, v] for t, v in hits])
    elif family in ("effect", "scene"):
        part["notes"] = [[0, root, 2, 0.85], [2.5, root + 7, 3.25, 0.76]]
    elif (
        family in ("pad", "choir", "texture")
        or name in ("strings", "pad")
        or preset in ("atlas_pad", "choir", "aurora", "mist", "tremolo")
    ):
        part["notes"] = [
            [0, root + 2, 3, 0.74],
            [0, root + 5, 3, 0.69],
            [0, root + 9, 3, 0.78],
            [3, root, 3, 0.70],
            [3, root + 4, 3, 0.66],
            [3, root + 7, 3, 0.75],
        ]
        if preset == "choir":
            part["automation"] = {"macro1": [[0, 0], [1, 0.25], [2, 0.5], [3, 0.75], [4, 1], [6, 0]]}
    else:
        part["notes"] = [
            [0, root + 4, 1.25, 0.81],
            [1.5, root + 7, 0.5, 0.62],
            [2, root + 9, 0.81, 0.85],
            [3, root + 2, 0.65, 0.68],
            [3.75, root + 4, 0.25, 0.51],
            [4, root, 1.8, 0.8],
        ]
    if "phones" in sound["expression"]:
        for row, gesture in zip(part["notes"], ["ma", "hu", "nei", "so", "ma", "vowels"]):
            row.extend(["normal", gesture])
    return {"version": 1, "beats": 6, "bpm": 112, "tail": 1.3, "seed": 218, "parts": [part]}


def waveform(path, size=220):
    """Read signed 24-bit stereo data and retain the absolute peak of each bin."""
    with wave.open(str(path), "rb") as audio:
        assert audio.getsampwidth() == 3 and audio.getnchannels() == 2
        n = audio.getnframes()
        # Two bytes per sample are enough for drawing the overview.
        raw = audio.readframes(n)
        b = bytearray(4 * n)
        b[0::2], b[1::2] = raw[1::3], raw[2::3]
        x = array.array("h", b)
        if sys.byteorder != "little":
            x.byteswap()
        peaks = []
        for i in range(size):
            block = x[i * len(x) // size : (i + 1) * len(x) // size]
            peaks.append(max(abs(min(block)), abs(max(block))))
        return [round(100 * p / max(1, max(peaks))) for p in peaks]


def style_examples(bank):
    """Hold the prompt constant except for the style, then compare by bar."""
    instruments = {s["id"]: s["label_ja"] for s in bank["instruments"]}
    instruments.update({k: s["label_ja"] for k, s in bank["synth"]["info"].items()})
    for style in bank["composer"]["styles"]:
        brief = {
            "version": 1,
            "style": style["id"],
            "key": "D",
            "bars": 4,
            "form": "AB",
            "motif": [0, 2, 4, 3, 1, 0, -1, 1],
            "loop": True,
            "seed": 27,
        }
        score = invoke(["compose", "-"], brief)["score"]
        players = " ＋ ".join(instruments[style[k]] for k in ("lead", "harmony", "bass"))
        bar = style["beats_per_bar"]
        _, numerator, denominator = score.get("meter", [[0, int(bar), 4]])[0]
        meter = f"{numerator}/{denominator}"
        explanation = f"{players}。主音 D、同じ音型を {style['scale']} で展開した4小節です。"
        yield brief, score, meter, explanation


def build(folder, bank, featured=False, styles=False):
    folder.mkdir(parents=True, exist_ok=False)
    for d in ("songs", "sounds", "scores"):
        (folder / d).mkdir()
    items = []

    def record(key, doc, kind, label, detail="", title=None, group="", brief=None):
        if any(item["key"] == key for item in items):
            raise ValueError(f"Duplicate listening id {key}")
        category = "songs" if kind == "song" else "sounds"
        filename = f"{category}/{key}.wav"
        arrangement = f"scores/{key}.json"
        result = invoke(["render", "-", "-o", folder / filename], doc)
        (folder / arrangement).write_text(
            json.dumps(doc, ensure_ascii=False, indent=2) + "\n", encoding="utf8"
        )
        midi = None
        if kind == "song":
            midi = f"songs/{key}.mid"
            invoke(
                ["midi", "-", "-o", folder / midi, *(["--bends"] if key in NEW_SONGS or brief else [])],
                doc,
            )
        items.append(
            {
                "key": key,
                "name": title or doc.get("title", key),
                "featured": key in FEATURED,
                "group": group or label,
                "sync": "trio"
                if key in ("lantern", "courtyard", "switchback")
                else "reed"
                if key in ("reed_plain", "reed_shape")
                else "",
                "kind": kind,
                "family": label,
                "detail": detail,
                "file": filename,
                "score": arrangement,
                "midi": midi,
                "wave": waveform(folder / filename),
                "seconds": result["seconds"],
                "bpm": doc["bpm"],
                "loop": doc.get("loop", False),
                "parts": len(doc["parts"]),
                "events": result["events"],
                "peak": result["metrics"]["peak"],
            }
        )
        if brief:
            path = f"scores/{key}-brief.json"
            (folder / path).write_text(json.dumps(brief, indent=2) + "\n", encoding="utf8")
            items[-1].update(brief=path, sync="bars", beats_per_bar=doc["beats"] / brief["bars"])
        print(key, round(result["elapsed_ms"]), "ms", flush=True)

    if styles:
        for brief, doc, meter, description in style_examples(bank):
            record(brief["style"], doc, "song", meter, description, brief=brief)
    else:
        for title, (genre, description) in SONGS.items():
            if featured and title not in NEW_SONGS:
                continue
            source = ROOT / "examples" / (title + ".json")
            record(title, json.loads(source.read_bytes()), "song", genre, description)
        synth = next(s for s in bank["instruments"] if s["id"] == "synth")
        instruments = {s["id"]: s for s in bank["instruments"] if s != synth}
        patches = bank["synth"]["info"]
        for key in FEATURED if featured else [*instruments, *patches]:
            if key in instruments:
                s = instruments[key]
                record(
                    key, phrase(s, None, s["family"]), "instrument", s["family"], title=s["label_ja"]
                )
            else:
                meta = patches[key]
                record(
                    key,
                    phrase(synth, key, meta["family"]),
                    "preset",
                    "patch",
                    title=meta["label_ja"],
                    group=meta["family"],
                )
    catalog = {"engine": bank["engine"], "items": items}
    data = json.dumps(catalog, ensure_ascii=False, separators=(",", ":"))
    (folder / "catalog.json").write_text(data + "\n", encoding="utf8")
    (folder / "index.html").write_text(listening_page(folder, catalog), encoding="utf8")


def listening_page(folder, catalog):
    # Browsers can open file: links in the current tab instead of saving
    # them. Embed just the small downloads so offline saves work reliably.
    downloads = {}
    for row in catalog["items"]:
        for field in ("score", "midi", "brief"):
            if path := row.get(field):
                downloads[path] = base64.b64encode((folder / path).read_bytes()).decode("ascii")
    data = json.dumps(dict(catalog, downloads=downloads), ensure_ascii=False, separators=(",", ":"))
    template = (ROOT / "tools" / "listen.html").read_text(encoding="utf8")
    return template.replace("__LIBRARY__", data.replace("<", "\\u003c"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "destination", type=pathlib.Path, help="A NEW directory for WAVs, scores and HTML"
    )
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument(
        "--styles", action="store_true", help="Compare all generated four-bar loops by style"
    )
    mode.add_argument(
        "--featured", action="store_true", help="Seven new cues and fifteen selected sounds"
    )
    args = parser.parse_args()
    build(args.destination, invoke(["catalog"]), args.featured, args.styles)

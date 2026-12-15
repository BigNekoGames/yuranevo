"""Write the Japanese sound index to stdout from the built engine."""

import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / ("lac.exe" if os.name == "nt" else "lac")
CATEGORIES = {
    "instrument": "固定の有音程楽器",
    "patch": "編集できるシンセ",
    "drum": "打楽器",
}
FAMILIES = {
    "keys": "鍵盤",
    "mallet": "打鍵・打弦",
    "plucked": "撥弦",
    "bass": "ベース",
    "bowed": "弓弦",
    "wind": "管・リード",
    "synth": "電子音",
    "voice": "合成声",
    "drums": "打楽器",
    "lead": "リード",
    "pad": "パッド",
    "pluck": "プラック",
    "bell": "ベル",
    "motion": "リズム変調",
    "choir": "合唱",
    "ensemble": "アンサンブル",
    "folk": "伝統楽器風",
    "texture": "質感",
    "effect": "効果音",
    "scene": "環境音",
}


def sound_map(sounds):
    lines = [
        f"# 音色一覧 · {len(sounds)}音色",
        "",
        "名前から探すには `lac sounds 笛` または `lac sounds wind` を使います。"
        "1つ聴くなら `lac audition ney -o sample.wav`。楽器名は合成で目指した響きの目安です。",
        "",
        "| 種類 | 楽譜の指定例 |",
        "|---|---|",
        '| 固定楽器 | `"instrument":"ney"` |',
        '| シンセ | `"instrument":"synth","patch":"blue_neon"` |',
        '| 打楽器 | `"instrument":"udu"`、音高は `"x"` |',
        "",
        "番号は外部 MIDI 向けの標準出力先です。有音程楽器はプログラム番号（0始まり）、"
        "打楽器はチャンネル10のキーです。複数の音色が同じ番号を使う場合があります。"
        "読み戻した音色を確認してください。[MIDI の扱い](compose.md)も参照してください。",
        "",
        "音符ごとの対応項目は `lac catalog` の `instruments[].expression` にあります。"
        "シンセは共通で `synth` の項目を使います。[演奏表現](expression.md) · [パッチ編集](synth.md)",
    ]
    for kind, title in CATEGORIES.items():
        group = [s for s in sounds if s["kind"] == kind]
        lines.extend(["", f"## {title} · {len(group)}"])
        for family in dict.fromkeys(s["family"] for s in group):
            items = [s for s in group if s["family"] == family]
            if kind != "drum":
                lines.extend(["", f"### {FAMILIES[family]} · {family} · {len(items)}"])
            lines.extend(["", "| 音色 | ID | MIDI |", "|---|---|---:|"])
            field = "midi_key" if kind == "drum" else "gm_program_0"
            for row in items:
                lines.append(f"| {row['label_ja']} | `{row['id']}` | {row[field]} |")
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    sounds = json.loads(subprocess.check_output([EXE, "sounds"]))["sounds"]
    sys.stdout.buffer.write(sound_map(sounds).encode("utf-8"))

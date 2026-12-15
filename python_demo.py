"""Run with Python 3.10+ after building lac. Each take gets its own folder."""

import tempfile
from pathlib import Path

from yuranevo import Song


def pavilion() -> Song:
    """Eight bars for shakuhachi, koto and a small jazz ensemble."""
    song = Song(title="Pavilion at Dusk", bpm=108, seed=27, swing=0.55, humanize_ms=6)
    song.add(
        "tines",
        pattern="comp",
        gain_db=-6,
        pan=-0.22,
        chords=["Dm9", "G13", "Cmaj7", "Am7", "Dm9", "G7", "Em7", "Dm9"],
    )
    song.add("upright", pattern="walk", gain_db=-3)
    song.add("drums", pattern="jazz")
    song.add("koto", pattern="arp", octave=4, pan=0.34, gain_db=-9, room=0.32)
    song.add(
        "shakuhachi",
        id="lead",
        room=0.38,
        delay=0.09,
        notes=[
            [0.5, "A4", 0.5],
            [1, "D5", 1.45, 0.79, "normal", "scoop"],
            [2.5, "E5", 0.5],
            [3, "F5", 1.5],
            [4.5, "E5", 0.5],
            [5, "D5", 1.45],
            [7, "A4", 0.5],
            [8, "G4", 1.5],
            [9.5, "A4", 0.5],
            [10, "C5", 1.3],
            [11.5, "E5", 1],
            [12.5, "D5", 0.5],
            [13, "C5", 1],
            [14, "A4", 1.4, 0.64],
            [16.5, "A4", 0.5],
            [17, "D5", 1.45, 0.82, "normal", "scoop"],
            [18.5, "E5", 0.5],
            [19, "A5", 1.4],
            [20.5, "G5", 0.5],
            [21, "E5", 1.45],
            [22.5, "D5", 0.5],
            [24, "G5", 1],
            [25, "E5", 0.5],
            [25.5, "D5", 0.5],
            [26, "A4", 1.5],
            [28, "D5", 3, 0.7, "tenuto"],
        ],
    )
    return song


def main() -> None:
    song = pavilion()
    summary = song.validate()
    root = Path("out")
    root.mkdir(exist_ok=True)
    take = Path(tempfile.mkdtemp(dir=root, prefix="pavilion-"))
    song.save(take / "score.json")
    song.midi(take / "notes.mid")
    result = song.render(take / "pavilion.wav")
    print(f"{summary['parts']} parts, {result['seconds']:.2f} seconds")
    print(take.resolve())


if __name__ == "__main__":
    main()

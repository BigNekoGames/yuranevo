"""Tempo is integrated once for notes, automation, WAV, MIDI and fitting."""

import wave

from common import Case, song


def timeline(**changes):
    source = song(beats=12, tail=0, tempo=[[4, 120], [8, 60], [10, 120, "step"]],
                  meter=[[0, 4, 4], [4, 7, 8], [7.5, 3, 4]])
    return dict(source, **changes)


class Conductor(Case):
    def test_integral_and_fit(self):
        source = timeline()
        # 4 at 120, 4 at mean period .75, 2 at 60, 2 at 120.
        rendered = self.render(source)
        self.assertEqual(rendered["frames"], 8 * 48000)
        with wave.open(str(self.dir / "out.wav")) as f:
            self.assertEqual(f.getnframes(), 8 * 48000)
        expanded = self.cli("arrange", "-", score=source)["score"]
        for key in ("tempo", "meter"):
            self.assertEqual(expanded[key], source[key])
        fit = self.cli("fit", "-", "--seconds", "4", score=source)
        self.assertEqual(fit["frames"], 4 * 48000)
        self.assertEqual(fit["score"]["bpm"], 240)
        self.assertEqual(fit["score"]["tempo"], [[4, 240], [8, 120], [10, 240, "step"]])
        self.cli("fit", "-", "--seconds", "1", score=source, code=3)

    def test_midi_map_and_onset(self):
        source = timeline(parts=[{"id": "lead", "instrument": "piano", "notes": [[8, 60, 1]]}])
        self.cli("midi", "-", "-o", "song.mid", score=source)
        data = (self.dir / "song.mid").read_bytes()
        self.assertIn(bytes([255, 88, 4, 7, 3, 24, 8]), data)
        self.assertGreater(data.count(bytes([255, 81, 3])), 12)
        back = self.cli("import", "song.mid")
        self.assertAlmostEqual(back["score"]["parts"][0]["notes"][0][0] * 60 / back["bpm"], 5, delta=.002)
        self.render(source)
        with wave.open(str(self.dir / "out.wav")) as wav:
            # Dither may move silence by one LSB.
            wav.setpos(wav.getframerate() * 5 - 1000)
            samples = wav.readframes(2000)
            peak = lambda raw: max(abs(int.from_bytes(raw[i:i+3], "little", signed=True))
                                   for i in range(0, len(raw), 3))
            self.assertLessEqual(peak(samples[:6000]), 2)
            self.assertGreater(peak(samples[6000:]), 1000)

    def test_variable_bar_selection(self):
        request = dict(score=timeline(), action="regenerate", bars=[2, 3])
        result = self.cli("revise", "-", score=request)
        self.assertEqual(result["revision"]["beats"], [4, 10.5])
        self.assertEqual(result["revision"]["seconds"], [2, 7.25])
        for style, meter in (("waltz", [0, 3, 4]), ("sand", [0, 7, 8]), ("odd", [0, 5, 4])):
            with self.subTest(style=style):
                data = self.cli("compose", "-", score={"version":1, "style":style})["score"]
                self.assertEqual(data["meter"], [meter])
                self.assertEqual(self.cli("diagnose", "-", score=data)["bars"], 8)

    def test_invalid_maps(self):
        for bad in (dict(tempo=[[0, 90]]), dict(tempo=[[2, 130], [2, 120]]),
                    dict(tempo=[[2, 110, "fast"]]), dict(tempo=[[13, 80]]),
                    dict(meter=[[1, 4, 4]]), dict(meter=[[0, 3, 3]]),
                    dict(meter=[[0, 3, 4], [4, 4, 4]]), dict(meter=[])):
            with self.subTest(data=bad):
                err = self.cli("validate", "-", score=timeline(**bad), code=3)["error"]
                self.assertTrue(err["path"].startswith("/" + next(iter(bad))))
        self.cli("validate", "-", score=song(beats=400, tempo=[[1, 30]]), code=3)

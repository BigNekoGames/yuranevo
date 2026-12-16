"""Exercise the acoustic model on rendered audio, without external recordings."""

import math
from common import Case, pcm, song


REGISTERS = {
    "violin": 67, "strings": 62, "viola": 55, "cello": 48, "contrabass": 40,
    "horn": 45, "trumpet": 62, "muted_trumpet": 65, "trombone": 50, "tuba": 34,
    "flute": 72, "oboe": 64, "bassoon": 48, "clarinet": 60,
}


def rms(samples):
    return math.sqrt(sum(s * s for s in samples) / len(samples))


class Acoustic(Case):
    def note(self, instrument, midi, velocity, seed):
        part = dict(id="dry", instrument=instrument, room=0, delay=0,
                    notes=[[0, midi, 2.75, velocity]])
        name = f"{instrument}-{midi}-{seed}-{velocity}.wav"
        self.render(song(performance="acoustic", beats=3, seed=seed, parts=[part]), name)
        rate, left, _ = pcm(self.dir / name)
        return left, rate

    def test_velocity_shapes_violin_onset(self):
        # Compare the front of each note to its own sustained level.
        def attack(velocity, seed):
            x, rate = self.note("violin", 67, velocity, seed)
            return rms(x[rate // 20:rate // 10]) / rms(x[rate // 2:rate])

        for seed in (1, 123):
            self.assertLess(attack(.42, seed), .55 * attack(.88, seed))

    def test_brass_pressure_changes_colour(self):
        # First differences emphasise upper partials. This ratio is
        # independent of the output gain, including peak normalisation.
        def brightness(velocity):
            x, rate = self.note("trumpet", 62, velocity, 71)
            x = x[rate // 2:rate]
            return rms([b - a for a, b in zip(x, x[1:])]) / rms(x)

        self.assertGreater(brightness(.88), brightness(.42) * 1.15)

    def test_soft_short_notes_and_register_changes(self):
        for i, (instrument, root) in enumerate(REGISTERS.items()):
            with self.subTest(instrument=instrument):
                part = dict(id="solo", instrument=instrument, room=0, delay=0,
                            notes=[[0, root, .12, .35], [.6, root + 12, .58, .65],
                                   [1.2, root + 19, .66, .91, "tenuto"]])
                sr = (44100, 48000, 96000)[i % 3]
                doc = song(sample_rate=sr, performance="acoustic", parts=[part])
                name = instrument + ".wav"
                report = self.render(doc, name)
                self.assertEqual(report["metrics"]["clipped"], 0)
                rate, left, right = pcm(self.dir / name)
                self.assertEqual(rate, sr)
                for x in (left, right):
                    self.assertGreater(rms(x[:sr // 16]), 1000)
                    self.assertGreater(rms(x[7 * sr // 10:9 * sr // 10]), 1000)
                    self.assertEqual((x[0], x[-1]), (0, 0))

    def test_brass_noise_is_reproducible(self):
        for instrument in ("horn", "muted_trumpet", "tuba"):
            n = REGISTERS[instrument]
            part = dict(id="solo", instrument=instrument, notes=[[0, n, 1.8, .8]])
            doc = song(performance="acoustic", parts=[part], seed=473)
            data = []
            for i in range(2):
                name = f"{instrument}-{i}.wav"
                self.render(doc, name)
                data.append((self.dir / name).read_bytes())
            self.assertEqual(data[0], data[1])

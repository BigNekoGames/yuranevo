"""Audio regressions for the extended acoustic responses."""

import json
from common import Case, ROOT, pcm, song
from test_audio import rms


PITCHED = """
piano bright_grand saloon_piano harpsichord pipe_organ flute_stop portative
nylon steel_guitar harp pizzicato upright
shakuhachi recorder piccolo ocarina tenor_sax harmonica
kalimba balafon glockenspiel marimba vibes xylophone tubular_bell glass_harp log_drum agogo timpani
""".split()

DRUMS = """
concert_kick high_bongo low_bongo mute_conga open_conga low_conga darbuka frame_drum snare rack_tom floor_tom cajon
cabasa clap crash claves cowbell hat open_hat shaker tambourine triangle_open triangle_mute vibraslap wood_low wood_high agogo_high agogo_low guiro_long
""".split()


class Response(Case):
    def test_all_responses_render_short_notes(self):
        for i, name in enumerate(PITCHED + DRUMS):
            with self.subTest(name=name):
                key = "x" if name in DRUMS else 64
                part = dict(id="one", instrument=name, room=0, delay=0,
                            notes=[[0, key, .09, .35], [.2, key, .72, .91]])
                doc = song(beats=1, performance="acoustic", tail=.1,
                           sample_rate=(44100, 48000, 96000)[i % 3], parts=[part])
                metrics = self.render(doc, name + ".wav")["metrics"]
                self.assertEqual(metrics["clipped"], 0)
                self.assertGreater(metrics["rms"], .0002)
                self.assertLessEqual(metrics["peak"], .795)

    def test_unrelated_struck_voices_keep_their_attack(self):
        for instrument in ("music_box", "handpan", "temple_bell", "steel_pan"):
            with self.subTest(instrument=instrument):
                part = dict(id="test", instrument=instrument, notes=[[0, 66, 1.5, .73]])
                data = []
                for mode in ("live", "acoustic"):
                    wav = instrument + "-" + mode + ".wav"
                    self.render(song(performance=mode, parts=[part]), wav)
                    data.append((self.dir / wav).read_bytes())
                self.assertEqual(data[0], data[1])

    def test_bar_and_tine_decay(self):
        for name in ("kalimba", "balafon", "log_drum"):
            with self.subTest(name=name):
                part = dict(id="one", instrument=name, room=0, delay=0, notes=[[0, 64, 1.95]])
                ratios = {}
                for mode in ("acoustic", "live"):
                    wav = name + mode + ".wav"
                    self.render(song(parts=[part], performance=mode), wav)
                    rate, x, _ = pcm(self.dir / wav)
                    ratios[mode] = rms(x[rate // 4:rate // 2]) / rms(x[:rate // 10])
                self.assertLess(ratios["acoustic"], .85 * ratios["live"])

    def test_velocity_changes_guitar_spectrum(self):
        def brightness(velocity, name):
            part = dict(id="test", instrument=name, room=0, delay=0,
                        notes=[[0, 45, 1.9, velocity]])
            wav = f"{name}-{velocity}.wav"
            self.render(song(parts=[part], performance="acoustic"), wav)
            rate, x, _ = pcm(self.dir / wav)
            x = x[:rate // 5]
            return rms([b - a for a, b in zip(x, x[1:])]) / rms(x)

        for guitar in ("nylon", "steel_guitar"):
            with self.subTest(guitar=guitar):
                self.assertGreater(brightness(.86, guitar), brightness(.45, guitar))

    def test_guide_example_and_overlapping_chords(self):
        text = (ROOT / "docs" / "world.md").read_text(encoding="utf-8")
        doc = json.loads(text.split("### さらに58音色")[1].split("```json")[1].split("```")[0])
        doc["parts"].append(dict(id="keys", instrument="piano", notes=[
            [0, 48, 3, .63], [0, 55, 3, .72], [1.125, 63, 2, .57], [2.5, 70, 1.05, .78]
        ]))
        for wav in ("first.wav", "second.wav"):
            self.assertEqual(self.render(doc, wav)["metrics"]["clipped"], 0)
        self.assertEqual((self.dir / "first.wav").read_bytes(), (self.dir / "second.wav").read_bytes())

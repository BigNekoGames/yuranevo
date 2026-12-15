"""Measure decoded 24-bit samples, without reading the engine's audio buffers."""

import math
import wave
from common import Case, ROOT, pcm, song, synth

FULL = 1 << 23


def rms(xs):
    return math.sqrt(sum(s * s for s in xs) / len(xs))


def crossing_hz(samples, rate):
    rising = [i for i in range(1, len(samples)) if samples[i - 1] <= 0 < samples[i]]
    return (len(rising) - 1) * rate / (rising[-1] - rising[0])


class Audio(Case):
    def test_pcm_duration_guard_and_endpoints(self):
        for sr in (44100, 48000, 96000):
            name = f"{sr}.wav"
            reply = self.render(song(sample_rate=sr, bpm=119.3, tail=0.177), name)
            rate, left, right = pcm(self.dir / name)
            self.assertEqual(sr, rate)
            self.assertEqual(len(left), round((120 / 119.3 + 0.177) * sr))
            self.assertEqual(reply["frames"], len(left))
            self.assertEqual((self.dir / name).stat().st_size, 44 + len(left) * 6)
            self.assertNotEqual(left, right)
            for channel in (left, right):
                self.assertEqual((channel[0], channel[-1]), (0, 0))
                self.assertLess(max(map(abs, channel)) / FULL, 0.794329)
                self.assertGreater(rms(channel) / FULL, 0.005)
                self.assertLess(abs(sum(channel) / len(channel)) / FULL, 0.001)
            self.assertEqual(reply["metrics"]["clipped"], 0)
            self.assertAlmostEqual(
                max(map(abs, left + right)) / FULL, reply["metrics"]["peak"], places=5
            )

    def test_pitch_reference_and_tuning(self):
        for i, (a4, offset) in enumerate([(440, 0), (442, -20), (415, 43)]):
            cents = [0] * 12
            cents[9] = offset
            name = f"pitch{i}.wav"
            self.render(song(parts=[synth()], a4=a4, tuning_cents=cents), name)
            sr, x, _ = pcm(self.dir / name)
            hz = crossing_hz(x[2400:32000], sr)
            self.assertAlmostEqual(hz, a4 * 2 ** (offset / 1200), delta=0.08)

    def test_drive_zero_preserves_a_sine(self):
        # Project a steady half-second window onto exactly 220 cycles. Any
        # energy left after subtracting the fitted tone is distortion + noise.
        self.render(song(parts=[synth()]))
        rate, samples, _ = pcm(self.dir / "out.wav")
        steady = samples[rate // 5 : rate * 7 // 10]
        angle = math.tau * 440 / rate
        si = [math.sin(angle * i) for i in range(len(steady))]
        co = [math.cos(angle * i) for i in range(len(steady))]
        a, b = [2 * sum(x * y for x, y in zip(steady, ref)) / len(steady) for ref in (si, co)]
        residual = [x - a * s - b * c for x, s, c in zip(steady, si, co)]
        self.assertLess(rms(residual) / rms(steady), 1e-5)  # below -100 dB relative to the tone

    def test_clean_silence_and_short_note_transitions(self):
        part = synth(notes=[[0.5, "A4", 0.20], [1.1, "A4", 0.03], [1.62, "A4", 0.013]])
        part["patch"]["amp"].update(attack=0.045, release=0.036)
        self.render(song(parts=[part]))
        sr, x, _ = pcm(self.dir / "out.wav")
        self.assertEqual(max(map(abs, x[: sr // 4])), 0)
        self.assertLessEqual(max(map(abs, x[-sr // 10 :])), 1)
        self.assertLess(max(abs(b - a) for a, b in zip(x, x[1:])) / FULL, 0.07)
        self.assertLess(abs(sum(x) / len(x)) / FULL, 0.0001)

    def test_automation_pan_and_spectrum(self):
        p = synth(automation={"pan": [[0, -1], [0.6, -1], [0.9, 1], [1.5, 1]]})
        self.render(song(parts=[p]))
        sr, left, right = pcm(self.dir / "out.wav")
        self.assertGreater(rms(left[3400:12700]), 1000 * rms(right[3400:12700]))
        self.assertGreater(rms(right[26800:33000]), 1000 * rms(left[26800:33000]))
        part = synth(
            patch={"preset": "init", "filter": {"key": 0, "env": 0, "resonance": 0.1}},
            automation={"cutoff": [[0, 250], [0.5, 250], [1, 9700], [1.5, 9700]]},
        )
        self.render(song(parts=[part]), "filter.wav")
        _, x, _ = pcm(self.dir / "filter.wav")

        def brightness(y):
            return rms([a - b for a, b in zip(y, y[1:])]) / rms(y)

        self.assertGreater(brightness(x[25500:33000]), 1.4 * brightness(x[2400:9600]))

    def test_stems_sum_after_quantization(self):
        doc = song(
            parts=[
                synth(pan=-0.65, room=0.4, delay=0.31),
                {"id": "rim", "instrument": "rim", "pattern": "offbeat", "pan": 0.51},
                {
                    "id": "keys",
                    "instrument": "nylon",
                    "notes": [[0.25, "D4", 0.47], [1.11, "C4", 0.65]],
                },
            ]
        )
        result = self.render(doc, "mix.wav", "--stems", "parts")
        self.assertEqual([s["part"] for s in result["stems"]], ["solo", "rim", "keys"])
        mix = pcm(self.dir / "mix.wav")
        parts = [pcm(self.dir / x["file"]) for x in result["stems"]]
        for ch in [1, 2]:
            self.assertTrue(all(len(p[ch]) == len(mix[ch]) for p in parts))
            residual = max(abs(m - sum(layer)) for m, *layer in zip(mix[ch], *(p[ch] for p in parts)))
            self.assertLessEqual(residual, 6)  # four independent <=1.5-LSB errors

    def test_loop_matches_middle_of_long_render(self):
        # Fixed oscillator phase makes a repeated reference independent of RNG.
        p = synth(notes=[[1.5, "C4", 0.5]], room=0.26, delay=0.2)
        p["patch"]["amp"]["release"] = 0.51
        loop = song(parts=[p], loop=True, tail=0)
        one = self.render(loop, "loop.wav")
        self.assertEqual(one["frames"], 48000)
        _, x, _ = pcm(self.dir / "loop.wav")
        self.assertGreater(rms(x[:1200]), 0.005 * FULL)
        p["cycle"] = 2
        many = self.render(song(parts=[p], beats=20), "many.wav")
        with wave.open(str(self.dir / "many.wav"), "rb") as f:
            f.setpos(48000 * 8)
            data = f.readframes(48000)
        reference = [
            int.from_bytes(data[i : i + 3], "little", signed=True) for i in range(0, len(data), 6)
        ]
        scale = one["metrics"]["gain"] / many["metrics"]["gain"]
        err = max(abs(a - b * scale) for a, b in zip(x, reference))
        self.assertLess(err, 6)
        self.assertLess(abs(x[-1] - x[0]), 0.032 * FULL)

    def test_thread_count_and_arrangement_are_transparent(self):
        path = ROOT / "examples" / "sketch.json"
        self.cli("arrange", path, "-o", "flat.json")
        self.cli("render", path, "-o", "a.wav", "--jobs", "1")
        self.cli("render", "flat.json", "-o", "b.wav", "--jobs", "4", "--stems", "stems")
        self.assertEqual((self.dir / "a.wav").read_bytes(), (self.dir / "b.wav").read_bytes())

    def test_all_timbres_are_audible_and_finite(self):
        catalog = self.cli("catalog")
        voices = [(s, None) for s in catalog["instruments"] if s["id"] != "synth"]
        synth_info = next(s for s in catalog["instruments"] if s["id"] == "synth")
        voices.extend((synth_info, name) for name in catalog["synth"]["presets"])
        for spec, preset in voices:
            with self.subTest(sound=preset or spec["id"]):
                p = {
                    "id": "note",
                    "instrument": spec["id"],
                    "notes": [[0, "x" if spec["drum"] else 60, 0.8, 0.88]],
                }
                if preset:
                    p["patch"] = preset
                name = (preset or spec["id"]) + ".wav"
                self.render(song(parts=[p], beats=1, tail=0.14), name)
                _, x, y = pcm(self.dir / name)
                self.assertGreater(rms(x + y) / FULL, 0.0005)
                self.assertLess(max(map(abs, x + y)) / FULL, 0.794329)

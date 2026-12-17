"""Regression checks for player state, articulation and shared resonance."""

import json
import math
from common import Case, ROOT, pcm, song, synth


def rms(xs):
    return math.sqrt(sum(x * x for x in xs) / len(xs))


def solo(instrument, notes):
    return dict(id="test", instrument=instrument, notes=notes, room=0, delay=0)


class Expressive(Case):
    def audio(self, name, part, mode="expressive", **kwargs):
        wav = name + ".wav"
        result = self.render(song(parts=[part], performance=mode, **kwargs), wav)
        self.assertEqual(result["metrics"]["clipped"], 0)
        return pcm(self.dir / wav)[1]

    def test_mode_round_trip_and_schema(self):
        brief = dict(version=1, performance="expressive", seed=9, bars=4, style="jazz")
        score = self.cli("compose", "-", score=brief)["score"]
        self.assertEqual(score["performance"], "expressive")
        expanded = self.cli("arrange", "-", score=score)["score"]
        self.assertEqual(expanded["performance"], "expressive")
        schema = json.loads((ROOT / "schema/score.v1.schema.json").read_bytes())
        self.assertEqual(schema["$defs"]["score"]["properties"]["performance"]["enum"],
                         self.cli("styles")["performances"])
        self.cli("validate", "-", score=expanded)

    def test_loop_matches_workers_buffer_and_stems(self):
        # Odd count, same-note retriggers across a seam, simultaneous notes.
        a = solo("nylon", [[0, 60, .7], [0, 64, .4], [.27, 60, .53], [.64, 60, .31]])
        b = dict(solo("low_bongo", [[0, "x", .11], [.4, "x", .29]]), id="percussion")
        doc = song(performance="expressive", parts=[a, b], loop=True, bpm=117,
                   beats=1, tail=0, sample_rate=44100)
        for jobs, limit in [(1, 0), (2, 4)]:
            folder = "pass" + str(jobs)
            args = ["--jobs", str(jobs), "--stems", folder]
            if limit:
                args += ["--buffer-mib", str(limit)]
            result = self.render(doc, folder + ".wav", *args)
            self.assertEqual(result["metrics"]["clipped"], 0)
            self.assertLess(result["metrics"]["boundary_step"], .06)
        self.assertEqual((self.dir / "pass1.wav").read_bytes(), (self.dir / "pass2.wav").read_bytes())
        for file in (self.dir / "pass1").glob("*.wav"):
            self.assertEqual(file.read_bytes(), (self.dir / "pass2" / file.name).read_bytes())

    def test_bow_and_air_connect_only_across_a_short_gap(self):
        # Use the same silent preceding note and seed to isolate response
        # to the gap. Compare early energy relative to the sustained sound.
        for instrument in ("violin", "flute", "clarinet", "horn"):
            def onset(length, art):
                part = solo(instrument, [[0, 65, length, .59, "normal", {"pressure": [[0, 0]]}],
                                         [1, 67, .94, .62, art]])
                x = self.audio(f"{instrument}-{length}-{art}", part)[24000:]
                return rms(x[:1700]) / rms(x[11000:17000])
            self.assertGreater(onset(1, "normal"), 1.06 * onset(.55, "normal"), instrument)
            self.assertAlmostEqual(onset(1, "accent"), onset(.55, "accent"), places=5)

    def test_hard_contact_adds_detail_without_brightening_every_note(self):
        # RMS first difference relative to RMS level is sensitive to upper
        # partials even when renders are normalized to different gains.
        def detail(inst, key, velocity, mode):
            part = solo(inst, [[0, key, .94, velocity]])
            x = self.audio(f"{inst}-{key}-{velocity}-{mode}", part, mode)[:4800]
            return rms([a - b for a, b in zip(x, x[1:])]) / rms(x)

        for inst in ("piano", "nylon"):
            for key in (60, 64):
                self.assertGreater(detail(inst, key, .75, "expressive"),
                                   1.05 * detail(inst, key, .75, "acoustic"))
        soft = detail("piano", 48, .42, "expressive")
        self.assertLess(soft, 1.10 * detail("piano", 48, .42, "acoustic"))
        self.assertGreater(detail("piano", 48, .86, "expressive"), 1.7 * soft)

    def test_repeated_contacts_change_balance_and_replay(self):
        # With equal note spacing, contact details should change even when
        # no timing/velocity jitter or effects were requested.
        for name, key in [("marimba", 64), ("piano", 64), ("snare", "x"), ("nylon", 57)]:
            part = solo(name, [[.25 * i, key, .12, .69] for i in range(8)])
            signal = self.audio(name, part)
            hits = [rms(signal[i*6000+50:i*6000+1350]) for i in range(8)]
            self.assertGreater(max(hits) / min(hits), 1.04, name)
            self.assertEqual(signal, self.audio(name + "-again", part))
            self.assertNotEqual(signal, self.audio(name + "-seed", part, seed=777))

    def test_recovery_uses_elapsed_time_and_same_pitch(self):
        # The first, silent strike leaves a key history without audio.
        # Other pitches and fully rested keys must have the same attack.
        def attack(first, at):
            p = solo("marimba", [[at, first, .07, .62, "normal", {"pressure": [[0, 0]]}],
                                 [1.5, 62, .3, .65]])
            return self.audio(f"key-{first}-{at}", p, tempo=[[1, 99], [2, 130]])
        self.assertEqual(attack(62, 0), attack(67, 1.3))
        self.assertNotEqual(attack(62, 0.05), attack(62, 1.3))

    def test_example_and_chord_repetitions(self):
        doc = json.loads((ROOT / "docs/touch.json").read_bytes())
        self.assertEqual(doc["performance"], "expressive")
        result = self.render(doc)
        self.assertEqual(result["metrics"]["clipped"], 0)
        self.assertEqual(result["events"], 42)

    def test_electronic_example(self):
        score = json.loads((ROOT / "docs/nightwire.json").read_bytes())
        self.assertEqual(score["performance"], "expressive")
        result = self.render(score)
        self.assertEqual(result["events"], 62)
        self.assertEqual(result["metrics"]["clipped"], 0)
        self.assertGreater(result["metrics"]["rms"], .02)

    def test_same_key_is_damped_but_another_pitch_is_not(self):
        def tail(second):
            # Silent key contact lifts no new signal. Only the corresponding
            # resonating string should be affected.
            p = solo("piano", [[0, 60, 1.95, .69], [.5, second, .15, .75, "normal",
                                                    {"pressure": [[0, 0]]}]])
            return rms(self.audio("key" + str(second), p)[22000:32000])
        self.assertLess(tail(60), .16 * tail(64))

    def test_body_ring_is_finite_and_silence_stays_silent(self):
        # Upright releases after 0.26 s. The body should still be moving
        # just beyond that point, and then die out on its own.
        instrument = solo("upright", [[0, 40, .4, .67]])
        x = self.audio("body", instrument, beats=3)
        self.assertGreater(rms(x[23040:25100]), 5)
        self.assertLess(rms(x[62000:68000]), 2)
        silent = solo("upright", [[0, 40, .4, .67, "normal", {"pressure": [[0, 0]]}]])
        result = self.cli("render", "-", "-o", "silent.wav", code=3,
                          score=song(parts=[silent], performance="expressive"))
        self.assertEqual(result["error"]["code"], "silence")
        self.assertFalse((self.dir / "silent.wav").exists())

    def test_articulation_changes_contact_and_decay(self):
        for inst in ("vibes", "nylon", "glockenspiel", "piano"):
            def envelope(art):
                x = self.audio(inst + art, solo(inst, [[0, 62, .9, .68, art]]))
                return rms(x[11500:15000]) / rms(x[100:1700])
            tenuto = envelope("tenuto")
            self.assertGreater(tenuto, envelope("accent"), inst)
            self.assertLess(envelope("mute"), .55 * envelope("normal"), inst)
            self.assertLess(envelope("short"), tenuto, inst)

    def test_electronic_voices_keep_legacy_modes_and_replay_expressive(self):
        # These sources have no acoustic body. The three earlier modes
        # remain interchangeable. Only Expressive should change the attack.
        parts = [synth()] + [solo(name, [[0, 55, .4], [.32, 55, .9, .75]])
                             for name in ("pad", "lead", "pulse", "sub",
                                          "vox_solo", "vox_machine", "vox_air")]
        for part in parts:
            name = part["instrument"]
            old = self.audio(name + "-old", part, "acoustic")
            for mode in ("classic", "live"):
                self.assertEqual(old, self.audio(name + mode, part, mode))
            new = self.audio(name + "-new", part)
            self.assertNotEqual(old, new, name)
            self.assertEqual(new, self.audio(name + "-again", part))

    def test_named_patch_matches_expanded_settings(self):
        bank = self.cli("catalog")["synth"]["presets"]
        for name in ("init", "atlas_pad", "choir"):
            part = dict(solo("synth", [[0, 50, .3], [.28, 50, 1.5, .79, "accent"]]), patch=name)
            self.assertEqual(self.audio(name, part),
                             self.audio(name + "-expanded", dict(part, patch=bank[name])))

    def test_expressive_patch_keeps_silence_and_mono_sub(self):
        silent = synth(notes=[[0, 60, 1, .8, "accent", {"pressure": [[0, 0]]}]])
        result = self.cli("render", "-", "-o", "silent-synth.wav", code=3,
                          score=song(parts=[silent], performance="expressive"))
        self.assertEqual(result["error"]["code"], "silence")
        sub = solo("sub", [[0, 36, 1.9, .84]])
        self.audio("mono", sub)
        _, left, right = pcm(self.dir / "mono.wav")
        self.assertLessEqual(max(abs(a - b) for a, b in zip(left, right)), 2)

    def test_vowel_connection_and_consonant_colour(self):
        def vowel(gate, phone):
            quiet = [0, 58, gate, .58, "normal", {"pressure": [[0, 0]]}]
            next_note = [1, 60, .99, .68, "normal", {"phones": [[0, phone]]}]
            return self.audio(f"vocal-{gate}-{phone}", solo("vox_solo", [quiet, next_note]))[24000:]
        joined, separate = vowel(1, "a"), vowel(.5, "a")
        self.assertGreater(rms(joined[:800]), 1.25 * rms(separate[:800]))
        def edge(x):
            signal = x[4500:14500]
            return rms([b - a for a, b in zip(signal, signal[1:])]) / rms(signal)
        self.assertGreater(edge(vowel(.5, "s")), 1.8 * edge(separate))

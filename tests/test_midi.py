"""Small, original SMF byte sequences exercise both directions independently."""

import struct

from common import Case, song


def smf(*tracks, ppq=96):
    head = b"MThd" + struct.pack(">IHHH", 6, int(len(tracks) > 1), len(tracks), ppq)
    for track in tracks:
        payload = bytes.fromhex(track + " 00 FF 2F 00")
        head += b"MTrk" + len(payload).to_bytes(4, "big") + payload
    return head


class MIDI(Case):
    def test_all_general_midi_addresses_import_and_reexport(self):
        # Stay below the 32-part limit while exercising every address in both directions.
        drums = {s["id"]: s["midi_key"] for s in self.cli("sounds")["sounds"] if s["kind"] == "drum"}

        def identity(p):
            return p["instrument"], p.get("patch"), p.get("program")

        for channel, begin, end in [(0, 0, 128), (9, 35, 82)]:
            for start in range(begin, end, 24):
                addresses = list(range(start, min(start + 24, end)))
                messages = []
                for address in addresses:
                    key = address if channel == 9 else 60
                    if channel == 0:
                        messages.append(f"00 C0 {address:02X}")
                    messages.append(f"00 9{channel} {key:02X} 60 18 8{channel} {key:02X} 00")
                result = self.cli("import", "-", score=smf(" ".join(messages)))
                self.assertEqual(result["midi"]["skipped_notes"], 0)
                parts = result["score"]["parts"]
                self.assertEqual(len(parts), len(addresses))
                if channel == 0:
                    self.assertEqual([part["program"] for part in parts], addresses)
                else:
                    self.assertEqual([drums[part["instrument"]] for part in parts], addresses)
                # A melodic MIDI export needs a distinct channel per part.
                for offset in range(0, len(parts), 15):
                    take = dict(result["score"], parts=parts[offset : offset + 15])
                    name = f"gm-{channel}-{start}-{offset}.mid"
                    self.cli("midi", "-", "-o", name, score=take)
                    again = self.cli("import", name)
                    self.assertEqual(again["midi"]["skipped_notes"], 0)
                    self.assertEqual(
                        list(map(identity, again["score"]["parts"])), list(map(identity, take["parts"]))
                    )

    def test_type_zero_running_status_pedal_and_drum(self):
        data = smf(
            "00 C0 44 00 B0 40 7F 00 90 3C 70 30 3C 00 00 40 50 30 40 00 "
            "60 B0 40 00 00 99 3C 40 18 89 3C 00"
        )
        result = self.cli("import", "-", score=data)
        self.assertEqual(result["midi"]["format"], 0)
        wind, drum = result["score"]["parts"]
        self.assertEqual(wind["instrument"], "oboe")
        self.assertEqual(wind["program"], 68)
        self.assertEqual([n[2] for n in wind["notes"]], [2, 1.5])
        self.assertEqual(drum["instrument"], "high_bongo")
        self.assertEqual(drum["notes"][0][:3], [2, "x", 0.25])

    def test_type_one_cross_track_tempo_and_pan(self):
        tempo = "00 FF 51 03 07 A1 20 60 FF 51 03 0F 42 40"
        notes = "00 B0 0A 00 00 90 45 7F 81 40 80 45 00"
        score = self.cli("import", "-", score=smf(tempo, notes))["score"]
        self.assertEqual(score["bpm"], 120)
        self.assertAlmostEqual(score["beats"], 3)
        piano = score["parts"][0]
        self.assertEqual(piano["pan"], -1)
        self.assertEqual(piano["notes"][0][:3], [0, 69, 3])

    def test_wheel_is_independent_for_chord_and_resets(self):
        part = {
            "id": "poly",
            "instrument": "violin",
            "program": 41,
            "notes": [
                [0, 60, 1, 0.7, "normal", {"bend": [[0, 100]]}],
                [0, 64, 1.5, 0.8, "normal", {"bend": [[0, -200]]}],
                [1, 67, 1, 0.8],
            ],
        }
        score = song(parts=[part])
        default = self.cli("midi", "-", "-o", "plain.mid", score=score)
        self.assertEqual(default["pitch_events"], 0)
        report = self.cli("midi", "-", "--bends", "-o", "wheel.mid", score=score)
        self.assertEqual(report["pitched_channels"], 2)
        self.assertEqual(report["pitch_events"], 4)
        data = (self.dir / "wheel.mid").read_bytes()
        self.assertIn(
            bytes.fromhex("B0 65 00 00 B0 64 00 00 B0 06 18 00 B0 26 00 00 B0 65 7F 00 B0 64 7F"), data
        )
        self.assertIn(bytes.fromhex("80 3C 00 00 E0 00 40 00 90 43"), data)
        result = self.cli("import", "wheel.mid")
        self.assertEqual(result["events"], 3)
        one, two = result["score"]["parts"]
        self.assertEqual(one["program"], 41)
        self.assertAlmostEqual(one["notes"][0][5]["bend"][0][1], 100, delta=0.16)
        self.assertAlmostEqual(two["notes"][0][5]["bend"][0][1], -200, delta=0.16)
        self.assertEqual(len(one["notes"][1]), 4)

    def test_tuning_and_gesture_do_not_change_note_key(self):
        p = {"id": "reed", "instrument": "oboe", "expression": "press", "notes": [[0, 69, 2]]}
        self.cli("midi", "-", "-o", "a.mid", "--bends", score=song(parts=[p], a4=442))
        result = self.cli("import", "a.mid")
        n = result["score"]["parts"][0]["notes"][0]
        self.assertEqual(n[1], 69)
        curve = n[5]["bend"]
        self.assertEqual(result["midi"]["resampled_bends"], 1)
        self.assertEqual(len(curve), 32)
        self.assertAlmostEqual(max(v for t, v in curve), 207.85, delta=0.16)

    def test_status_and_parser_bounds(self):
        good = smf("00 90 3C 40 60 80 3C 00")
        for bad in (
            good[:10],
            good[:-1],
            good + b"x",
            smf("00 3C 33"),
            smf("FF FF FF FF 00"),
            smf("00 FF 51 03 00 00 00"),
            smf("00 90 80 7F"),
            smf("00 F0 7F"),
            smf("", ppq=0),
        ):
            with self.subTest(prefix=bad[:16]):
                error = self.cli("import", "-", "-o", "bad.json", score=bad, code=3)["error"]
                self.assertEqual(error["code"], "midi_data")
                self.assertLessEqual(error["byte"], len(bad))
                self.assertFalse((self.dir / "bad.json").exists())

    def test_dense_bends_refuse_without_writing(self):
        score = song(
            parts=[
                {
                    "id": "wide",
                    "instrument": "piano",
                    "expression": "press",
                    "notes": [[0, 48 + k, 1] for k in range(16)],
                }
            ]
        )
        self.assertEqual(
            self.cli("midi", "-", "-o", "wide.mid", "--bends", score=score, code=3)["error"]["code"],
            "midi_limit",
        )
        self.assertFalse((self.dir / "wide.mid").exists())
        self.assertEqual(self.cli("midi", "-", "-o", "wide.mid", score=score)["pitched_channels"], 1)

    def test_percussion_channel_reserved_and_program_change(self):
        track = "00 C0 00 00 90 3C 40 60 80 3C 00 00 C0 50 00 90 3C 40 60 80 3C 00"
        imp = self.cli("import", "-", score=smf(track))["score"]
        self.assertEqual([p["instrument"] for p in imp["parts"]], ["piano", "pulse"])
        p = {
            "id": "keys",
            "instrument": "synth",
            "patch": "amber",
            "expression": "scoop",
            "notes": [[0, 46 + k, 1.5] for k in range(15)],
        }
        kit = {"id": "beat", "instrument": "kick", "notes": [[0, "x", 0.5]]}
        self.cli("midi", "-", "-o", "full.mid", "--bends", score=song(parts=[p, kit]))
        out = self.cli("import", "full.mid")["score"]
        self.assertEqual(len(out["parts"]), 16)
        self.assertEqual(out["parts"][9]["instrument"], "kick")
        self.assertTrue(all(part.get("program", 89) == 89 for part in out["parts"]))

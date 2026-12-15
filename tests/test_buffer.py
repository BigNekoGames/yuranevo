"""The optional bounce buffer must never change the audio or exceed its budget."""

from common import Case, song, synth


class BufferedRender(Case):
    def test_unaligned_final_block_matches_with_and_without_stems(self):
        piano = song()["parts"][0]
        lead = synth(expression="scoop", inserts=[{"type": "tremolo"}])
        doc = song(parts=[piano, lead], sample_rate=44100, bpm=111, loop=True, tail=0)
        ref = self.render(doc, "normal.wav", "--stems", "normal", "--jobs", "1")
        self.assertEqual(ref["buffered_bytes"], 0)
        self.assertNotEqual(ref["frames"] % 64, 0)
        for folder, limit, expected in [("low", "1", 0), ("fast", "3", ref["frames"] * 3 * 16)]:
            result = self.render(
                doc, folder + ".wav", "--stems", folder, "--buffer-mib", limit, "--jobs", "2"
            )
            self.assertEqual(result["buffered_bytes"], expected)
            self.assertEqual(result["metrics"], ref["metrics"])
            self.assertEqual(
                (self.dir / (folder + ".wav")).read_bytes(), (self.dir / "normal.wav").read_bytes()
            )
            for stem in (self.dir / "normal").glob("*.wav"):
                self.assertEqual((self.dir / folder / stem.name).read_bytes(), stem.read_bytes())
        mix = self.render(doc, "mix.wav", "--buffer-mib", "1")
        self.assertEqual(mix["buffered_bytes"], ref["frames"] * 16)
        self.assertEqual((self.dir / "mix.wav").read_bytes(), (self.dir / "normal.wav").read_bytes())

    def test_budget_includes_all_stereo_frames(self):
        # 65536 pairs of doubles fit exactly. One more frame must fall back.
        for n in [65536, 65537]:
            doc = song(tail=0, beats=n / 24000)
            result = self.render(doc, f"n{n}.wav", "--buffer-mib", "1")
            self.assertEqual(result["frames"], n)
            self.assertEqual(result["buffered_bytes"], 1048576 if n == 65536 else 0)

    def test_reject_bad_or_duplicate_limit(self):
        for args in (
            ["0"],
            ["65"],
            ["-1"],
            ["4x"],
            ["1.5"],
            ["999999999999"],
            ["8", "--buffer-mib", "2"],
        ):
            with self.subTest(args=args):
                e = self.cli(
                    "render", "-", "-o", "bad.wav", "--buffer-mib", *args, score=song(), code=2
                )
                self.assertEqual(e["error"]["code"], "usage")
                self.assertFalse((self.dir / "bad.wav").exists())

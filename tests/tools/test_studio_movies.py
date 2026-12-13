"""Cartridge-time indexing for transitions into editable local projects."""
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/studio"))
sys.path.insert(0, str(ROOT / "tools"))
from play import movie, projects


class Timing(unittest.TestCase):
    def setUp(self):
        self.tape = projects.playback(dict(stepsFrom="power-on", ready=2, steps=[
            {"frames": 3, "keys": "up+b", "solar": 0}, {"frames": 2, "solar": 232},
            {"frames": 1, "keys": "left"},
        ]))

    def test_cut_does_not_change_buttons_or_sunlight(self):
        operations = movie.record_commands(self.tape, 2, 1)
        self.assertEqual(operations[-9:], ["lux 0", "holdt UP+B 2", "record take.mp4", "holdt UP+B 1",
                                           "lux 232", "holdt NONE 2", "holdt LEFT 1", "holdt NONE 1", "stoprecord"])
        boundary = movie.record_commands(self.tape, 3, 0)
        self.assertEqual(boundary[-5:], ["lux 232", "record take.mp4", "holdt NONE 2", "holdt LEFT 1", "stoprecord"])
        for start, tail in [(-1, 0), (6, 0), (0, -1), (1, 601)]:
            with self.assertRaises(ValueError):
                movie.record_commands(self.tape, start, tail)
        with self.assertRaisesRegex(ValueError, "power-on"):
            movie.record_commands(dict(self.tape, stepsFrom="ready"), 0, 0)

    def test_one_poll_with_multiple_pictures_and_extra_tail(self):
        # The cut is at hardware frame 12. Two more pictures precede the next read.
        marker = movie.index([10, 11, 12, 15, 16, 17, 18], 12, 7, self.tape, 2, 1)
        self.assertEqual(marker["runs"], [[0, 3], [1, 3], [2, 3]])
        self.assertEqual(marker["total"], 6)
        self.assertEqual(marker["hz"], [262144, 4389])
        self.assertEqual(marker["ready"], 2)

    def test_reject_bad_capture(self):
        for reads in ([10, 11, 12, 13, 14], [10, 11, 12, 13, 14, 19],
                      [10, 11, 11, 12, 13, 14], [10, 11, 14, 13, 15, 16]):
            with self.assertRaises(ValueError):
                movie.index(reads, 12, 7, self.tape, 2, 0)


class Serving(unittest.TestCase):
    def test_seeking_and_suffix_ranges(self):
        self.assertEqual(movie.byte_range(100, None), (0, 99))
        self.assertEqual(movie.byte_range(100, "bytes=0-0"), (0, 0))
        self.assertEqual(movie.byte_range(100, "bytes=12-"), (12, 99))
        self.assertEqual(movie.byte_range(100, "bytes=-20"), (80, 99))
        self.assertEqual(movie.byte_range(100, "bytes=98-120"), (98, 99))
        for field in ["bytes=0-5,7-9", "bytes=-", "bytes=100-", "bytes=-0", "bytes=9-7", "frames=2-7"]:
            self.assertIsNone(movie.byte_range(100, field))

    def test_do_not_offer_old_recordings_or_symlinks(self):
        draft = {"save": "local.sav", "steps": [{"frames": 1}]}
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            save = root / "slot"
            save.write_bytes(b"day one")
            film = root / "tour.mp4"
            film.write_bytes(b"test")
            mark = dict(version=1, key="tour", stamp=movie.fingerprint(draft, save.read_bytes()), bytes=4)
            (root / "tour.json").write_text(json.dumps(mark))
            with mock.patch.object(movie, "MOVIES", root), mock.patch.object(movie, "saves", return_value={"local.sav": save}):
                self.assertEqual(movie.available("tour", draft), mark)
                self.assertIsNone(movie.available("tour", None))
                self.assertIsNone(movie.available("tour", dict(draft, steps=[])))
                save.write_bytes(b"day two")
                self.assertIsNone(movie.available("tour", draft))
                save.write_bytes(b"day one")
                film.rename(root / "asset")
                film.symlink_to(root / "asset")
                self.assertIsNone(movie.available("tour", draft))


if __name__ == "__main__":
    unittest.main()

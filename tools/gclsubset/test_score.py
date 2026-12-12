"""MP2K authoring, native track boundaries and image isolation."""
import os
from pathlib import Path
import shutil
import struct
import unittest

from tools.gclsubset import project, score
import m4a


def example(number=114):
    return dict(id=number, name="Turn", bpm=120, tracks=[
        dict(instrument="bell", pan=-9, notes="C4:12/80 r:12 | E4+G4:24"),
        dict(instrument="pluck", notes=[dict(at=0, pitch=48, length=26)]),
    ])


class Notation(unittest.TestCase):
    def test_names(self):
        for spelling, key in (("C-1", 0), ("C4", 60), ("F#5", 78), ("Gb5", 78), ("G9", 127)):
            self.assertEqual(score.pitch(spelling), key)
        for bad in ("H4", "Cb-1", "A9", True, 128, -1):
            with self.assertRaises(ValueError):
                score.pitch(bad)

    def test_chord(self):
        events, length = score.notes("F#4+A4:12/114 r:6 | D5", gate=75)
        self.assertEqual(length, 42)
        self.assertEqual(events, [score.Note(0, 66, 9, 114), score.Note(0, 69, 9, 114),
                                  score.Note(18, 74, 18, 96)])
        self.assertEqual(score.notes([dict(at=11, pitch="D4", length=7)], gate=1),
                         ([score.Note(11, 62, 7, 96)], 18))

    def test_malformed(self):
        for bad in ("r", "r:10/1", "A4:0", "A4/128", "C4+-:5", "D5:500", "C4 D4:0", [], [{}]):
            with self.assertRaises(ValueError, msg=repr(bad)):
                score.notes(bad)


ROM = Path(os.environ.get("BOKTAI3_ROM", project.ROOT / "baserom.gba"))


@unittest.skipUnless(ROM.is_file() and shutil.which("node"), "needs baserom.gba and node")
class Songs(unittest.TestCase):
    def test_slots(self):
        self.assertTrue({114, 115, 116} <= set(score.empty_ids()))
        self.assertNotIn(0, score.empty_ids())
        self.assertNotIn(53, score.empty_ids())
        for name in score.instruments():
            tone, _, wave = score._voice(name, project._bank().rom)
            self.assertEqual(len(tone), 12)
            self.assertIn(wave, score._sound().samples)

    def test_loop_pointer_and_boundaries(self):
        source = bytearray(project._bank().rom)
        source[project.FREE-project.ROM] = 42
        old = bytes(source)
        start = project.FREE + 4
        songs = [example(), dict(example(115), loop=True, player=12)]
        rom, report = score.rebuild(songs, source, free_start=start)
        self.assertEqual(source, old)
        self.assertEqual(report["changes"][0]["header"], start)
        self.assertEqual(report["changes"][-1]["end"], start+report["freeUsed"])
        self.assertEqual(report["freeUsed"] % 4, 0)
        replay = bytearray(old)
        for r in report["ranges"]:
            span = slice(r["start"]-project.ROM, r["end"]-project.ROM)
            replay[span] = rom[span]
        self.assertEqual(replay, rom)
        walked = m4a.walk(rom)
        self.assertEqual(len(walked.songs), len(score._sound().songs))
        for idx, song in enumerate(report["changes"]):
            self.assertEqual((song["ticks"], song["peak"], song["notes"]), (48, 3, 4))
            slot = m4a.SONG_TABLE + 8*song["id"] - project.ROM
            self.assertEqual(struct.unpack_from("<IHH", rom, slot),
                             (song["header"], song["player"], song["player"]))
            self.assertEqual(walked.songs[song["id"]],
                             (song["id"], song["header"], 2, song["group"]))
            for i, addr in enumerate(song["tracks"]):
                end = walked.track_extent[addr]
                self.assertLessEqual(end, song["end"])
                if idx:
                    self.assertEqual(walked.ptr_locs[end-4], addr+(10 if not i else 8))
                else:
                    self.assertEqual(rom[end-1-project.ROM], 0xb1)

    def test_no_overlap(self):
        rom, a = score.rebuild([example()])
        with self.assertRaisesRegex(ValueError, "already redirected"):
            score.rebuild([example()], rom, free_start=project.FREE+a["freeUsed"])
        with self.assertRaisesRegex(ValueError, "tail"):
            score.rebuild([example(115)], rom)
        with self.assertRaisesRegex(ValueError, "duplicate"):
            score.rebuild([example(), example()])
        with self.assertRaisesRegex(ValueError, "already has music"):
            score.rebuild([example(50)])
        with self.assertRaisesRegex(ValueError, "word aligned"):
            score.rebuild([example()], free_start=project.FREE+2)

    def test_validation(self):
        for patch in (dict(bpm=121), dict(loop=1), dict(player=0), dict(player=12, tracks=example()["tracks"]*5),
                      dict(ticks=45), dict(id=1483), dict(name=""), dict(typo=2)):
            with self.assertRaises(ValueError, msg=repr(patch)):
                score.rebuild([example() | patch])
        for patch in (dict(pan=64), dict(notes="C-1"), dict(instrument="absent"),
                      dict(instrument={"source": 114, "program": 1}),
                      dict(notes="+".join(["C4"]*13))):
            song = example()
            song["tracks"][0].update(patch)
            with self.assertRaises(ValueError, msg=repr(patch)):
                score.rebuild([song])

    def test_original_music(self):
        import json
        songs = [score.preset(name) for name in ("boots", "music_box", "race")]
        image, info = score.rebuild(json.loads(json.dumps(songs)))
        cues = [(s["id"], s["ticks"], s["notes"], s["loop"]) for s in info["changes"]]
        self.assertEqual(cues, [(114, 384, 167, False), (115, 432, 99, False), (116, 1536, 402, True)])
        self.assertEqual([round(s["seconds"], 2) for s in info["changes"]], [8.04, 15.07, 24.11])
        self.assertEqual(info["changes"][2]["peak"], 4)
        bells = songs[2]["tracks"][2]["notes"]
        self.assertEqual([b["at"] for b in bells], [384, 576, 768, 960, 1158, 1350])
        bells.clear()
        self.assertEqual(len(score.preset("race")["tracks"][2]["notes"]), 6)
        with self.assertRaisesRegex(ValueError, "unknown song preset"):
            score.preset("broken")

        # An actual race intro and script redirect above the three scores.
        original = project.describe(6269)["source"]
        edited = original.replace("-song(50)", "-song(116)")
        self.assertNotEqual(original, edited)
        patched, _ = project.rebuild({6269: edited}, image, free_start=project.FREE+info["freeUsed"],
                                     layout="redirect")
        self.assertNotEqual(patched, image)
        for row in info["ranges"]:
            span = slice(row["start"]-project.ROM, row["end"]-project.ROM)
            self.assertEqual(patched[span], image[span])

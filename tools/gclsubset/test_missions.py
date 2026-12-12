"""Rank, reward and statue data, including a boundary check in the original VM."""
import csv
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest

from tools.gclsubset import missions, project as p

BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))
HARNESS = p.ROOT / "tools/emu/harness"


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class MissionTest(unittest.TestCase):
    def test_source(self):
        detail = missions.describe()
        source = detail["source"]
        self.assertEqual(missions.rebuild(source)[0], BASE.read_bytes())
        for span in detail["spans"]:
            self.assertIn(span["id"], p.describe(span["reader"])["texts"])
        self.assertEqual([x["end"]-x["start"] for x in detail["spans"]], [120, 750, 180])
        self.assertEqual([p.describe(i)["blockers"] for i in range(1246, 1265)], [[]] * 19)
        group = source["sealed_prison"]
        group["escape"]["4"]["standard"] = dict(category=0, item=4)
        group["search"]["5"]["first"] = None
        group["statue_layouts"][0], group["statue_layouts"][1] = group["statue_layouts"][1::-1]
        base = bytearray(BASE.read_bytes())
        # The odd halfword after the reward data isn't part of the 375 values.
        index = detail["spans"][1]["end"] - p.ROM
        base[index:index+2] = b"xy"
        edited, info = missions.rebuild(source, base)
        self.assertEqual(edited[index:index+2], b"xy")
        self.assertEqual(len(info["ranges"]), 2)
        rewards = detail["spans"][1]["start"] - p.ROM
        self.assertEqual(struct.unpack_from("<h", edited, rewards + 2*(25+1+5))[0], 4)
        self.assertEqual(struct.unpack_from("<h", edited, rewards + 2*(50+10))[0], 0)
        with self.assertRaisesRegex(ValueError, "conflicting"):
            missions.rebuild(source, edited)

    def test_guards(self):
        for error in ("descending", "distinct", "unique", "known item", "aliases"):
            with self.subTest(error=error):
                base = bytearray(BASE.read_bytes())
                source = missions.describe()["source"]
                group = source["sealed_prison"]
                if error == "descending":
                    group["escape"]["4"]["minimum_seconds_left"] = 32767
                elif error == "distinct":
                    layout = group["statue_layouts"][0]
                    layout["fate"] = layout["existence"]
                elif error == "unique":
                    group["search"]["4"]["first"] = group["search"]["5"]["first"]
                elif error == "known item":
                    group["escape"]["1"]["standard"]["item"] = 999
                else:
                    o = p.TEXT - p.ROM + 20 + 1567*4
                    base[o-4:o] = base[o:o+4]
                with self.assertRaisesRegex(ValueError, error):
                    missions.rebuild(source, base)

    @unittest.skipUnless(os.access(HARNESS, os.X_OK), "needs the local mGBA harness")
    def test_rank_vm(self):
        # At boot, directly call the unchanged rank script. The VM must read
        # the actual halfword, multiply by 60 and include the exact boundary.
        source = missions.describe()["source"]
        conditions = []
        for d, dungeon in enumerate(missions.DUNGEONS):
            for m, mode in enumerate(missions.MODES):
                for rank in range(5, 1, -1):
                    frames = source[dungeon][mode][str(rank)]["minimum_seconds_left"] * 60
                    for diff in (0, 1):
                        conditions.append(
                            f"if (@mission_rank(record: {3*d+m}, remaining_frames: {frames-diff}) "
                            f"== {rank-diff}) {{ @5763(); }} else {{ @5762(); }}")
        scripts = {5762: "proc 5762 {}", 5763: "proc 5763 {}",
                   1430: p.describe(1430)["source"].replace("{", "{\n" + "\n".join(conditions), 1)}
        boot, _ = p.rebuild(scripts)
        for change in (False, True):
            with self.subTest(edited=change), tempfile.TemporaryDirectory(dir=p.ROOT / "build") as temp:
                folder = Path(temp)
                if change:
                    source["sealed_prison"]["eradication"]["5"]["minimum_seconds_left"] -= 1
                image, _ = missions.rebuild(source, boot)
                (folder / "test.gba").write_bytes(image)
                (folder / "run.txt").write_text("trace off\nrtc 1735732800\nprobe call 0821AD08\n"
                                                "wait 120\nunprobe\n")
                run = subprocess.run([HARNESS, folder / "test.gba", folder / "run.txt", folder],
                                     cwd=folder, capture_output=True, timeout=30,
                                     env={**os.environ, "BOKTAI3_NO_COVERAGE": "1", "BOKTAI3_EXEC_ONLY": "1"})
                self.assertEqual(run.returncode, 0, run.stderr[-500:])
                with (folder / "probes.tsv").open() as f:
                    calls = [int(row["r0"], 16) for row in csv.DictReader(f, delimiter="\t")]
                outcomes = [i for i in calls if i in (5762, 5763)]
                self.assertEqual(calls.count(1246), 120)
                self.assertEqual(outcomes, [5762 if change and i == 1 else 5763 for i in range(120)])

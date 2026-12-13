"""A playable, optional extension of the connected episode."""
import os
from pathlib import Path
import shutil
import unittest

from tools.gclsubset import courses, dialogue, episode, project, relay, sprites


class Relay(unittest.TestCase):
    def test_polls_only_select_route(self):
        for path, count in (("south", 6712), ("north", 8272)):
            steps = relay.inputs(path)
            self.assertEqual(sum(s["frames"] for s in steps), count)
            self.assertEqual([s["keys"].split("+")[-1] for s in steps if s["keys"].startswith("l+r+")],
                             ["down", "up"] * 3)
        with self.assertRaisesRegex(ValueError, "north or south"):
            relay.inputs("skip")

    def test_marks(self):
        marks = relay.marks()
        frames = {f["name"]: f["rows"] for f in marks["frames"]}
        self.assertEqual(len(frames), 6)
        self.assertNotEqual(frames["dim_down"], frames["down"])
        self.assertNotEqual(frames["flag"], frames["wave"])
        self.assertIn("7", "".join(frames["flag"]))
        frames["down"].clear()
        self.assertEqual(len(relay.marks()["frames"][2]["rows"]), 16)


BASE = Path(os.environ.get("BOKTAI3_ROM", project.ROOT / "baserom.gba"))


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class RelayProject(unittest.TestCase):
    def test_course(self):
        row = relay.course()
        green = [e for e in row["events"] if e["kind"] == 3]
        self.assertEqual([e["y"] for e in green], [19, 13]*3)
        self.assertEqual([e["x"] for e in green], [4*x for x in range(41, 162, 24)])
        self.assertEqual(sum(e["kind"] == 2 for e in row["events"]), 10)
        self.assertEqual(courses.score(row["target"], 1119)["rank"], "S")
        self.assertEqual(courses.score(row["target"], 1299)["rank"], "A")
        self.assertNotEqual(row, courses.preset("switchback"))

    def test_overlay(self):
        book = dialogue.Book()
        base = episode.scripts(book)
        first = book.rows()
        overlay = relay.scripts(book, lines=relay.Lines(prompt="Race?"), on_win=16200)
        self.assertEqual(overlay.keys() & base.keys(), {16092})
        self.assertEqual(book.rows()[:len(first)], first)
        self.assertIn("Race?", book.rows()[len(first)]["text"])
        self.assertEqual(overlay[6271].count("-m(1)"), 9)
        self.assertNotIn("Camera_SnapTo", overlay[16102])
        self.assertEqual(overlay[16111].count("ref(16200)"), 2)
        self.assertIn("@16112();", overlay[16114])
        with self.assertRaisesRegex(ValueError, "on_win"):
            relay.scripts(book, on_win=0)
        self.assertIn("command GameFlag_Set()", overlay[16111])
        self.assertIn("@return_to_bike_shop();", overlay[6354])

    def test_both_routes_link_on_one_cartridge(self):
        south, north = relay.trial(), relay.trial("north")
        self.assertNotEqual(south.pop("steps"), north.pop("steps"))
        self.assertEqual(south, north)
        self.assertEqual(south["startAt"], "save")
        self.assertEqual(south["stepsFrom"], "power-on")
        edits = {r["id"]: r["source"] for r in south["scripts"]}
        self.assertEqual(len(edits), len(south["scripts"]))
        self.assertTrue(all(i < 16200 for i in edits))
        rom, track = courses.rebuild({r["id"]: r for r in south["courses"]})
        rom, art = sprites.rebuild(south["sprites"], rom,
                                   free_start=track["freeStart"] + track["freeUsed"])
        rom, text = dialogue.rebuild({r["id"]: r["text"] for r in south["texts"]}, rom,
                                     free_start=art["freeStart"] + art["freeUsed"])
        _, report = project.rebuild(edits, rom, layout="redirect", allow_new=True,
                                    text_count=text["textCount"],
                                    free_start=text["freeStart"] + text["freeUsed"])
        self.assertEqual(len(report["changes"]), len(edits))

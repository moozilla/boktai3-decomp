"""Assembly and branching checks for the two paths through the same rooms."""
import os
from pathlib import Path
import shutil
import unittest

from tools.gclsubset import dialogue, episode, letter, project, sprites


BASE = Path(os.environ.get("BOKTAI3_ROM", project.ROOT / "baserom.gba"))


class EpisodeInputs(unittest.TestCase):
    def test_polls(self):
        for path, count in (("north", 5849), ("south", 4248)):
            self.assertEqual(sum(step["frames"] for step in episode.inputs(path)), count)
        with self.assertRaisesRegex(ValueError, "north or south"):
            episode.inputs("west")

    def test_carrier(self):
        body = episode.follow_actor(0xbf83, 0x7cd1, offset=(-24, 516, 24))
        self.assertIn("$point_x - 24, $point_y + 516, $point_z + 24", body)
        self.assertIn("return(0);", body)
        for key in (-1, 65536, False):
            with self.assertRaisesRegex(ValueError, "carrier"):
                episode.follow_actor(key, 0x7cd1)


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class Episode(unittest.TestCase):
    def test_arrivals(self):
        dest = episode.Entrance(2201, 49, 533)
        self.assertEqual(dest.transfer(), "@door_transition_default(ref(2201), 49, 533);")
        self.assertIn(dest.door(0xcd23), episode.arena(north=dest)[2804])
        with self.assertRaisesRegex(ValueError, "box"):
            dest.door(0x10000)
        with self.assertRaisesRegex(ValueError, "main"):
            episode.Entrance(0, 0, 0)

    def test_both_routes_link(self):
        north = episode.trial()
        south = episode.trial("south")
        self.assertNotEqual(north.pop("steps"), south.pop("steps"))
        self.assertEqual(north, south)
        edits = {r["id"]: r["source"] for r in north["scripts"]}
        self.assertEqual(len(edits), len(north["scripts"]))
        self.assertTrue(all(i < 16200 for i in edits))
        self.assertEqual(north["sprites"][1]["id"], letter.RESOURCE)
        self.assertNotIn("count_defeat_for_event", edits[16071])
        self.assertIn("count_defeat_for_event", edits[16072])
        self.assertIn("ref(16091)", edits[2178])
        # Previously exported scripts may still have 1145's old name.
        edits[2804] = edits[2804].replace("start_defeat_count_event", "play_defeat_event_reward")
        rom, art = sprites.rebuild(north["sprites"])
        rom, text = dialogue.rebuild({r["id"]: r["text"] for r in north["texts"]}, rom,
                                     free_start=project.FREE+art["freeUsed"])
        _, code = project.rebuild(edits, rom, layout="redirect", allow_new=True,
                                  text_count=text["textCount"],
                                  free_start=text["freeStart"]+text["freeUsed"])
        self.assertEqual(len(code["changes"]), len(edits))

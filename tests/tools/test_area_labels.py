"""World, the editor and asset browsers must resolve the same researched rooms."""
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/assets"), str(ROOT / "tools")]
import areas


class AreaTests(unittest.TestCase):
    def test_numbering_survives_new_earlier_doors_and_partial_graphs(self):
        with patch.object(areas, "anchors", return_value={12: 0, 25: 1, 54: 2}):
            self.assertEqual(areas.number([[1], [12, 13], [48, 54]]),
                             [[12, 13], [], [48, 54], [1]])
            # Neither of the old labels should be silently applied to a merger.
            self.assertEqual(areas.number([[12, 25], [54]]), [[], [], [54], [12, 25]])

    def test_anchor_numbers_are_unique(self):
        table = areas.anchors()
        self.assertEqual(sorted(table.values()), list(range(len(table))))
        self.assertLessEqual(areas.vision_labels()[0].keys(), set(table.values()))

    @unittest.skipUnless((ROOT / "baserom.gba").exists() and (ROOT / "gen/code.s").exists(),
                         "requires the local game and generated code")
    def test_rooms_keep_their_area_with_the_current_door_walker(self):
        w = areas.build()
        mapping = w["scene_area"]
        for scene, n in areas.anchors().items():
            self.assertEqual(mapping[scene], n, f"check conflicting door anchors at {scene}")
        for scene, n in areas.vision_labels()[1].items():
            self.assertEqual(mapping[scene], n, f"wrong place for room {scene}")
        self.assertEqual(w["areas"][mapping[4006]]["label"], "White Forest")
        self.assertEqual(mapping[2698], 1)
        self.assertEqual(mapping[5070], 35)
        self.assertEqual(mapping[6554], 137)


if __name__ == "__main__":
    unittest.main()

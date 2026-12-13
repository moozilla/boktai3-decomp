"""Room-to-reward attribution, live replacement and publication in Studio."""
import base64
from pathlib import Path
import shutil
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/studio"), str(ROOT / "tools"), str(ROOT)]
from play import ROM, links, pickups, projects, story
from gclsubset import dialogue, rewards, table_data


@unittest.skipUnless(ROM.is_file() and shutil.which("node"), "needs U33J and Node")
class PickupTests(unittest.TestCase):
    event = dict(frame=1281, table=210, flag=6, category=8, item=3, caller=2811)
    edit = dict(id=210, row=4, category=10, item=8)

    def test_follow_actual_reward(self):
        def find(event, edits=()):
            return links.lookup(dict(pickups=[event], rewards=edits, query=dict(kind="rewards")))["results"]
        hit, = find(self.event)
        self.assertEqual((hit["id"], hit["line"], hit["table"], hit["row"]), (2811, 2, 210, 4))
        self.assertIn("Sabata", hit["label"])
        self.assertFalse(find(dict(self.event, flag=7)))
        self.assertFalse(find(self.event, [self.edit]))
        changed, = find(dict(self.event, category=10, item=8), [self.edit])
        self.assertTrue(changed["rewardEdited"])
        self.assertIn("Blues", changed["label"])

    def test_flag_eligibility(self):
        flags = bytearray(1024)
        flags[0x41] = 1 << 6
        def preview():
            return pickups.inspect(dict(id=210, start=4, count=3, spawnMode=2,
                                        rewards=[self.edit], variables=flags.hex()))["preview"]
        self.assertTrue(preview()["allowed"])
        self.assertEqual(preview()["selected"]["flag"], 6)
        flags[0xec] = flags[0x10c] = 1 << 6
        self.assertFalse(preview()["allowed"])
        flags[0x10c] = 0
        self.assertEqual(preview()["selected"]["row"], 5)

    def test_swap_same_table_and_added_dialogue(self):
        other = dict(self.edit, row=5, item=7)
        swap = pickups.compile_swap(dict(self.edit, rewards=[other], expect=dict(category=8, item=3)))
        self.assertEqual(swap["before"]["flag"], swap["after"]["flag"])
        self.assertEqual(swap["item"]["rows"], [other, self.edit])
        stock = ROM.read_bytes()
        content = dict(rewards=swap["item"]["rows"], texts=[dict(id=dialogue.FIRST, text="OK<END>")])
        image, layout = projects.compile_assets(stock, content=content)
        rebuilt = bytearray(stock)
        for patch in layout["patches"]:
            start = patch["address"] - 0x08000000
            body = base64.b64decode(patch["data"])
            rebuilt[start:start+len(body)] = body
        self.assertEqual(rebuilt, image)
        self.assertGreater(layout["textCount"], dialogue.FIRST)
        span = table_data.extent(210)
        payload = base64.b64decode(swap["item"]["data"])
        self.assertEqual(payload, image[span["start"]-0x08000000:span["end"]-0x08000000])
        self.assertEqual(payload[24:36:2], bytes([10, 8, 6, 10, 7, 7]))

    def test_reject_stale_inputs(self):
        for bad in [dict(expect=dict(category=8, item=9)), dict(row=-1), dict(category=True),
                    dict(item=10), dict(id=1298), dict(category=8, item=3)]:
            with self.assertRaises(ValueError):
                pickups.compile_swap(dict(self.edit, **bad))
        with self.assertRaises(ValueError):
            story.content(dict(rewards=[self.edit] * 172))

    def test_all_choices_rebuild(self):
        for key in rewards.ids():
            detail = pickups.inspect(dict(id=key, choices=True))
            choices = {(c["category"], c["item"]) for c in detail["choices"]}
            for row in detail["rows"]:
                self.assertIn((row["category"], row["item"]), choices)
            for category, item in choices:
                rewards._overrides([dict(id=key, row=0, category=category, item=item)])


if __name__ == "__main__":
    unittest.main()

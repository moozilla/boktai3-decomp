"""Cross-check operand links against independently decoded bank facts and U33J scenes."""
import json
import os
from pathlib import Path
import shutil
import unittest

from tools.gclsubset import project as p, rooms, usage

BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class Uses(unittest.TestCase):
    def test_all_links_and_locations(self):
        # Bank facts come from walking the decoded AST, whereas use sites
        # pair the printed source tokens with reassembled statement offsets.
        for pid, record in p._bank().records.items():
            rows = usage.references(pid)
            for kind, key, attr in (("field", "fields", "storage"), ("procedure", "targets", "target"),
                                    ("native", "keys", "key"), ("text", "texts", "text")):
                direct = {r[attr] for r in rows if r["kind"] == kind and "via" not in r}
                self.assertEqual(direct, set(record[key]), (pid, key))
            lines = record["source"].split("\n")
            packets = {q["address"] for q in record["packets"]}
            last = (0, 0)
            for row in rows:
                self.assertEqual(row["source"], lines[row["line"] - 1])
                self.assertIn(row["address"], packets)
                self.assertIn(row["column"], range(1, len(row["source"]) + 1), (pid, row))
                self.assertGreaterEqual((row["line"], row["column"]), last)
                last = row["line"], row["column"]

    def test_switch_to_sword_and_flag(self):
        delivery, = usage.item("sword", 0)["uses"]
        self.assertEqual((delivery["id"], delivery["scenes"], delivery["stageIds"]), (2764, [2759], [16]))
        self.assertIn(delivery, usage.references(2764))
        same = [r for r in usage.references(2764) if r["address"] == delivery["address"]]
        self.assertEqual({r["field"] for r in same if r["kind"] == "field"},
                         {"item_placed", "item_collected", "item_collected_this_lap"})
        flag = usage.field("item_collected", 5)
        self.assertTrue(any(r in same and r["via"] == 1119 for r in flag["uses"]))
        self.assertFalse(any(r["dynamic"] for r in flag["uses"]))
        self.assertTrue(any(r["id"] == 1122 and r["role"] == "write" for r in flag["dynamicUses"]))
        self.assertTrue(any(r["id"] == 2764 and r["role"] == "test" for r in usage.field("$story")["uses"]))
        source, = usage.procedure(2764)["uses"]
        self.assertEqual((source["id"], source["argument"], source["role"]), (2762, "on_press", "reference"))
        switch = usage.field("floor_switch_flag", 0)
        self.assertTrue(any(r["id"] == 2762 and r["via"] == 1087 for r in switch["uses"]))
        self.assertTrue(usage.actor(0x24e7, scene=2759)["uses"])
        self.assertFalse(usage.actor(0x24e7, scene=6165)["uses"])
        self.assertNotIn(2764, [r["id"] for r in usage.item(0, 0)["uses"]])
        self.assertTrue(json.dumps(same + [flag, switch]))

    def test_yellow_key_and_lock(self):
        # Timer expiry and collecting the key both set this door bit.
        rows = usage.item("item", 0x2d)["uses"]
        door, = (r for r in rows if r["id"] == 3158 and r["role"] == "unlock")
        self.assertTrue(any(r["id"] == 3173 and r["role"] == "place" for r in rows))
        flag = usage.field("keyed_door_open", 10)
        self.assertTrue({3158, 3173, 3174} <= {r["id"] for r in flag["uses"] if r["role"] == "write"})
        self.assertTrue(any(r["id"] == 3158 and r["role"] == "lock" for r in flag["uses"]))
        self.assertTrue(any(r["id"] == 1186 and r["role"] == "write" for r in flag["dynamicUses"]))
        source = rooms.edit(3158, door["address"], {"key_item": 46})["source"]
        self.assertIn("key_item: 46", source)
        old = source.replace("place_key_door(", "place_scene_object_at_box_default(")
        self.assertEqual(p.rebuild({3158: source})[0], p.rebuild({3158: old})[0])
        for change in ({"key_item": 48}, {"id": 32}):
            with self.assertRaises(ValueError):
                rooms.edit(3158, door["address"], change)

    def test_live_references_move_with_an_edited_lock(self):
        old = next(r for r in usage.item("item", 45)["uses"] if r["id"] == 3158 and r["role"] == "unlock")
        source = rooms.edit(3158, old["address"], {"key_item": 46})["source"]
        edit = dict(p.compile_redirect(3158, source, p.FREE), source=source)
        view = usage.view([edit])
        self.assertFalse(any(r["id"] == 3158 and r["role"] == "unlock" for r in view.item(0, 45)["uses"]))
        new = next(r for r in view.item(0, 46)["uses"] if r["id"] == 3158 and r["role"] == "unlock")
        self.assertEqual(new["address"], edit["address"] + new["offset"])
        self.assertNotEqual(new["address"], old["address"])
        self.assertEqual(new["scenes"], [3154])
        self.assertTrue(new["edited"])
        self.assertIn("key_item: 46", new["source"])
        self.assertIn(new, view.references(3158))
        self.assertIn(old, usage.references(3158))
        self.assertTrue(any(r.get("edited") for r in view.field("keyed_door_open", 10)["uses"]))
        with self.assertRaisesRegex(ValueError, "size changed"):
            usage.view([dict(edit, size=edit["size"] + 1)])
        with self.assertRaisesRegex(ValueError, "invalid live"):
            usage.view([edit, edit])

    def test_native_output_and_bulk_reset(self):
        self.assertTrue(any(r["role"] == "native_output" and r["id"] == 1084
                            for r in usage.field("point_y")["uses"]))
        reset = next(r for r in usage.field("floor_switch_flag", 47)["uses"]
                     if r["role"] == "native_output" and r["id"] == 557)
        self.assertEqual((reset["count"], reset["index"], reset["matchedIndex"]), (48, 0, 47))
        self.assertTrue(any(r["id"] == 557 and r["address"] == reset["address"]
                            for r in usage.native(0x7935)["uses"]))
        self.assertTrue(any(r["id"] == 544 and r["role"] == "remove" for r in usage.item("item", 44)["uses"]))
        self.assertTrue(any(r["id"] == 544 and r["role"] == "has" for r in usage.item(0, 44)["uses"]))
        text = next(r for r in usage.references(1122) if r["kind"] == "text")
        self.assertIn(text, usage.text(text["text"])["uses"])
        self.assertTrue(text["source"][text["column"]-1:].startswith("text("))

    def test_backup_and_award_contracts(self):
        debt = usage.field("dark_loan_balance")["uses"]
        self.assertLessEqual({"backup", "backup_read", "write", "read"},
                             {r["role"] for r in debt if r["id"] == 978})
        self.assertTrue(any(r["role"] == "preserve" for r in usage.field("password_entered")["uses"]))
        earned = usage.field("title_earned", 4)["uses"]
        self.assertLessEqual({"award", "query"}, {r["role"] for r in earned if r["id"] == 2302})
        self.assertTrue(any(r["id"] == 2284 for r in earned))
        self.assertIn("slot: 0, value: $bike_points", p.describe(2286)["source"])

    def test_alias_scope_and_mutation(self):
        storage = "r700:0xe8:t1"
        rows = usage.field(storage)["uses"]
        aliases = {r["field"] for r in rows}
        self.assertLessEqual({"shutter_y", "object_floor_height", "particle_velocity_y"}, aliases)
        subset = usage.field(storage, pid=1718)
        self.assertEqual(subset, usage.field("particle_velocity_y"))
        self.assertEqual({r["id"] for r in subset["uses"]}, {1718})
        subset["uses"][0]["scenes"].append(-1)
        self.assertNotIn(-1, usage.field(storage, pid=1718)["uses"][0]["scenes"])
        bad = ((usage.field, ("shutter_y",), {"pid": 1718}), (usage.references, (False,), {}),
               (usage.field, ("story", 0), {}), (usage.field, ("floor_switch_flag", 48), {}),
               (usage.item, ("none", 1), {}), (usage.actor, (0x10000,), {}), (usage.text, (-1,), {}))
        for function, args, kwargs in bad:
            with self.assertRaises(ValueError):
                function(*args, **kwargs)

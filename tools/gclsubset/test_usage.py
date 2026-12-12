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
        delivery, = (row for row in usage.item("sword", 0)["uses"] if row["role"] == "place")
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
        edit = dict(id=3158, address=p.FREE, source=source, size=p.describe(3158)["size"])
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

    def test_penalty_is_not_borrowing(self):
        # Japanese 5095 names slot ten as punishments. The previous fan
        # translation called it Borrowed even though the charge only stores
        # the outstanding balance and cumulative Soll.
        uses = usage.field("loan_penalties")["uses"]
        self.assertEqual({r["id"] for r in uses if r["role"] == "write"}, {1002})
        self.assertNotIn(978, {r["id"] for r in uses})
        self.assertIn("slot: 10, value: $loan_penalties", p.describe(2288)["source"])
        self.assertEqual({r["id"] for r in usage.procedure(1002)["uses"]}, {1001})
        self.assertEqual({r["id"] for r in usage.procedure(1001)["uses"]}, {872})

    def test_map_reveal_bits_are_selected_by_the_flag_byte(self):
        rows = usage.field("map_reveal_mask")["uses"]
        self.assertEqual([r["id"] for r in rows if r["role"] == "write"], [550])
        reveal = next(r for r in rows if r["role"] == "reveal_map")
        self.assertEqual((reveal["id"], reveal["viaNative"], reveal["bit"]), (1122, 0x54c1, None))
        self.assertIn("-map_id(arg.item)", reveal["source"])
        pages = [r for r in rows if r["role"] == "place_map"]
        self.assertEqual({r["bit"] for r in pages}, set(range(12)))
        self.assertEqual({r["id"] for r in pages if r["bit"] == 9}, {5271, 5278, 5331})
        # 4450 is also category six and item zero, but triggers an effect.
        self.assertEqual({r["id"] for r in pages if r["bit"] == 0}, {2757})
        self.assertIn(4450, {r["id"] for r in usage.item(6, 0)["uses"]})
        self.assertIn("$unspent_stat_points = 0", p.describe(544)["source"])

    def test_collection_books_and_shop_checks(self):
        photos = usage.field("photo_mask")["uses"]
        self.assertTrue(any(r["id"] == 2019 and "via" not in r for r in photos))
        self.assertTrue(any(r["id"] == 1122 and r["viaNative"] == 0x4a0a for r in photos))
        placements = [r for r in photos if r["id"] == 4003]
        self.assertEqual([r["bit"] for r in placements], [17, 19, 18])
        self.assertEqual({r["role"] for r in placements}, {"place_photo"})
        self.assertTrue(any(r["id"] == 1245 and r["viaNative"] == 0x5d5f
                            for r in usage.field("doll_mask")["uses"]))
        for pid, size, category in ((1803, 15, 0), (1805, 39, 1)):
            rows = [r for r in usage.references(pid) if r["role"] == "shop_required"]
            self.assertEqual(len(rows), size)
            self.assertTrue(all(r["category"] == category and r["source"][r["column"]-1:].startswith(
                str(r["item"])) for r in rows))
            self.assertIn(rows[-1], usage.item(category, rows[-1]["item"])["uses"])
        self.assertFalse(any(r["id"] == 1805 for r in usage.item("sword", 37)["uses"]))
        self.assertEqual({r["id"] for r in usage.field("prize_cursor")["uses"]}, set(range(2196, 2200)))
        self.assertNotIn(2220, {r["id"] for r in usage.field("s_rank_count")["uses"]})
        self.assertIn("$bike_points = $bike_points - $point_cost", p.describe(2195)["source"])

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

    def test_two_puzzles_share_three_temporary_bytes(self):
        for n in range(3):
            left = usage.field(f"forest_switch_{3+n}_latched")
            right = usage.field(f"forest_switch_{6+n}_pressed")
            self.assertEqual(left["storage"], right["storage"])
            self.assertEqual({r["id"] for r in left["uses"]}, {4053+n, 4056})
            self.assertEqual({r["id"] for r in right["uses"]}, {4178+n, 4181+n, 4184})
            self.assertIn("= 0;", p.describe(4181+n)["source"])
        self.assertTrue(any(r["id"] == 4184 and r["role"] == "place" for r in usage.item(0, 44)["uses"]))
        self.assertTrue(any(r["id"] == 4185 and r["role"] == "write"
                            for r in usage.field("forest_red_key_taken")["uses"]))
        self.assertIn("@advance_story(value: 108);", p.describe(4185)["source"])

    def test_crest_position_is_not_entrance_order(self):
        for room, first in ((102, 5089), (402, 5504)):
            for i, slot in enumerate((0, 2, 1, 3)):
                src = p.describe(first+i)["source"]
                field = f"st05_{room}_crest_{slot}"
                self.assertIn(f"${field} = 1;", src)
                self.assertIn(f"@reveal_bridge_crest(slot: {slot});", src)
                self.assertTrue(any(r["id"] == 566 and r["role"] == "write"
                                    for r in usage.field(field)["uses"]))
        for room, pid in ((202, 5353), (302, 5377)):
            for i in range(4):
                self.assertIn(f"$st05_{room}_crest_{i} = 1;", p.describe(pid)["source"])

    def test_castle_pattern_positions_and_saved_progress(self):
        # Each handler carries a single plate state into a five-bit pattern.
        for setup, stage, save in ((5858, 502, 5984), (5881, 504, 5988), (5904, 506, 5980)):
            src = p.describe(setup)["source"].splitlines()
            handler = p.describe(setup+11)
            self.assertIn("@close_numbered_gates(", handler["source"])
            for index, z in enumerate((1792, 1536, 1280, 1024, 768)):
                field = f"castle_plate_z{z}"
                line = next(l for l in src if f"x: 512, z: {z}," in l and "pressed_handler:" in l)
                for delta, value, name in ((1, 1, "pressed"), (6, 0, "released")):
                    call = p.describe(setup+delta+index)
                    self.assertIn(f"{name}_handler: ref({call['name']})", line)
                    self.assertIn(f"${field} = {value};", call["source"])
                    self.assertIn(f"@{handler['name']}();", call["source"])
            flag = usage.field(f"st05_{stage}_gate_passed")
            self.assertEqual({r["id"] for r in flag["uses"] if r["role"] == "write"}, {566, save})
            self.assertIn("$appearance_point == 9", p.describe(save)["source"])

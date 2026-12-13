"""Check the stock reward bank, active source links and table isolation."""
import json
import os
from pathlib import Path
import shutil
import struct
import unittest

from tools.gclsubset import dialogue, project as p, rewards, table_data, usage


BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))


class Walk(unittest.TestCase):
    def test_steps(self):
        trial = rewards.trial()
        self.assertEqual((trial["stepsFrom"], trial["save"], trial["ready"]), ("power-on", "0005.sav", 1725))
        self.assertEqual(trial["chapters"][0]["at"], 1881)
        self.assertEqual(sum(s["frames"] for s in trial["steps"]), 2011)
        self.assertEqual(trial["rewards"], [dict(id=210, row=4, category=10, item=8)])
        self.assertEqual(dict(trial, rewards=[]), rewards.trial(doll=False))


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class Rewards(unittest.TestCase):
    def test_layout_callers_and_rebuild(self):
        edits = []
        uncovered = []
        for key in rewards.ids():
            info = rewards.describe(key)
            raw = table_data.read(key)
            self.assertEqual(info, json.loads(json.dumps(info)))
            self.assertIn(len(raw) - info["width"]*info["count"], (0, 2))
            covered = {i for site in info["sites"] for i in site["rows"]}
            for row in info["rows"]:
                i = row["row"]
                if i not in covered:
                    uncovered.append((key, i))
                self.assertEqual(row["address"], info["address"]+info["width"]*i)
                values = row["category"], row["item"]
                if info["kind"] == "draw":
                    self.assertEqual(tuple(raw[2*i:2*i+2]), values)
                else:
                    self.assertEqual(struct.unpack_from("<hhh", raw, 6*i), (*values, row["flag"]))
                edits.append(dict(id=key, row=i, category=values[0], item=values[1]))
        self.assertEqual((len(rewards.ids()), len(edits)), (19, 171))
        self.assertEqual(uncovered, [(211, i) for i in range(19, 24)])
        image, report = rewards.rebuild(edits)
        self.assertEqual(image, p._bank().rom)
        self.assertEqual(report["ranges"], [])

    def test_guardian_and_first_eligible_row(self):
        v = bytearray(0x400)

        def choose():
            return rewards.preview(210, 4, 3, v, spawn_mode=2)

        self.assertFalse(choose()["allowed"])  # Cannot restore an absent chest.
        v[0x41] = 1 << 6
        self.assertTrue(choose()["allowed"])
        self.assertEqual(choose()["selected"]["item"], 3)
        v[0xec] = v[0x10c] = 1 << 6
        self.assertFalse(choose()["allowed"])
        self.assertEqual(choose()["checked"][0]["state"], 2)
        self.assertEqual(choose()["selected"]["row"], 4)
        v[0x10c] = 0
        self.assertEqual([c["state"] for c in choose()["checked"]], [3, 0])
        self.assertEqual(choose()["selected"]["row"], 5)
        v[0x41:0x43] = v[0xec:0xee] = bytes([0xc0, 1])
        self.assertIsNone(choose()["selected"])
        self.assertEqual(rewards.preview(210, 4, 5, v)["selected"]["row"], 7)
        # Collected without placed is a real corner case in 1126.
        v[0x41] = 0
        self.assertEqual(choose()["checked"][0]["state"], 0)
        self.assertFalse(choose()["allowed"])

    def test_reverse_links(self):
        rows = [r for r in usage.item("photo", 3)["uses"] if r.get("table") == 210]
        self.assertEqual([(r["id"], r["row"], r["flag"]) for r in rows], [(2811, 4, 6), (2812, 4, 6)])
        self.assertTrue(all(r["scenes"] == [2803] for r in rows))
        self.assertTrue(any(r["id"] == 2811 and r.get("bit") == 3 for r in usage.field("photo_mask")["uses"]))
        self.assertEqual({r["id"] for r in usage.field("item_collected", 9)["uses"]
                          if r.get("table") == 210}, {2812})
        self.assertEqual({r["id"] for r in usage.field("item_collected", 35)["uses"]
                          if "table" in r}, set())
        # The girl with braids delivers these in a dedicated script.
        for doll in (1, 5, 3, 6):
            self.assertEqual({r["id"] for r in usage.item("doll", doll)["uses"]}, {3063})
        self.assertTrue(all(usage.item(10, i)["uses"] for i in range(1, 10)))

    def test_draw_and_live_table_links(self):
        sub = dict(id=5450, row=1, category=2, item=47)
        edited = usage.view(reward_edits=[sub])
        pool = rewards.preview(211, 7, 1, bytes(1024), edits=[sub])
        self.assertEqual(pool["selected"]["pool"], 5450)
        self.assertEqual(pool["choices"][1]["category"], 2)
        self.assertEqual(pool["choices"][1]["item"], 47)
        row = next(r for r in edited.item("accessory", 47)["uses"] if r.get("table") == 211)
        self.assertEqual((row["id"], row["pool"], row["poolRow"], row["flag"]), (3089, 5450, 1, 23))
        self.assertTrue(row["rolled"] and row["rewardEdited"])
        self.assertNotIn(row, usage.item(2, 47)["uses"])
        # Edits of the source slice and the data rows compose in either order.
        record = p.describe(2811)
        source = record["source"].replace("count: 3", "count: 5")
        live = usage.view([dict(id=2811, address=p.FREE, size=record["size"], source=source)],
                          reward_edits=rewards.trial()["rewards"])
        row = next(r for r in live.item("doll", 8)["uses"] if r["id"] == 2811)
        self.assertTrue(row["rewardEdited"] and row["edited"])
        self.assertEqual(row["address"], p.FREE+row["offset"])
        self.assertFalse(any(r["id"] == 2811 for r in live.item("photo", 3)["uses"]))
        self.assertTrue(any(r["id"] == 2811 for r in live.field("item_collected", 9)["uses"]))

    def test_patch_and_composition(self):
        edits = rewards.trial()["rewards"]
        old = bytearray(p._bank().rom)
        old[0x12345] ^= 1
        image, report = rewards.rebuild(edits, old)
        offset = table_data.extent(210)["start"]-p.ROM+4*6
        expected = old.copy()
        struct.pack_into("<hh", expected, offset, 10, 8)
        self.assertEqual(image, expected)
        self.assertEqual(report["freeUsed"], 0)
        with self.assertRaisesRegex(ValueError, "conflicting"):
            rewards.rebuild(edits, image)
        image, report = rewards.rebuild(edits, old, layout="redirect")
        self.assertEqual(image[offset:offset+6], old[offset:offset+6])
        self.assertEqual(report["freeUsed"], 56)
        image, texts = dialogue.rebuild({dialogue.FIRST: "Try it!"}, image,
                                        free_start=p.FREE+report["freeUsed"])
        image, _ = p.rebuild({2811: p.describe(2811)["source"]}, image, layout="redirect",
                             text_count=texts["textCount"], free_start=texts["freeStart"]+texts["freeUsed"])
        dest = p._read(image, texts["table"]+4*210)+table_data.DATA-p.ROM
        self.assertEqual(image[dest+24:dest+30], expected[offset:offset+6])
        self.assertEqual(image[0x12345], old[0x12345])

    def test_bad_edits(self):
        row, = rewards.trial()["rewards"]
        for edit in (dict(id=200), dict(row=9), dict(row=-1), dict(item=10), dict(category=8, item=27),
                     dict(id=5453), dict(category=9, item=0xffff), dict(item=True), dict(flag=7)):
            with self.assertRaises(ValueError):
                rewards.rebuild([dict(row, **edit)])
        with self.assertRaises(ValueError):
            rewards.rebuild([row, row])
        with self.assertRaises(ValueError):
            rewards.preview(210, 8, 2, bytes(1024))

    def test_each_photo_and_live_local_edits(self):
        for i in range(27):
            self.assertTrue(usage.item("photo", i)["uses"], i)
        for i, flag in ((21, 52), (7, 53), (14, 54)):
            row, = usage.item("photo", i)["uses"]
            self.assertEqual((row["id"], row["scenes"], row["flag"]), (3470, [3466], flag))
            self.assertTrue(row["source"][row["column"]-1:].startswith(str(i)))
            self.assertTrue(any(r["id"] == 3470 and r["role"] == "placement"
                                for r in usage.field("item_collected", flag)["uses"]))
        record = p.describe(3470)
        body = record["source"].replace("local.item = 7;", "local.item = 8;")
        self.assertNotEqual(body, record["source"])
        live = usage.view([dict(id=3470, address=p.FREE, size=record["size"], source=body)])
        self.assertEqual(live.item("photo", 7)["uses"], [])
        self.assertTrue(any(r["id"] == 3470 and r["bit"] == 8
                            for r in live.field("photo_mask")["uses"] if "bit" in r))
        self.assertFalse(any(r["id"] == 3470 and r.get("bit") == 7
                             for r in live.field("photo_mask")["uses"]))

    def test_mission_rows_and_first_awards(self):
        index = [r for r in usage.field("mission_reward_rank")["uses"] if r.get("via") == 1248]
        self.assertEqual(sorted(r["index"] for r in index), list(range(15)))
        raw = p._bank().rom
        for source in index:
            rows = [r for r in usage.references(source["id"]) if r["kind"] == "item"
                    and r.get("record") == source["record"]]
            self.assertEqual(len(rows), 6)
            for row in rows:
                for attr in ("category", "item"):
                    address = row[attr+"Address"]
                    self.assertEqual(struct.unpack_from("<h", raw, address-p.ROM)[0], row[attr])
                self.assertTrue(any(r["id"] == source["id"] and r["address"] == source["address"]
                                    for r in usage.field("item_collected", row["flag"])["uses"]))
        course, = (r for r in usage.item("bike_course", 8)["uses"] if r.get("table") == 1568)
        self.assertEqual((course["id"], course["record"], course["rank"], course["flag"]), (3370, 8, 5, 223))

    def test_late_guardian_restore(self):
        stock = p._bank().rom
        self.assertEqual(stock[0xe08ac6], 0xc4)
        self.assertEqual(rewards.restore_ips(), b"PATCH\xe0\x8a\xc6\x00\x01\xc6EOF")
        body = rewards.restore_edits()[2811]
        self.assertEqual(body.replace("spawn_mode: 2", "spawn_mode: 1").splitlines()[1],
                         p.describe(2812)["source"].splitlines()[1])
        original = rewards.restore_trial()
        patched = rewards.restore_trial(fixed=True)
        self.assertEqual(original["steps"], patched["steps"])
        self.assertEqual(original["scripts"], patched["scripts"][:1])
        for n in (2, 3, 4):
            trial = rewards.restore_trial(n, fixed=True)
            edits = {s["id"]: s["source"] for s in trial["scripts"]}
            self.assertEqual(set(edits), {2810, 2811})
            self.assertEqual(edits[2811], body)
            self.assertIn(f"$item_placed[{6+n}] = 1;", edits[2810])
            self.assertIn(f"$item_collected[{6+n}] = 0;", edits[2810])
            p.rebuild(edits, layout="redirect")
        with self.assertRaises(ValueError):
            rewards.restore_trial(5)

    def test_next_lap_persistence(self):
        kept = set(rewards.carry_flags())
        self.assertEqual(len(kept), 109)
        self.assertTrue({6, 7, 8, 9} <= kept)
        self.assertNotIn(10, kept)
        rows = rewards.describe(210)["rows"]
        self.assertTrue(rows[7]["carryIfCollected"])
        self.assertFalse(rows[8]["carryIfCollected"])
        for field in ("item_placed", "item_collected"):
            links = [r for r in usage.field(field)["uses"] if r["role"] == "carry_if_collected"]
            self.assertEqual(len(links), 112)
            self.assertEqual({r["index"] for r in links}, kept)
            self.assertTrue(all(r["id"] == 550 and r["via"] == 10421 for r in links))
            self.assertEqual({i for i in kept if sum(r["index"] == i for r in links) > 1}, {85, 86, 87})
        self.assertFalse(any(r["role"] == "carry_if_collected" for r in
                             usage.field("item_collected_this_lap")["uses"]))

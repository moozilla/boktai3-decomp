"""Room source mapping, checked against independent GCX call packet offsets."""
import os
from pathlib import Path
import shutil
import struct
import unittest

from tools.gclsubset import project as p, rooms
from tools.gclsubset import vmcheck

BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class RoomTest(unittest.TestCase):
    def test_all_rooms(self):
        bank = p._bank()
        roots = rooms.ids()
        self.assertEqual(roots, sorted(rooms._stock()[1]))
        self.assertEqual(len(roots), 496)
        seen = set()
        for pid in roots:
            scene = rooms.scene(pid)
            for site in scene["sites"]:
                self.assertEqual(site["path"][0], pid)
                self.assertEqual(site["path"][-1], site["id"])
                self.assertIn(pid, site["owners"])
                self.assertEqual(site["line"], p.locate(site["address"])["line"])
                start = site["address"] - p.ROM
                target = site["target"]
                if not target:
                    self.assertEqual(bank.rom[start] >> 4, 6)
                    continue
                # Independent packet reader and the one-based call ID in ROM.
                self.assertEqual(bank.rom[start] >> 4, 7)
                payload, _ = p.gcx.length(bank.rom, start)
                self.assertEqual(struct.unpack_from("<H", bank.rom, payload)[0], target)
                seen.add(site["address"])
        self.assertGreater(len(seen), 6000)
        arena = rooms.scene(6165)
        self.assertEqual(arena["stage"], dict(map=0xa96a, tileset=None, hp=0xda9f))
        self.assertTrue(any(s["target"] == 13052 for s in arena["sites"]))

    def test_item_position(self):
        room = rooms.scene(2698)
        item = next(x for x in room["sites"] if x["target"] == 1119)
        self.assertEqual(item["position"], dict(x=1344, y=256, z=320, flip=0))
        self.assertEqual(item["args"]["spawn_mode"], 0)
        edit = rooms.edit(item["id"], item["address"], dict(x=512, z=2304, spawn_mode=1))
        moved = rooms.scene(2698, {item["id"]: edit["source"]})
        after = next(s for s in moved["sites"] if s["target"] == 1119)
        self.assertEqual(after["args"]["proc"], item["args"]["proc"])
        self.assertEqual(after["position"], dict(x=576, y=256, z=2368, flip=1))
        self.assertEqual(after["args"]["spawn_mode"], 1)
        self.assertEqual(rooms.item_position(room["stage"]["hp"], 512, 2304, 0)["flip"], 0)
        grid = dict(width=2, height=2, cells=[[1, 1], [1, 0], [1, 0], [2, 0]])
        self.assertEqual(rooms.item_position(grid, 0, 0), dict(x=64, y=192, z=64, flip=0))
        grid["cells"][0] = [1, 2]
        grid["cells"][3] = [1, 2]
        self.assertEqual(rooms.item_position(grid, 0, 0), dict(x=128, y=128, z=128, flip=0))
        with self.assertRaisesRegex(ValueError, "dimensions"):
            rooms.item_position(dict(width=1, height=1, cells=[]), 0, 0)

    @vmcheck.needs_harness
    def test_terrain_vm(self):
        # Verify each tile of the prison cell, slopes and off-map neighbors
        # included, against the unchanged placement helper and native sampling.
        key = rooms.scene(2698)["stage"]["hp"]
        hp = rooms._map(key)
        setup = [f"command Terrain_Load() -hp(key({key}));"]
        for col in range(hp["width"]):
            for row in range(hp["height"]):
                x, z = col * 256, row * 256
                pos = rooms.item_position(hp, x, z)
                setup.append(f"@position_container(x: {x}, z: {z});")
                setup.append("command Terrain_GetFloorHeight($container_x, $container_z, $point_y);")
                setup.append(f"if ($container_x == {pos['x']} && $container_z == {pos['z']} && "
                             f"$container_flip == {pos['flip']} && $point_y == {pos['y']}) "
                             "{ @5763(); } else { @5762(); }")
        image, _ = p.rebuild({1430: "proc 1430 { " + "\n".join(setup) + " }",
                              5762: "proc 5762 {}", 5763: "proc 5763 {}"}, layout="redirect")
        calls = vmcheck.calls(image)
        self.assertEqual(calls.count(1127), len(hp["cells"]))
        self.assertEqual([i for i in calls if i in (5762, 5763)], [5763] * len(hp["cells"]))

    def test_one_floor_trap(self):
        before = [s for s in rooms.scene(3161)["sites"] if s["kind"] == "floor_trap"]
        self.assertEqual(len(before), 4)
        site = before[0]
        self.assertEqual(site["center"], dict(x=1152, z=896))
        self.assertEqual(site["args"]["on_trigger"], 3164)
        self.assertEqual(site["path"], [3161, 3163])
        result = rooms.edit(site["id"], site["address"], {"x": 32, "z": 48})
        source = result["source"]
        self.assertEqual(result["center"], dict(x=160, z=176))
        edits = {3163: source}
        _, report = p.rebuild(edits, layout="redirect")
        updated = rooms.scene(3161, edits, report)
        after = [s for s in updated["sites"] if s["kind"] == "floor_trap"]
        self.assertEqual(after[0]["args"], {**site["args"], "x": 32, "z": 48})
        self.assertEqual(after[0]["guards"], site["guards"])
        self.assertEqual([s["args"] for s in after[1:]], [s["args"] for s in before[1:]])
        base = report["changes"][0]["address"]
        self.assertEqual(base + result["offset"], after[0]["address"])
        self.assertGreaterEqual(after[0]["address"], p.FREE)
        twice = rooms.edit(3163, after[0]["address"], {"z": 2240}, source, base=base)
        self.assertEqual(twice["args"]["z"], 2240)
        with self.assertRaisesRegex(ValueError, "source does not match"):
            rooms.scene(3161, {3163: source.replace("x: 32,", "x: 31,", 1)}, report)

    def test_guards_and_forwarding(self):
        # An enclosing procedure argument can provide context, but the token
        # 'arg1' cannot safely be replaced as a constant in the callee.
        source = """proc 2701 {
          # 😀 coordinates on mutually exclusive branches
          if ($story < 4) { @1093(key(4), 3, 1, arg1, 8); }
          elif ($story == 8) { @1093(key(4), 3, 1, 1234, 9); }
          else { @1093(key(4), 3, 1, 7, 11); }
          trap(key(2), key(0xf5eb)) -e({ @1093(key(4), 3, 1, arg1, 8); });
        }"""
        edits = {2698: "proc 2698 { @2701(600); }", 2701: source}
        sites = [s for s in rooms.scene(2698, edits)["sites"] if s["kind"] == "prop"]
        self.assertEqual([x["args"]["x"] for x in sites], [600, 1234, 7, None])
        self.assertNotIn("x", sites[0]["editable"])
        self.assertTrue(sites[-1]["deferred"])
        self.assertEqual(sites[1]["guards"], ["!($story < 4)", "$story == 8"])
        self.assertEqual(sites[2]["guards"], ["!($story < 4)", "!($story == 8)"])
        change = rooms.edit(2701, sites[1]["address"], {"x": -1}, source)
        self.assertEqual(change["source"], source.replace("1234", "-1"))
        with self.assertRaisesRegex(ValueError, "direct editable"):
            rooms.edit(2701, sites[0]["address"], {"x": 99}, source)

    def test_refusals(self):
        site = next(s for s in rooms.scene(2724)["sites"] if s["id"] == 1061)
        self.assertIn(3148, site["owners"])
        with self.assertRaisesRegex(ValueError, "shared"):
            rooms.edit(1061, site["address"], {"x": 0})
        item = next(s for s in rooms.scene(2698)["sites"] if s["kind"] == "item")
        with self.assertRaisesRegex(ValueError, "direct editable"):
            rooms.edit(item["id"], item["address"], {"proc": 0})
        with self.assertRaisesRegex(ValueError, "16-bit"):
            rooms.edit(item["id"], item["address"], {"x": 32768})

"""Bike layout bounds, text offsets and independently observed GCL values."""
import os
from pathlib import Path
import shutil
import struct
import unittest

from tools.gclsubset import courses as c, project as p, table_data, vmcheck

BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class CourseTest(unittest.TestCase):
    def test_all_streams(self):
        self.assertEqual(len(c.ids()), 12)
        records = {}
        size = 0
        for key in c.ids():
            info = c.describe(key)
            records[key] = info["source"]
            self.assertEqual(len(info["terrain"]), 23 if key == 2218 else 39)
            self.assertEqual(sum(bool(v & 0x800) for v in info["terrain"][22]), 16)
            self.assertIn(key, p.describe(info["setup"])["texts"])
            self.assertIn(key-1, p.describe(info["setup"])["texts"])
            size += sum(row["end"] - row["start"] for row in info["records"])
        self.assertEqual(size, 9185)
        image, report = c.rebuild(records)
        self.assertEqual(image, BASE.read_bytes())
        self.assertEqual(report["ranges"], [])
        self.assertFalse(c.summary(2203)["active"])
        self.assertNotEqual(records[2203]["columns"], records[2218]["columns"])

    def test_offsets(self):
        base = bytearray(BASE.read_bytes())
        base[0x12345] ^= 1
        key = 2193
        source = c.describe(key)["source"]
        source["columns"][13] = 38
        source["events"] = [dict(x=63, y=18, kind=2)]
        edited, report = c.rebuild({key: source}, base)
        self.assertEqual(edited[0x12345], base[0x12345])
        self.assertEqual(len(report["ranges"]), 3)
        self.assertEqual(report["freeUsed"], 8)
        self.assertEqual(edited[p.FREE-p.ROM:p.FREE-p.ROM+8], b'\x02?\xd3\xc3\xc0\xc0\xc0\0')
        self.assertEqual(p._read(edited, table_data.INDEX+4*(key-1)), p.FREE - table_data.DATA)
        self.assertEqual(edited[table_data.extent(key)["start"]-p.ROM+13], 0xc1+38)
        with self.assertRaisesRegex(ValueError, "conflicting"):
            c.rebuild({key: source}, edited)
        moved, report = c.rebuild({key: source}, base, layout="redirect")
        self.assertEqual([r["start"] >= p.FREE for r in report["ranges"]], [True, True, False, False])
        self.assertTrue(all(row["redirected"] for row in report["changes"]))
        for row in report["changes"]:
            off = row["oldStart"] - p.ROM
            self.assertEqual(moved[off:off+row["oldSize"]], base[off:off+row["oldSize"]])
        replay = bytearray(base)
        for row in report["ranges"]:
            start, end = row["start"]-p.ROM, row["end"]-p.ROM
            replay[start:end] = moved[start:end]
        self.assertEqual(replay, moved)

    def test_guards(self):
        source = c.describe(2218)["source"]
        for update in (dict(id=True), dict(id=2217), dict(columns=[0]*60),
                       dict(columns=[23] + source["columns"][1:]),
                       dict(columns=source["columns"][:-1]), dict(events=[dict(x=True, y=16, kind=0)]),
                       dict(events=[dict(x=3996, y=16, kind=0)]), dict(events=[dict(x=1, y=8, kind=0)]),
                       dict(events=[dict(x=12, y=19, kind=5)]), dict(events=[dict(x=12, y=16, kind=2)]*17),
                       dict(events=[dict(x=12, y=16, kind=1)]*49)):
            with self.assertRaises(ValueError):
                c.validate({**source, **update})
        source["columns"][20] = 15
        with self.assertRaisesRegex(ValueError, "overflow"):
            c.rebuild({2218: source}, layout="redirect", free_start=p.LIMIT-8)
        for error in ("header", "conflicting", "aliases", "occupied"):
            rom = bytearray(BASE.read_bytes())
            if error == "header":
                rom[p.TEXT-p.ROM+4] ^= 1
            elif error == "conflicting":
                rom[table_data.extent(2218)["start"]-p.ROM] ^= 1
            elif error == "aliases":
                alias = table_data.extent(2218)["start"]-table_data.DATA+1
                struct.pack_into("<I", rom, table_data.INDEX-p.ROM, 0x80000000 | alias)
            else:
                rom[p.FREE-p.ROM] = 1
            with self.assertRaisesRegex(ValueError, error):
                c.rebuild({2218: source}, rom, layout="redirect")

    @vmcheck.needs_harness
    def test_stock_vm(self):
        # Enter the real setup at boot, including both commands in 6292 on
        # one run. Check the terrain pointer and the literal decoder on both
        # sides of each token width boundary in the *original engine*.
        for key in (2193, 2203, 2218, None):
            target = key or 2218
            edits = {row["id"]: row["source"] for row in c.trial(target)}
            edits[1430] = "proc 1430 { @6322(); }" if key else "proc 1430 { @6290(); }"
            image, report = p.rebuild(edits, layout="redirect")
            source = c.describe(target)["source"]
            if target != 2218:
                source["columns"] = source["columns"][:402] + source["columns"][-6:]
            source["events"] = [dict(x=x, y=16+i, kind=i) for i, x in enumerate((62, 63, 255, 256, 700))]
            free = (p.FREE + report["freeUsed"] + 3) & ~3
            image, _ = c.rebuild({target: source}, image, layout="redirect", free_start=free)
            rows = vmcheck.probes(image, panel=0x081110F8, commands=0x08110AD4,
                                  obstacle=0x08115AC8, drop=0x081160CC, terrain=0x0811ABC0)

            def args(probe, count):
                return [tuple(int(r[f"r{i}"], 16) for i in range(count)) for r in rows if r["probe"] == probe]

            self.assertEqual(len(args("panel", 0)), 1 if key else 2)
            self.assertEqual(args("terrain", 1), [(0x0860A470 if target == 2218 else 0x08607DB0,)])
            self.assertEqual([v for _, v in args("commands", 2)], [15])
            self.assertEqual(args("obstacle", 4), [(62, 16, 0, 30), (63, 17, 1, 80), (700, 20, 2, 60)])
            self.assertEqual(args("drop", 3), [(255, 18, 0), (256, 19, 1)])

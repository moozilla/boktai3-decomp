"""Try outfit changes through Studio's asset compiler and mGBA."""
import base64
import os
from pathlib import Path
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/studio"), str(ROOT / "tools")]
from assets import saves as storage
from play import compare, outfits, projects, saves, scripts
from showcase.rom import ips

NAME = "0070.sav"
SOURCE = ROOT / "baserom.gba"
WOLF = [9, 25, 36, 46]
PACT = {"accessories": {"9": {"effects": [dict(kind=60, amount=2), dict(kind=86, amount=0)]}}}


def inputs(project):
    for step in project["steps"]:
        keys = sum(1 << compare.KEYS.index(k.upper()) for k in step["keys"].split("+") if k)
        yield from [compare.ROW.pack(keys, 232, *([0]*14))]*step["frames"]


@unittest.skipUnless(SOURCE.is_file(), "needs local U33J ROM")
class OutfitTests(unittest.TestCase):
    def test_search(self):
        record = outfits.inspect({"search": "Wolf Fang"})
        self.assertEqual(record["accessories"][0]["id"], 9)
        self.assertTrue(any(row["kind"] == 86 for row in outfits.inspect({"search": "life"})["effects"]))
        with self.assertRaises(ValueError):
            outfits.inspect({"outfit": [9, 9, None, None]})
        r = outfits.inspect({"outfit": WOLF, "gear": PACT})
        self.assertEqual(r["current"]["flags"], [15, 27, 41, 44, 47])
        self.assertEqual(r["original"]["flags"], [15, 41, 44, 47])
        self.assertEqual(r["project"]["gear"], PACT)
        self.assertEqual(sum(1 for _ in inputs(r["project"])), 1960)

    def test_data_only(self):
        export = scripts.export([], gear=PACT)
        with tempfile.TemporaryDirectory() as tmp:
            patch = Path(tmp) / "fang.ips"
            patch.write_bytes(base64.b64decode(export["patch"]))
            self.assertEqual(patch.stat().st_size, 14)
            source = SOURCE.read_bytes()
            changed = ips(source, patch)
            self.assertEqual(changed[0xE61013], 86)
            changed[0xE61013] = 0
            self.assertEqual(source, changed)

    @unittest.skipUnless(NAME in saves(), "needs local trial battery")
    def test_disposable_save(self):
        before = saves()[NAME].read_bytes()
        for ids in (WOLF, [None, None, 31, None]):
            rec = outfits.trial(ids, PACT)
            stage = projects.launch(dict(project=rec, save=NAME))
            self.assertEqual(stage["setup"]["outfit"], ids)
            self.assertEqual(stage["project"], rec)
            with tempfile.TemporaryDirectory() as tmp:
                path = Path(tmp) / "outfit.sav"
                path.write_bytes(base64.b64decode(stage["battery"]))
                state = storage.read_sav(path)
                g = storage.current(state)["game"]
                slots = struct.unpack_from("<4h", g, 0x58)
                accessories = struct.unpack_from("<48h", g, 0x160)
                self.assertEqual([accessories[n] if n >= 0 else None for n in slots], ids)
                if ids == WOLF:
                    self.assertEqual(path.read_bytes(), before)
        self.assertEqual(saves()[NAME].read_bytes(), before)

    @unittest.skipUnless(NAME in saves() and os.access(ROOT/"tools/emu/harness", os.X_OK),
                         "needs mGBA and the local trial battery")
    def test_cartridge(self):
        # Drive both ROMs with the example. No browser data in this test,
        # so assert only the independent cartridge observations.
        rec = outfits.trial(WOLF, PACT)
        stage = projects.launch(dict(project=rec, save=NAME))
        tape = base64.b64encode(b"".join(inputs(rec)))
        data = compare.replay(tape, NAME, [], stage["setup"], gear=PACT, equipment_sample="00"*(48*16))
        battle = data["equipment"]["battle"]
        self.assertEqual([r["power"] for r in battle["original"]["rolls"]], [86, 86, 86])
        self.assertEqual([r["power"] for r in battle["edited"]["rolls"]], [105, 101, 101])
        for run in battle.values():
            self.assertEqual(run["contactUpdates"], 27)
            self.assertEqual([m["power"] for m in run["motion"]], [86])
            self.assertEqual(run["hitCount"], 1)
            hit, = run["hits"]
            self.assertEqual((hit["target"], hit["before"], hit["damage"], hit["stored"]),
                             ("part", 8004, 172, 7832))
        self.assertEqual((battle["original"]["life"], battle["edited"]["life"]), (384, 353))


if __name__ == "__main__":
    unittest.main()

"""Read-only integration tests against the local game's existing decoders."""
import argparse
import base64
from collections import Counter
import gzip
from pathlib import Path
import re
import sys
import unittest

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build as storymap  # noqa: E402


class IndexTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = storymap.collect(ROOT, BANK)
        cls.rows = cls.data["rows"]

    def test_every_packet(self):
        gcx = storymap.gcx
        image = gcx.Image(gcx.load_rom())
        self.assertEqual(set(self.data["procs"]),
                         {i+1 for i, slot in enumerate(image.procs) if slot or i == 0})
        self.assertEqual(len({r["at"] for r in self.rows[1:]}), len(self.rows)-1)
        for i, r in enumerate(self.rows[1:], 1):
            address = r["at"]-gcx.ROM_BASE
            start, size = gcx.length(image.rom, image.proc_address(r["p"]-1))
            self.assertTrue(start <= address < start+size)
            opcode = image.rom[address] >> 4
            if "call" in r:
                self.assertEqual(opcode, 7)
                q, _ = gcx.length(image.rom, address)
                self.assertEqual(int.from_bytes(image.rom[q:q+2], "little"), r["call"])
            elif r["kind"] == "test":
                self.assertEqual(opcode, 6 if r["arm"] == "if" else 5)
            elif "dest" in r:
                self.assertEqual(opcode, 3)
            for name, kind in (("guards", "test"), ("stops", "return")):
                for j in r.get(name, []):
                    self.assertLess(abs(j), i)
                    self.assertEqual(self.rows[abs(j)]["kind"], kind)
                    self.assertEqual(self.rows[abs(j)]["p"], r["p"])

    def test_progress_agrees_with_story(self):
        import story
        setters, _, _ = story.scan()
        expected = Counter((p, n) for n, sites in setters.items() for p in sites)
        actual = Counter((r["p"], r["args"][0]) for r in self.rows[1:]
                         if r.get("call") == 875 and isinstance(r["args"][0], int))
        self.assertEqual(actual, expected)

    def test_director_bindings(self):
        import cutscenes
        starts = cutscenes.scan()["starts"]
        events = [r for r in self.rows[1:] if "event" in r]
        self.assertEqual(Counter((r["event"], r["proc"], r["onfinish"]) for r in starts),
                         Counter((r["event"], r["p"], r["finish"]) for r in events if "runs" in r))
        for r in events:
            if "runs" not in r:
                self.assertNotIsInstance(r["step"], int)
            for m in r.get("runs", []):
                self.assertIn(m["target"], r["refs"])
                self.assertIn(m["target"], self.data["procs"])
                self.assertGreaterEqual(m["step"], r["step"])
                decoded = cutscenes.message(m["at"])
                self.assertEqual(m["who"], decoded["args"][0] & 0xffff)
                self.assertEqual(m["args"], decoded["args"][1:])

    def test_scene_identity(self):
        # Recomputed door-component ordinals are not stable label IDs.
        labels = storymap.areas.vision_labels()[2]
        for p, label in labels.items():
            if p in self.data["scenes"]:
                self.assertEqual(self.data["scenes"][p]["detail"], label["label"])
        self.assertIn(5764, self.data["scenes"])

    def test_indexed_alias_and_live_storage(self):
        self.assertEqual(storymap.physical("r708", 5, 7, 4, 1),
                         storymap.physical("r708", 6, 0, 4))
        self.assertEqual(storymap.physical("gs", 4, None, 1, 2),
                         storymap.physical("gs", 8, None, 1))
        path = Path(storymap.saves.TEMPLATE)
        if not path.is_file():
            self.skipTest("No local reference battery")
        s = storymap.snapshot(path, self.data)
        expected = storymap.saves.fields(storymap.saves.current(storymap.saves.read_sav(path)))
        self.assertEqual(s["values"][storymap.STORY], expected["story"])
        self.assertEqual(s["scene"], expected["scene"])
        self.assertFalse(any(k.startswith("r700:") or "(" in k for k in s["values"]))

    def test_reference_packet(self):
        # Synthetic GCL byte arrays, flag boundary, state-dependent outputs,
        # computed index with a separate source field, and nonzero start.
        def command(key, operands):
            args = bytes([6]) + key.to_bytes(2, "little") + bytes(operands)
            payload = bytes([0x45, 0xb7, len(args)]) + args
            return bytes([0x6d, len(payload)]) + payload

        packet = b"".join([
            command(0x7935, [0x22, 0, 0, 0x30, 0xc3, 0xc1, 0xc6, 0xc9]),
            command(0x1e6e, [0x12, 0x10, 0, 0x50]),
            command(0x39c6, [0x11, 0, 0, 0x60]),
            command(0x7935, [0x24, 7, 0, 0x40, 0xc3, 0xc1, 0xc2, 0xc1]),
            command(0x7935, [0x22, 0, 0, 0x70, 0xc3, 0x12, 0, 0, 0x71, 0x12, 0, 0, 0x72]),
            command(0x7935, [0x28, 0, 0, 4, 0xc5, 0xc3, 0xc6, 0xc9]),
        ])
        index = storymap.Index.__new__(storymap.Index)
        index.b, index.pid, index.rows = packet, 1, [None]
        index.names, index.fields, index.opaque = {}, {}, 0
        index.block(storymap.gclview.block(packet, 0, len(packet)), 0, [], [])
        self.assertEqual([r["outputs"] for r in index.rows[1:]], [
            ["r708:0x30:t2", "r708:0x31:t2"], ["r700:0x50:t2"], ["r708:0x60:t1"],
            ["r708:0x40.7:t4", "r708:0x41.0:t4"], ["r708:0x70:t2(2)"],
            ["r708:0xc:t8", "r708:0x10:t8"],
        ])
        self.assertEqual(index.rows[5]["args"][1][2], "r708:0x71:t2")
        self.assertEqual(index.rows[5]["args"][2], "r708:0x72:t2")
        regions = {"r708": bytes([0, 128])}
        self.assertEqual(storymap.read_field(regions, "r708:0x0:t1"), -32768)
        self.assertEqual(storymap.read_field(regions, "r708:0x1.7:t4"), 1)
        self.assertIsNone(storymap.read_field(regions, "r708:0x1:t1"))
        self.assertNotEqual(storymap.physical("r708", 4, 7, 4, 1),
                            storymap.physical("r708", 4, 7, 4, 2))

    def test_native_output_coverage(self):
        keys = {0x7935: "ScriptUtility_WriteValuesToReference", 0x1e6e: "GameFlag_TestFromScript",
                0x39c6: "ScriptUtility_WritePauseLatchToReference"}
        for key, callback in keys.items():
            self.assertEqual(self.data["registry"][key]["cb"], callback)
        counts = Counter()
        for r in self.rows[1:]:
            if r.get("key") not in keys or r["kind"] != "command":
                continue
            counts[r["key"]] += 1
            self.assertEqual(r["outputs"][0], r["args"][1])
            self.assertEqual(len(r["outputs"]), len(r["args"])-2 if r["key"] == 0x7935 else 1)
            self.assertEqual(len(set(r["outputs"])), len(r["outputs"]))
            self.assertTrue(all(k in self.data["fields"] for k in r["outputs"]))
        self.assertEqual(counts, {0x7935: 74, 0x1e6e: 9, 0x39c6: 1})
        excluded = {k for k, m in self.data["fields"].items() if m.get("outputOnly")}
        self.assertTrue(excluded)
        for snapshot in self.data["bank"]:
            self.assertTrue(excluded.isdisjoint(snapshot["values"]))

    def test_self_contained(self):
        payload = storymap.encode(self.data)
        html = storymap.page(payload)
        b64 = re.search(r'application/octet-stream">([^<]+)</script>', html)[1]
        self.assertEqual(gzip.decompress(base64.b64decode(b64)), payload)
        self.assertNotIn(str(ROOT.resolve()).encode(), payload)
        self.assertNotIn("<script src", html)
        self.assertNotIn("fetch(", html)
        self.assertNotIn("{{payload}}", html)
        for s in self.data["bank"]:
            self.assertEqual(set(s), {"id", "copy", "scene", "values"})
            self.assertTrue(s["id"].isdecimal())
            self.assertTrue(all(isinstance(n, int) for n in s["values"].values()))


ROOT, BANK = storymap.HERE.parents[1], None
if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--bank", type=Path)
    args, remaining = parser.parse_known_args()
    ROOT, BANK = args.root, args.bank
    unittest.main(argv=[sys.argv[0], *remaining])

"""Trilogy file discovery and independent registry and script timestamps."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from tools.assets import registry_time as stamp
from tools.trilogy import layout


class RegistryTests(unittest.TestCase):
    def test_shape_alone_identifies_the_trailer(self):
        actors = b"".join(struct.pack("<II", i, layout.ROM + 1 + i*12) for i in range(1, 360))
        end = bytes(8) + struct.pack("<I", 42)
        data = b"prefix.." + actors + end
        registry = layout.registry(data)
        self.assertEqual((len(registry.handlers), registry.stamp), (359, 42))
        self.assertEqual(registry.offset, 8)
        self.assertEqual(registry.at, len(data) - 4)
        for bad in (data[:-1], data + data, data[:-8] + b"\1" + data[-7:]):
            with self.assertRaises(ValueError):
                layout.registry(bad)

    def test_timestamp_has_a_real_editable_representation(self):
        for when, seconds in (("1970-01-01T00:00:00Z", 0), ("2005-06-19T09:57:53Z", 0x42b541a1),
                              ("2106-02-07T06:28:15Z", 0xffffffff)):
            raw = struct.pack("<I", seconds)
            files = stamp.decode(raw)
            self.assertEqual(files[stamp.NAME], (when + "\n").encode())
            self.assertEqual(stamp.encode(files), raw)
        for text in (b"2003-02-29T00:00:00Z", b"2106-02-07T06:28:16Z", b"1945-10-23T00:00:00Z",
                     b"2005-06-19 09:57:53", b"42b541a1"):
            with self.assertRaises(ValueError):
                stamp.encode({stamp.NAME: text})

    def test_zip_needs_one_game(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "sample.zip"
            with ZipFile(path, "w") as f:
                f.writestr("test.gba", b"short")
            with self.assertRaises(ValueError):
                layout.read(path)


@unittest.skipUnless((ROOT / "baserom.gba").is_file(), "requires local U33J")
class LayoutTests(unittest.TestCase):
    def setUp(self):
        self.data = layout.read(ROOT / "baserom.gba")

    def test_two_independent_dates(self):
        actors, script = layout.registry(self.data), layout.scripts(self.data)
        self.assertEqual((actors.at + layout.ROM, len(actors.handlers)), (stamp.START, 722))
        self.assertEqual((script.image + layout.ROM, script.base + layout.ROM), (0x08d5a85c, 0x08d6b1e4))
        self.assertEqual((len(script.units), script.slots, script.text_count), (5617, 16992, 9977))
        self.assertEqual((script.stamp, actors.stamp), (0x42a05217, 0x42b541a1))
        edited = bytearray(self.data)
        edited[actors.at:actors.at+4] = stamp.encode({stamp.NAME:b"2005-07-01T01:02:03Z"})
        self.assertEqual(stamp.utc(layout.registry(edited).stamp), "2005-07-01T01:02:03Z")
        self.assertEqual(layout.scripts(edited), script)

    def test_reject_inconsistent_offsets(self):
        bank = layout.scripts(self.data)
        for offset in (bank.base, bank.size_header, bank.image + 4, bank.base - 4):
            bad = bytearray(self.data)
            struct.pack_into("<I", bad, offset, 0xfffffff0)
            with self.assertRaises(ValueError):
                layout.scripts(bad)


if __name__ == "__main__":
    unittest.main()

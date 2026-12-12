"""GCX signature, alignment and the fourth section boundary."""
import os
from pathlib import Path
import shutil
import struct
import unittest

from tools.gclsubset import project as p, structure


class StructuralFields(unittest.TestCase):
    def test_alignments(self):
        for n, suffix in enumerate((b"", b"F", b"FO", b"FON")):
            end = 52-n
            self.assertEqual(structure.alignment(end), suffix)
            sample = bytearray(60)
            struct.pack_into("<4I", sample, 12, 44, 16, 20, 40)
            sample[32:end-1] = b"x" * (end-1-32)
            sample[end:52] = suffix
            info = structure.inspect(sample, 0, 12)
            self.assertEqual((info["textEnd"], info["alignmentBytes"]), (end, n))
            sample[51] = 65
            with self.assertRaisesRegex(ValueError, "alignment"):
                structure.inspect(sample, 0, 12)

    def test_time_limits(self):
        self.assertEqual(structure.signature("1970-01-01T00:00:00Z"), bytes(4))
        self.assertEqual(structure.signature("2106-02-07T06:28:15Z"), bytes([255])*4)
        for value in (None, 3, "2005-06-03", "2005-02-30T12:50:31Z",
                      "2005-06-03 12:50:31Z", "2106-02-07T06:28:16Z"):
            with self.assertRaisesRegex(ValueError, "UTC"):
                structure.signature(value)


BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class StockBank(unittest.TestCase):
    def test_layout(self):
        data = p._bank().rom
        info = structure.inspect(data, p.gcx.IMAGE-p.ROM, p.TEXT-p.ROM)
        self.assertEqual(info["textEnd"]+p.ROM, p.TEXT_END)
        self.assertEqual(info["alignmentBytes"], 2)
        self.assertEqual(info["bodySizeAt"]-info["sectionThree"], 4)
        self.assertEqual(info["saveSignatureUtc"], structure.U33J_SIGNATURE_UTC)
        self.assertEqual(p.summary()["unknownBytes"], 4)
        self.assertEqual(p.summary()["preservedBytes"], 0)

    def test_separate_main_save(self):
        stamp = "2005-06-03T12:50:32Z"
        baseline = p._bank().rom
        start = p.gcx.IMAGE-p.ROM
        image, info = p.rebuild({}, layout="linked", save_signature_utc=stamp)
        self.assertEqual(image[:start], baseline[:start])
        self.assertEqual(image[start:start+4], structure.signature(stamp))
        self.assertNotEqual(image[start:start+4], baseline[start:start+4])
        self.assertEqual(image[start+4:], baseline[start+4:])
        self.assertEqual(info["saveSignatureUtc"], stamp)
        self.assertEqual(info["ranges"], [dict(start=p.gcx.IMAGE, end=p.DIRECTORY, what="save signature")])
        with self.assertRaisesRegex(ValueError, "redirect"):
            p.rebuild({}, layout="redirect", save_signature_utc=stamp)

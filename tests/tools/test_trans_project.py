"""Use a local patch and ROM for the end-to-end tests. Never fetch either."""
import csv
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from tools.ips import apply_ips, ips_patch
from tools.trans import graphics, project as p, strings
from tools.assets import sprites
from tools.emu.harness_path import harness


class ComponentTests(unittest.TestCase):
    def test_ips(self):
        src = bytes(6)
        run = bytes.fromhex("000002 0000 0003 4A")
        data = b"PATCH" + run + b"EOF"
        self.assertEqual(apply_ips(src, data + b"\0\0\6"), b"\0\0JJJ\0")
        self.assertEqual(apply_ips(src, ips_patch(src, b"abcdef")), b"abcdef")
        for patch in (data[1:], data[:-1], data+b"\0\0\5", data+b"!", b"PATCH\0\0\0\0\0\0\0AEOF",
                      b"PATCH\0\0\5\0\2XXEOF"):
            with self.assertRaises(ValueError):
                apply_ips(src, patch)

    def test_overlap(self):
        for pair in ((b"..CC", b".DD."), (b"..CC", b"..CC")):
            layers = p.Layers(b"....")
            layers.add("first", pair[0], {})
            with self.assertRaisesRegex(ValueError, "overlap"):
                layers.add("second", pair[1], {})
        self.assertEqual(strings._holes([(0, 3), (7, strings.END-strings.DATA)]), [(3, 7)])
        for occupied in [[(-1, 3)], [(0, 9), (4, 5)], [(3, 3)]]:
            with self.assertRaises(ValueError):
                strings._holes(occupied)

    def test_string_escape(self):
        self.assertEqual(strings.encode(r"Move\nnow"), b"Move\nnow\0")
        for text in ("raw\0", "bad\nnewline", "bad\tfield", r"bad\x00", r"\q", "foo\\"):
            with self.assertRaises(ValueError):
                strings.encode(text)


PATCH = Path(os.environ.get("BOKTAI_ENGLISH_IPS", ROOT.parent / "boktai3trans/ips/latest_translation.ips"))
BUILT = (ROOT / "build/boktai3.elf").is_file()
BATTERY = ROOT / "tests/saves/ShinBok2.sav"


@unittest.skipUnless(PATCH.is_file() and (ROOT / "baserom.gba").is_file(), "needs local translation IPS and U33J")
class EnglishTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        tmp = tempfile.TemporaryDirectory(dir=ROOT / "build")
        cls.addClassCleanup(tmp.cleanup)
        cls.root = Path(tmp.name)
        cls.work = cls.root / "src"
        cls.report = p.extract(PATCH, cls.work)
        cls.stock = p.load_rom()
        cls.release = apply_ips(cls.stock, PATCH.read_bytes())

    def test_conversion(self):
        self.assertEqual(self.report["sha1"], p.RELEASE)
        totals = self.report["layers"]
        self.assertEqual({k: x["sha1"] for k, x in totals.items()}, p.LAYER_IMAGES)
        self.assertEqual(sum(r["changed"] for r in totals.values()), 394034)
        self.assertEqual(totals["game_script"]["fixedTables"], 82)
        self.assertEqual(totals["game_script"]["strings"], 9895)
        again, _ = p.build_project(self.work, archive=True, layers=reversed(p.LAYER_IMAGES))
        self.assertEqual(again, self.release)
        with self.assertRaises(ValueError):
            p.extract(PATCH, self.work)

    def test_expansion(self):
        chosen = 1186
        text = "Extra room " * 128
        out, detail = p.build_project(self.work, layers=["game_script"], edits={chosen:text})
        changed = detail["layers"]["game_script"]
        self.assertEqual([r["id"] for r in changed["moved"]], [chosen])
        self.assertEqual(strings.read(out, chosen).text, text)
        for k, (a, b) in strings.fixed_blocks(self.stock).items():
            self.assertEqual(self.stock[strings.DATA+a:strings.DATA+b], out[strings.DATA+a:strings.DATA+b], k)
        with self.assertRaisesRegex(ValueError, "string"):
            p.build_project(self.work, archive=True, edits={next(iter(strings.fixed_blocks(self.stock))):"x"})

    def test_map_parts(self):
        name = "map_names"
        art = json.loads((self.work / "art" / (name + ".json")).read_text())
        parts = art["frames"]["30"]["parts"]
        parts.append(dict(parts[-1], x=60))
        edited, report = graphics.build(self.stock, name, art)
        self.assertEqual(report["expandedBytes"], 9*8)
        start = graphics._resource(edited, 0xcb05, 0xa2db)
        sheet = sprites.Package(memoryview(edited)[start:])
        frame = list(sheet.frames())[30]
        self.assertEqual(len(list(sheet.parts(frame))), 9)
        self.assertEqual(list(sheet.parts(frame))[-1]["x"], 60)
        parts[-1]["tile"] = sheet.ntiles
        with self.assertRaisesRegex(ValueError, "tile"):
            graphics.build(self.stock, name, art)

    @unittest.skipUnless(BUILT, "needs make")
    def test_revised(self):
        dest = self.root / "revision.ips"
        info = p.write_patch(self.work, dest, revised=True)
        edited = apply_ips(self.stock, dest.read_bytes())
        self.assertEqual(edited[0xf00000:0xf00020], self.stock[0xf00000:0xf00020])
        self.assertEqual(info["layers"]["pause_labels"]["tiles"], 18)
        self.assertIn("BACK", info["layers"]["button_hints"]["labels"])
        self.assertEqual(info["layers"]["bike_labels"]["resource"], "1289")
        self.assertIn(52, info["layers"]["bike_labels"]["frames"])
        self.assertIn("wear", strings.read(edited, 1186).text)
        self.assertIn(r"\nto wake up.", strings.read(edited, 1298).text)
        self.assertIn("Borrowed", strings.read(self.release, 5095).text)
        self.assertEqual(strings.read(edited, 5095).text, r"Dark Loan  <VAR=9> Soll\nPunished   <VAR=10> times")
        self.assertEqual(strings.read(edited, 1185).text, strings.read(self.release, 1185).text)
        for entry in info["layers"]["config_menu_fix"]["functions"].values():
            self.assertLessEqual(entry["bytes"], entry["capacity"])

    def _settings(self, image):
        with tempfile.TemporaryDirectory(dir=self.root) as tmp:
            here = Path(tmp)
            cmd = ["trace off", "rtc 1763035200", "lux 232", "tick 08219B24",
                   "probe cursor 0817597C", "probe bounds 08175A8C"]
            for key, length in (("NONE",942), ("A",6), ("NONE",144), ("START",6), ("NONE",144),
                                ("A",6), ("NONE",135), ("A",6), ("NONE",300)):
                cmd.append(f"holdt {key} {length}")
            cmd.append("shot start")
            for i, item in enumerate("START:70 L L L L:72 A:50 DOWN DOWN UP UP RIGHT:65 B:40".split()):
                key, _, wait = item.partition(":")
                cmd.extend([f"holdt {key} 3", f"holdt NONE {wait or 28}", f"shot snap{i:02}"])
            (here/"game.gba").write_bytes(image)
            (here/"commands").write_text("\n".join(cmd)+"\n")
            env = {k:v for k,v in os.environ.items() if not k.startswith("BOKTAI3_")}
            env.update(BOKTAI3_SAV=str(BATTERY), BOKTAI3_NO_COVERAGE="1")
            subprocess.run([harness(), here/"game.gba", here/"commands", here], env=env, check=True,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=35)
            with (here/"probes.tsv").open() as fp:
                calls = [r["probe"] for r in csv.DictReader(fp, delimiter="\t")]
            self.assertGreaterEqual(calls.count("cursor"), 8)
            self.assertGreaterEqual(calls.count("bounds"), 3)
            shots = {f.name: f.read_bytes() for f in here.glob("*.ppm")}
            self.assertEqual(len(shots), 13)
            self.assertNotEqual(shots["snap09.ppm"], shots["snap10.ppm"])
            return shots

    @unittest.skipUnless(BUILT and BATTERY.is_file() and os.access(ROOT/"tools/emu/harness", os.X_OK)
                         and os.environ.get("BOKTAI3_EMU_TESTS"),
                         "needs build, local battery, harness and BOKTAI3_EMU_TESTS=1 (two emulator runs)")
    def test_c_hook_navigation(self):
        fresh, _ = p.build_project(self.work)
        self.assertNotEqual(fresh, self.release)
        self.assertEqual(self._settings(self.release), self._settings(fresh))


if __name__ == "__main__":
    unittest.main()

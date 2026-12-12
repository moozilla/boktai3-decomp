"""Rebuild local cartridges and test real script edits on the mGBA frame clock."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from tools.emu.harness_path import harness
from tools.trilogy.layout import read
from tools.trilogy.scripts import Project
from tools.ips import ips_patch

ORIGINAL = ROOT / "baserom.gba"
EXTRA = os.environ.get("BOKTAI_TRILOGY")


def screens(image, frames):
    """Observe each frame number directly rather than searching for a match."""
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as folder:
        work = Path(folder)
        commands = ["trace off", "rtc 1763035200", "lux 232"]
        previous = 0
        for n in sorted(set(frames)):
            commands += [f"wait {n-previous}", f"shot {n}"]
            previous = n
        (work / "test.gba").write_bytes(image)
        (work / "test.txt").write_text("\n".join(commands)+"\n")
        env = {k: v for k, v in os.environ.items() if not k.startswith("BOKTAI3_")}
        env["BOKTAI3_NO_COVERAGE"] = "1"
        subprocess.run([harness(), work / "test.gba", work / "test.txt", work], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True, timeout=25)
        return {n:hashlib.sha256((work / f"{n}.ppm").read_bytes()).hexdigest() for n in frames}


@unittest.skipUnless(ORIGINAL.is_file() and shutil.which("node"), "needs U33J and Node")
class ProjectTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.game = Project(read(ORIGINAL))

    def test_source_is_sufficient_to_link_without_any_original_packets(self):
        game = self.game
        self.assertEqual(game.report()["executable"], 560840)
        self.assertFalse(game.unresolved)
        with tempfile.TemporaryDirectory(dir=ROOT / "build") as work:
            folder = Path(work)/"src"
            self.assertEqual(game.extract(folder, [0, 1430]), 2)
            self.assertEqual(game.changes(folder), {})
            self.assertEqual(game.rebuild({})[0], game.image)
            path = folder / "1430.gcl"
            path.write_text(path.read_text().replace("@1439();", "@1469();"))
            edits = game.changes(folder)
            self.assertEqual(list(edits), [1430])
            new, info = game.rebuild(edits)
            self.assertFalse(info["moved"])
            self.assertLess(len(ips_patch(game.image, new)), 32)
            self.assertEqual(Project(new).record(1430)["source"], edits[1430])
            manifest = folder/"index.json"
            meta = json.loads(manifest.read_text())
            meta["sha256"] = "0" * 64
            manifest.write_text(json.dumps(meta))
            with self.assertRaisesRegex(ValueError, "different cartridge"):
                game.changes(folder)

    def test_reject_new_unresolved_targets(self):
        with self.assertRaisesRegex(ValueError, "unknown calls"):
            self.game.rebuild({1430:"proc 1430 { @32767(); }"})

    def test_extra_declaration_cannot_replace_another_procedure(self):
        with self.assertRaisesRegex(ValueError, "identity"):
            self.game.rebuild({1:"proc 2 {}"})
        with self.assertRaisesRegex(ValueError, "target"):
            self.game.rebuild({65535:"proc 65535 {}"})

    def test_automatic_growth_and_refusal_if_tail_occupied(self):
        game = self.game
        source = game.record(1430)["source"].replace("@1439();", '@1469(); print("GCL");')
        new, info = game.rebuild({1430:source})
        self.assertTrue(info["moved"])
        self.assertEqual(len(new), len(game.image))
        self.assertEqual(Project(new).record(1430)["calls"], [540, 1431, 1469])
        busy = Project(game.image[:-1]+b"\x01")
        with self.assertRaisesRegex(ValueError, "unused space"):
            busy.rebuild({1430:source})


@unittest.skipUnless(EXTRA and shutil.which("node"), "set BOKTAI_TRILOGY to a local cartridge directory")
class TrilogyIntegrationTests(unittest.TestCase):
    def test_local_images(self):
        inputs = [p for p in Path(EXTRA).iterdir() if p.suffix.lower() in (".zip", ".gba")]
        self.assertTrue(inputs)
        for path in inputs:
            g = Project(read(path))
            with self.subTest(game=g.game, revision=g.revision):
                self.assertFalse(g.unresolved)
                original, _ = g.rebuild({})
                self.assertEqual(hashlib.sha256(original).digest(), hashlib.sha256(g.image).digest())
                moved, info = g.rebuild({}, relocate=True)
                self.assertTrue(info["moved"])
                self.assertEqual(Project(moved).records, g.records)
                frames = [90, 180, 300, 600, 900]
                if g.game in ("U3IE", "U32E", "U33J"):
                    frames = list(range(60, 961, 30))
                base = screens(original, frames)
                self.assertGreater(len(set(base.values())), 1)
                self.assertEqual(screens(moved, frames), base)
                if g.game in ("U3IE", "U32E"):
                    target, template = {"U3IE":(16060, "-o({})"), "U32E":(13805, "return({})")}[g.game]
                    src = g.record(target)["source"]
                    self.assertEqual(src.count(template.format(120)), 1)
                    for ticks in (60, 300):
                        edited = src.replace(template.format(120), template.format(ticks))
                        changed, report = g.rebuild({target:edited})
                        self.assertEqual(report["moved"], ticks > 120)
                        target_frame = 450 + ticks - 120
                        trial = screens(changed, [450, target_frame])
                        self.assertNotEqual(trial[450], base[450])
                        self.assertEqual(trial[target_frame], base[450])
                if g.game == "U33J":
                    src = g.record(1430)["source"]
                    for change in ("@1469();", '@1469(); print("GCL");'):
                        changed, _ = g.rebuild({1430:src.replace("@1439();", change)})
                        self.assertNotEqual(screens(changed, [450])[450], base[450])


if __name__ == "__main__":
    unittest.main()

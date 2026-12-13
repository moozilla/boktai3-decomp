"""Restoring a route should never publish its staging or overwrite another trial."""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from tools.gclsubset import dialogue, project
from tools.showcase import restorations
from tools.trans import strings


class Restorations(unittest.TestCase):
    @unittest.skipUnless(restorations.REVISION.is_file(), "the local after-count rewording is not present")
    def test_new_reading_is_optional_and_respects_message_boundaries(self):
        rows = strings.edits_from_file(restorations.REVISION)
        self.assertEqual(len(rows), 32)
        self.assertFalse(rows.keys() & {52, 59, 68, 81, 89, 96, 117, 125})
        for key, text in rows.items():
            with self.subTest(key=key):
                data, layout = dialogue.encode(text)
                self.assertEqual(strings.encode(text), data)
                self.assertFalse(layout["complete"])
                self.assertLessEqual(max(layout["widths"]), 28)

    def test_keep_unrelated_files(self):
        with tempfile.TemporaryDirectory() as directory:
            name = Path(directory) / "mine.json"
            restorations.save(name, b"one", False)
            restorations.save(name, b"one", False)
            with self.assertRaises(ValueError):
                restorations.save(name, b"two", False)
            self.assertEqual(name.read_bytes(), b"one")
            restorations.save(name, b"two", True)
            self.assertEqual(name.read_bytes(), b"two")

    @unittest.skipUnless((ROOT / "baserom.gba").is_file() and shutil.which("node"), "needs U33J and Node")
    def test_each_release_includes_only_the_selected_operators(self):
        from tools.ips import apply_ips
        releases = restorations.releases()
        self.assertEqual({k: len(v) for k, v in releases.items()},
                         {"after-count": 36, "sun-bridge": 14, "two-photos": 14, "fourth-reward": 14})
        stock = project._bank().rom
        forward = reverse = stock
        for patch in releases.values():
            forward = apply_ips(forward, patch)
        for patch in reversed(list(releases.values())):
            reverse = apply_ips(reverse, patch)
        self.assertEqual(forward, reverse)
        self.assertEqual(sum(a != b for a, b in zip(stock, forward)), 11)
        jp = restorations.cases()
        self.assertNotIn("english", jp["after-count-girl"])
        self.assertEqual(jp["sun-bridge"]["timing"], "cartridge")
        en = restorations.cases(english=True)
        self.assertNotIn("rewards", en["prison-guardian"])
        self.assertEqual([r["id"] for r in en["fourth-reward"]["scripts"]], [2810])
        take = en["after-count"]
        self.assertEqual(take["save"], "0015.sav")
        self.assertEqual(take["ready"], 2125)
        self.assertEqual([record["id"] for record in take["scripts"]], [3004, 3120, 3121, 3122])
        self.assertEqual(take["steps"], restorations.conversations(revise=False)["steps"])
        self.assertEqual(sum(s["frames"] for s in take["steps"]), take["chapters"][-1]["at"])
        self.assertEqual(take["chapters"][-1]["at"], 6083)


if __name__ == "__main__":
    unittest.main()

"""One-byte fix, isolated GCL experiment, and retail sensor trace."""
import os
from pathlib import Path
import shutil
import unittest

from tools.gclsubset import project, sunbridge


class Bridge(unittest.TestCase):
    def test_sensor_and_contact_clocks(self):
        def count(rows, command):
            return sum(int(line.split()[-1]) for line in rows if line.startswith(command))

        for offset in (-1, 0, 1):
            lines = sunbridge.sensor_trace(offset=offset).splitlines()
            self.assertEqual(count(lines[:lines.index("lux 210")], "holdt "), 2365)
            self.assertEqual(count(lines, "holdt DOWN+LEFT"), 66)
            self.assertEqual(count(lines, "holdt "), 2539 + offset)
            self.assertFalse(any(line.startswith(("poke", "write", "load")) for line in lines))
            trial = sunbridge.sensor_trial(offset=offset)
            self.assertEqual([r["id"] for r in trial["scripts"]], [2799, 3511])
            self.assertNotIn("rainnot", trial["scripts"][1]["source"])
            self.assertEqual(sum(s["frames"] for s in trial["steps"] if s["solar"] == 232),
                             trial["ready"])
            self.assertEqual(sum(s["frames"] for s in trial["steps"]), 2509 + offset)
            self.assertEqual(trial["steps"][-2], dict(keys="down+left", frames=31, solar=210))
        for bad in (True, -2, 2, None):
            with self.assertRaises(ValueError):
                sunbridge.sensor_trace(offset=bad)
            with self.assertRaises(ValueError):
                sunbridge.trial(offset=bad)

    @unittest.skipUnless(Path(os.environ.get("BOKTAI3_ROM", project.ROOT / "baserom.gba")).is_file()
                         and shutil.which("node"), "needs baserom.gba and node")
    def test_bridge_ips_and_timed_charm(self):
        original = project._bank().rom
        index = 0xde14f4
        self.assertEqual(original[index], 0xb6)
        changes = sunbridge.edits()
        self.assertEqual(set(changes), {1074})
        self.assertIn("if ($sun_bridge_active == 1)", changes[1074])
        image, _ = project.rebuild(changes, layout="overlay")
        self.assertEqual(image, original[:index] + b"\xab" + original[index+1:])
        self.assertEqual(sunbridge.ips(), b"PATCH\xde\x14\xf4\x00\x01\xabEOF")
        for offset in (-1, 0, 1):
            trial = sunbridge.trial(offset=offset)
            other = sunbridge.trial(offset=offset, fixed=True)
            self.assertEqual(trial["steps"], other["steps"])
            self.assertEqual(sum(s["frames"] for s in trial["steps"]), 1770)
            self.assertEqual(trial["scripts"], other["scripts"][:2])
            self.assertIn(f"-delay({376 + offset})", trial["scripts"][1]["source"])
            self.assertEqual(other["scripts"][2], dict(id=1074, source=changes[1074]))
            sources = {r["id"]: r["source"] for r in other["scripts"]}
            image, _ = project.rebuild(sources, layout="redirect")
            self.assertEqual(image[index], 0xb6)

"""The scene table is re-created from JSON apart from the GCL compiler."""
import csv
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

from tools.gclsubset import director as d, project as p

BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))
HARNESS = p.ROOT / "tools/emu/harness"


def wait(frames):
    return dict(kind="director", command="wait", advance=True, frames=frames)


class MessageTest(unittest.TestCase):
    def test_synthetic_records(self):
        data = d._pack_message(wait(17))
        self.assertEqual(d.HEADER.unpack_from(data), (0x4e69, 1, 1, 0, 1, 2))
        self.assertEqual(data[8:], bytes((17, 0, 0, 0)))
        cmd = dict(kind="director", command="run", binding="0xFFFF", args=[-2], unknown4=3)
        data = d._pack_message(cmd)
        self.assertEqual(d.HEADER.unpack_from(data), (0x4e69, 1, 0, 3, 0, 2))
        self.assertEqual(d._message(0x4e69, 1, 0, 3, 0, [-1, -2]), cmd)
        self.assertEqual(d._pack_message(dict(kind="camera", command="pan_to", x=-8, y=90, z=3, frames=12))[8:],
                         bytes((248, 255, 90, 0, 3, 0, 12, 0)))

    def test_reject_unsafe_shapes(self):
        for cmd in (wait(-1), wait(32768), wait(1.5), dict(wait(1), extra=42),
                    dict(wait(1), command="unknown"),
                    dict(kind="director", command="run", binding="0x5555", args=[0]*9)):
            with self.subTest(cmd=cmd), self.assertRaises(ValueError):
                d._pack_message(cmd)
        with self.assertRaisesRegex(ValueError, "queue"):
            d._link([dict(id=0, steps=[[wait(3)]*5])], d.START)


@unittest.skipUnless(BASE.is_file(), "needs baserom.gba")
class DirectorCodecTest(unittest.TestCase):
    def test_all_scenes_through_json(self):
        raw = BASE.read_bytes()[d.START-p.ROM:d.END-p.ROM]
        scenes = d.decode(raw)
        self.assertEqual(len(scenes), 240)
        self.assertEqual(sum(len(scene["steps"]) for scene in scenes), 3651)
        messages = [m for scene in scenes for step in scene["steps"] for m in step]
        self.assertEqual(len(messages), 7790)
        self.assertEqual(sum("unknown4" in m for m in messages), 404)
        encoded = d.encode(json.loads(json.dumps(scenes)))
        self.assertEqual(encoded, raw)
        bad = bytearray(raw)
        bad[-4:] = bad[-8:-4]
        with self.assertRaisesRegex(ValueError, "duplicate"):
            d.decode(bad)
        bad[-4:] = bytes(4)
        with self.assertRaisesRegex(ValueError, "pointer"):
            d.decode(bad)


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class DirectorEditTest(unittest.TestCase):
    def test_bindings_and_resume(self):
        stats = d.summary()
        self.assertEqual((stats["starts"], stats["startedScenes"]), (230, 220))
        self.assertEqual((stats["resumedScenes"], stats["choices"]), (10, 20))
        self.assertEqual(d.describe(0)["packets"][0]["targets"], [1675])
        self.assertEqual([b["step"] for b in d.describe(24)["choices"]], [5, 18])
        self.assertFalse(d.describe(52)["starts"])
        for i in range(240):
            scene = d.describe(i)
            if scene["starts"]:
                self.assertTrue(all(packet["targets"] for packet in scene["packets"] if "targets" in packet))

    def test_preserves_link_player_alias_and_short_fade(self):
        raw = BASE.read_bytes()
        scene = d.describe(5)["source"]
        scene["steps"][0][0]["unknown4"] = 1
        with self.assertRaisesRegex(ValueError, "shared"):
            d.rebuild({5: scene}, layout="inline")
        rom, info = d.rebuild({5: scene})
        a = d.SHARED-p.ROM
        self.assertEqual(raw[a:a+8], rom[a:a+8])
        self.assertEqual(info["changes"][0]["layout"], "redirect")
        self.assertEqual(d._Reader(rom, p.ROM).scene(5)[0], scene)
        scene = d.describe(126)["source"]
        scene["steps"][25].insert(1, scene["steps"][26][0])
        with self.assertRaisesRegex(ValueError, "short fade"):
            d.rebuild({126: scene})

    def test_timing_and_validation(self):
        scene = d.describe(0)["source"]
        scene["steps"][1][-1]["frames"] = 10
        image, info = d.rebuild({0: scene})
        self.assertEqual(info["freeUsed"], 0)
        self.assertEqual(len(info["ranges"]), 1)
        self.assertEqual(d._Reader(image, p.ROM).scene(0)[0], scene)
        scene["steps"].insert(1, [wait(5)])
        image, info = d.rebuild({0: scene})
        self.assertGreater(info["freeUsed"], 0)
        self.assertEqual(d._Reader(image, p.ROM).scene(0)[0], scene)
        with self.assertRaisesRegex(ValueError, "space"):
            d.rebuild({0: scene}, free_start=p.LIMIT-4)
        scene["steps"][1][0]["advance"] = False
        with self.assertRaisesRegex(ValueError, "trigger"):
            d.rebuild({0: scene})
        scene["steps"][1] = [wait(6)]
        scene["steps"][0][0]["binding"] = "0xFFFF"
        with self.assertRaisesRegex(ValueError, "unbound"):
            d.rebuild({0: scene})

    @unittest.skipUnless(os.access(HARNESS, os.X_OK), "needs the local mGBA harness")
    def test_live_timing(self):
        # Launch a replacement two-step scene at boot, using the genuine
        # director and a finish callback with no room-specific side effects.
        image, scripts = p.rebuild({
            1430: "proc 1430 { chara 0x4e69(key(0x4e69)); "
                  "command SceneMessages_Start() -scene(0) -step(0) -on_finish(ref(1439)); }",
            1439: "proc 1439 {}",
        }, layout="redirect")
        source = dict(id=0, steps=[[wait(3)], [wait(17)]])
        rom, report = d.rebuild({0: source}, image, script_report=scripts)
        with tempfile.TemporaryDirectory(dir=p.ROOT / "build") as temp:
            dest = Path(temp)
            (dest / "test.gba").write_bytes(rom)
            (dest / "test.txt").write_text("trace off\nrtc 1735732800\nprobe call 0821AD08\n"
                                           "probe enqueue 080209D0\nwait 120\nunprobe\n")
            subprocess.run([HARNESS, dest / "test.gba", dest / "test.txt", dest], check=True,
                           cwd=dest, capture_output=True, timeout=30,
                           env={**os.environ, "BOKTAI3_NO_COVERAGE": "1", "BOKTAI3_EXEC_ONLY": "1"})
            with (dest / "probes.tsv").open() as f:
                records = list(csv.DictReader(f, delimiter="\t"))
            queued = [r for r in records if r["probe"] == "enqueue"]
            self.assertEqual([int(r["r1"], 16) for r in queued],
                             [q["address"] for q in report["changes"][0]["packets"]])
            frames = [int(r["frame"]) for r in queued]
            finish = next(int(r["frame"]) for r in records if r["probe"] == "call" and int(r["r0"], 16) == 1439)
            self.assertEqual([frames[1] - frames[0], finish - frames[1]], [4, 18])

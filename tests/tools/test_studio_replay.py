"""The input-clock contract, plus a real GCL export when the local ROM is available."""
import base64
from io import BytesIO
import json
import os
import subprocess
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/studio"))
sys.path.insert(0, str(ROOT / "tools"))
from play import compare, scripts


def encode(*rows):
    return base64.b64encode(b"".join(compare.ROW.pack(*r) for r in rows))


class PollClockTest(unittest.TestCase):
    def test_run_lengths_preserve_button_and_light_changes(self):
        a = (0, 232, 0, 0, 0, 0, 0) + (0,) * 9
        b = (18, 232, 6165, 460, 1280, 256, -112) + (0,) * 9
        c = (18, 171, 6165, 460, 1280, 256, -112) + (0,) * 9
        rows = compare.decode(encode(a, a, b, c, c))
        self.assertEqual(rows[-1], c)
        code = compare.commands(rows).splitlines()
        self.assertIn("reads 0:5", code[3])
        self.assertEqual(code[4:], ["lux 232", "holdt NONE 2", "holdt B+RIGHT 1", "lux 171",
                                    "holdt B+RIGHT 2", "shot final"])

    def test_invalid_tapes_stop_before_replay(self):
        for data in ("not base64", "", "AA==", encode((1024, 82, 0, 1, 2, 3, 4) + (0,) * 9),
                     base64.b64encode(bytes(compare.ROW.size * (compare.MAX_POLLS + 1)))):
            with self.assertRaises(ValueError):
                compare.decode(data)

    def test_each_read_counts_once_even_if_multiple_fields_differ(self):
        row = (4, 75, 47, 95, -20, 0, 8) + (0,) * 9
        same = compare.SAMPLE.pack(0xfffb, *row[2:])
        changed = compare.SAMPLE.pack(0xffff, 47, 95, -55, 0, 12, *row[7:])
        match = compare.compare_reads([row], same)
        self.assertIsNone(match["first"])
        self.assertEqual(match["different"], 0)
        result = compare.compare_reads([row] * 3, same + changed + same)
        self.assertEqual(result["different"], 1)
        self.assertEqual(result["first"]["index"], 1)
        self.assertEqual(result["first"]["rom"]["x"], -55)
        self.assertEqual(result["first"]["port"]["keys"], 4)
        self.assertEqual({k: v for k, v in result["differences"].items() if v}, dict(keys=1, x=1, z=1))
        changed = compare.SAMPLE.pack(0xfffb, *row[2:-1], 1)
        diverged = compare.compare_reads([row], changed)
        self.assertEqual(diverged["first"]["rom"]["randomIndex"], 1)
        self.assertEqual(diverged["different"], 1)
        self.assertEqual(result["final"]["port"], result["final"]["rom"])
        with self.assertRaises(ValueError):
            compare.compare_reads([row, row], same)


@unittest.skipUnless((ROOT / "baserom.gba").is_file() and shutil.which("node"), "requires local game and Node")
class ScriptEditTest(unittest.TestCase):
    def test_in_place_export_omits_setup_and_rejects_relocation(self):
        from gclsubset import sunbridge, photos
        with tempfile.TemporaryDirectory() as directory, mock.patch.object(scripts, "CACHE", Path(directory)):
            edits = [dict(id=pid, source=text) for pid, text in {**sunbridge.edits(), **photos.edits()}.items()]
            patch = scripts.export(edits, fixed=True)
            self.assertEqual(base64.b64decode(patch["patch"]),
                             b"PATCH\xde\x14\xf4\x00\x01\xab\xdf\x86\x65\x00\x01\xb2EOF")
            with self.assertRaises(ValueError):
                scripts.export([dict(id=1074, source="proc 1074 { return(0); }")], fixed=True)
            with self.assertRaises(ValueError):
                scripts.export(edits, gear={}, fixed=True)
            with self.assertRaises(ValueError):
                scripts.export([], fixed=True)
            with self.assertRaises(ValueError):
                scripts.export(edits, fixed=1)

    def test_live_variables_use_their_procedure_scope(self):
        from gclsubset import project
        for pid, expected in ((1218, "statue_layout"), (2787, "shutter_x"), (3066, "rain_item_choice")):
            source = scripts.source(pid)["source"]
            row = scripts.compile_one(pid, source, project.FREE)
            field = next(f for f in row["variables"] if f["storage"] == "r700:0xf6:t1")
            self.assertEqual(field["name"], expected)

    def test_live_link_validates_symbols_and_agrees_with_a_full_build_after_an_edit(self):
        from gclsubset import project
        pid = 3244
        caller = project.describe(pid)
        call = next(p for p in caller["packets"] if p.get("target") == 909)
        replacement = project.place_player(pid, call["address"], 1776, 2580)["source"]
        start = project.FREE + 512
        fast = scripts.compile_one(pid, replacement, start)
        rom, report = project.rebuild({pid: replacement}, layout="redirect", free_start=start)
        change = report["changes"][0]
        self.assertEqual(fast["packets"], change["packets"])
        self.assertEqual(fast["variables"], change["descriptors"])
        self.assertEqual(fast["address"], start)
        self.assertEqual(base64.b64decode(fast["data"]),
                         rom[start-project.ROM:start-project.ROM+change["size"]])
        for source in ("proc 3244 { @16800(); }", "proc 3245 {}", "proc 3244 {"):
            with self.assertRaises(ValueError):
                scripts.compile_one(pid, source, start)
        with self.assertRaises(ValueError):
            scripts.compile_one(pid, replacement, project.LIMIT - 4)

    def test_new_script_source_addresses_and_standalone_patch(self):
        from gclsubset import project
        from showcase.rom import ips
        pid = 6161
        original = scripts.source(pid)
        call = next(p for p in original["packets"] if p.get("target") == 914)
        row = scripts.source(pid, call["address"] + 1)
        self.assertEqual(row["statement"]["line"], call["line"])
        self.assertIsNone(scripts.source(914, call["address"])["statement"])
        new = original["source"].replace("x: 1280, z: 1280", "x: 880, z: 1440", 1)
        self.assertNotEqual(new, original["source"])
        edits = [{"id": pid, "source": new}]
        compiled = scripts.compile_one(pid, new, project.FREE)
        replacement = next(p for p in compiled["packets"] if p.get("target") == 914)
        self.assertGreaterEqual(replacement["address"], project.FREE)
        self.assertEqual([a["value"] for a in replacement["arguments"]][:2], [880, 1440])
        with tempfile.TemporaryDirectory() as folder, mock.patch.object(scripts, "CACHE", Path(folder)):
            patch = scripts.export(edits)
            path = Path(folder) / "exports" / patch["sha256"]
            file = path / "changes.ips"
            self.assertEqual(file.read_bytes(), base64.b64decode(patch["patch"]))
            self.assertEqual(json.loads((path / "scripts.json").read_text()), edits)
            cart = ips(scripts.ROM.read_bytes(), file)
        pos = compiled["address"] - project.ROM
        self.assertEqual(cart[pos:pos + compiled["size"]], base64.b64decode(compiled["data"]))
        slot = project.DIRECTORY + 4 * (pid - 1) - project.ROM
        self.assertEqual(int.from_bytes(cart[slot:slot + 4], "little"), compiled["entry"])
        self.assertEqual(scripts.source(pid)["source"], row["source"])
        with self.assertRaises(ValueError):
            scripts.compile_one(pid, new, project.FREE - 4)
        with self.assertRaises(ValueError):
            scripts.export(edits * 2)


    @unittest.skipUnless((ROOT / "build/port/game/game.wasm").is_file() and
                         (ROOT / "build/port/agent/types.json").is_file(), "build the game port first")
    def test_real_arrival_on_both_engines(self):
        from emu.harness_path import harness
        from PIL import Image
        from play import saves
        if not harness().exists():
            self.skipTest("requires the mGBA harness")
        bank = saves()
        names = sorted(bank) if os.environ.get("BOKTAI3_REPLAY_BANK") == "1" else ["ShinBok2.sav"]
        for name in names:
            with self.subTest(save=name):
                script = Path(__file__).with_name("studio_replay.mjs")
                take = json.loads(subprocess.check_output(["node", script, bank[name]], cwd=ROOT, timeout=45))
                if name == "ShinBok2.sav":
                    self.assertEqual(take["state"]["origin"]["chain"], [3243, 3244, 909, 928, 904])
                result = compare.replay(take["tape"], name, [])
                self.assertIsNone(result["first"], msg=result["first"])
                self.assertGreater(result["polls"], 1000)
                frame = Image.frombytes("RGBX", (240, 160), base64.b64decode(take["rgb"]))
                with Image.open(BytesIO(base64.b64decode(result["image"]))) as native:
                    self.assertTrue(frame.convert("RGB").tobytes() == native.convert("RGB").tobytes(),
                                    "The final RGB888 images differ")


if __name__ == "__main__":
    unittest.main()

"""Real trial projects and the local index used to replay a C function."""
import base64
import gzip
import hashlib
import json
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/studio")]
from play import calls, course, projects, ROM, scripts
from play.arrivals import TEMPLATE


class RecordedProjects(unittest.TestCase):
    def test_reject_invalid_inputs_and_bounds(self):
        for request in (dict(steps=[dict(keys="a", frames=True)]),
                        dict(steps=[dict(frames=2, keys="fire")]),
                        dict(steps=[dict(frames=3)], ready=3, stepsFrom="power-on"),
                        dict(steps=[dict(frames=10801)], stepsFrom="power-on")):
            with self.assertRaises(ValueError):
                projects.playback(request)

    def test_same_game_check_and_control_are_separate(self):
        from play.compare import _equipment_report
        stock = bytes.fromhex("0000e803000000000000000001180000") + bytes(47 * 16)
        trial = bytes.fromhex("2500e8030f00000012000000001d0000") + bytes(47 * 16)
        good = _equipment_report(trial.hex(), trial, stock)
        self.assertEqual(good["different"], [])
        self.assertEqual(good["first"]["modifiers"], [15, 18])
        self.assertEqual(good["changes"][0]["original"]["grade"], 1)
        self.assertEqual(good["changes"][0]["edited"]["id"], 37)
        bad = _equipment_report(stock.hex(), trial, trial)
        self.assertEqual(bad["changes"], [])
        self.assertEqual(bad["different"][0]["slot"], 0)
        self.assertEqual(bad["checked"], 48)
        padding = bytearray(stock)
        padding[-1] ^= 1
        changed = _equipment_report(stock.hex(), padding, stock)
        self.assertEqual(changed["different"][0]["slot"], 47)
        self.assertEqual(changed["changes"][0]["offsets"], [15])


class Examples(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.addCleanup(calls._read.cache_clear)
        root = Path(self.temp.name)
        bank = root / "bank"
        bank.mkdir()
        self.save = root / "test.sav"
        self.save.write_bytes(b"original")
        types = root / "types.json"
        types.write_text(json.dumps(dict(functions={"Task_Tick": 0x08000101, "Task_Sleep": 0x08000300})))
        for name, value in [("TYPES", types), ("revision", lambda: root), ("saves", lambda: {self.save.name: self.save})]:
            fake = patch.object(calls, name, value)
            fake.start()
            self.addCleanup(fake.stop)
        record = dict(status="moved", save=self.save.name, scene=5, entrance=None, actions=[["up", 2]],
                      digest=hashlib.sha256(self.save.read_bytes()).hexdigest(), start=dict(scene=5),
                      check=dict(first=None, pixels=0))
        (bank / "test.sav.json").write_text(json.dumps(record))
        phases = dict(play=[[0x08000100, 1708]], load=[[0x08000100, 1417]])
        (bank / "test.sav.calls.gz").write_bytes(gzip.compress(json.dumps(phases).encode()))
        (bank / "missing.sav.json").write_text("{")

    def test_first_call_per_phase_by_name_or_thumb_address(self):
        hits = calls.search(dict(search="task tick"))
        self.assertEqual((hits["trials"], hits["indexed"], hits["total"]), (1, 1, 2))
        self.assertEqual([r["frame"] for r in hits["examples"]], [1708, 1417])
        self.assertTrue(hits["examples"][0]["checked"])
        self.assertNotIn("digest", hits["examples"][0])
        for key in ("08000101", "0x08000100", "Task_Tick"):
            self.assertEqual(calls.search(dict(search=key, phase="play", scene=5))["total"], 1)
        self.assertEqual(calls.search(dict(search="sleep"))["total"], 0)
        self.assertEqual(calls.search(dict(search="tick", scene=6))["total"], 0)

    def test_invalid_paths_and_changed_save(self):
        query = ("Task_Tick", self.save.name, "load")
        self.assertEqual(calls.resolve(*query, ["Task_Sleep"])["frame"], 1417)
        for inside in (["unknown"], [{"name": "Task_Tick", "nth": -1}], ["Task_Tick"] * 12, {}):
            with self.assertRaises(ValueError):
                calls.resolve(*query, inside)
        self.save.write_bytes(b"new save")
        with self.assertRaisesRegex(ValueError, "no longer"):
            calls.resolve(*query)


@unittest.skipUnless(ROM.is_file() and (ROOT / "tests/saves" / TEMPLATE).is_file() and shutil.which("node"),
                     "requires baserom, save template and Node")
class CourseProject(unittest.TestCase):
    def test_course_and_launch_share_the_rom_tail_and_can_be_exported_separately(self):
        from gclsubset import courses, project
        from showcase.rom import ips

        name = TEMPLATE
        path = ROOT / "tests/saves" / name
        original = path.read_bytes()
        source = courses.preset("switchback")
        data = dict(save=name, project=dict(version=1, courses=[source]))
        trial = projects.launch(data)
        self.assertEqual(path.read_bytes(), original)
        self.assertEqual(trial["setup"]["course"], source["id"])
        self.assertEqual(len(base64.b64decode(trial["battery"])), 8192)
        self.assertTrue(trial["setup"]["staged"])
        edits = courses.trial(source["id"])
        self.assertEqual([r["id"] for r in trial["scripts"]], [6322])
        self.assertGreaterEqual(trial["scripts"][0]["address"], trial["free"])
        with tempfile.TemporaryDirectory() as d, patch.object(scripts, "CACHE", Path(d)):
            for rows in [[], edits]:
                result = scripts.export(rows, [source])
                dest = Path(d) / "exports" / result["sha256"]
                patch_file = dest / "changes.ips"
                self.assertEqual(patch_file.read_bytes(), base64.b64decode(result["patch"]))
                self.assertEqual(json.loads((dest / "project.json").read_text())["scripts"], rows)
                rom = ROM.read_bytes()
                built = ips(rom, patch_file)
                live = bytearray(rom)
                for piece in trial["patches"]:
                    start = piece["address"] - project.ROM
                    chunk = base64.b64decode(piece["data"])
                    live[start:start + len(chunk)] = chunk
                if rows:
                    live, _ = project.rebuild(scripts.sources_for(rows), rom=bytes(live), layout="redirect",
                                              free_start=trial["free"])
                self.assertTrue(built == live, "live course ranges and exported image differ")

    def test_equipment_and_courses_compose_without_replacing_script_or_save(self):
        from gclsubset import courses
        from assets import gear
        from showcase.rom import ips
        layout = courses.preset("switchback")
        plan = {"swords": {"0": {"upgrades": [2, 37, 3, 4, None]}},
                "accessories": {"11": {"element": 0, "forgeRank": 255}}}
        rom = ROM.read_bytes()
        modified, report = gear.apply(plan, rom)
        value = dict(version=1, gear=plan, courses=[layout], steps=[dict(keys="l+r", frames=30)],
                     back="https://example.invalid")
        project = projects.launch(dict(save=TEMPLATE, project=value))
        self.assertEqual(project["project"]["gear"], plan)
        self.assertNotIn("back", project["project"])
        self.assertTrue(project["scripts"])
        with tempfile.TemporaryDirectory() as d, patch.object(scripts, "CACHE", Path(d)):
            bare = scripts.export([], gear=plan)
            image = ips(rom, Path(d) / "exports" / bare["sha256"] / "changes.ips")
            self.assertTrue(image == modified)
            mixed, _ = projects.compile_assets(rom, [layout], plan)
            expected, _ = course.compile_data([layout], modified)
            self.assertTrue(expected == mixed)
            data = scripts.export([], [layout], gear=plan)
            image = ips(rom, Path(d) / "exports" / data["sha256"] / "changes.ips")
            self.assertTrue(image == mixed)
            self.assertTrue(report["ranges"])

    def test_refuse_duplicate_courses_and_stale_project_format(self):
        from gclsubset import courses
        source = courses.preset("switchback")
        with self.assertRaisesRegex(ValueError, "only once"):
            course.compile_data([source, source], ROM.read_bytes())
        with self.assertRaisesRegex(ValueError, "version"):
            projects.launch(dict(save=TEMPLATE, project=dict(version=True, courses=[source])))


if __name__ == "__main__":
    unittest.main()

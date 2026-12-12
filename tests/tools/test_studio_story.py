"""Load typed art and text, edit a new procedure, then export its actual IPS."""
import base64
import os
from pathlib import Path
import shutil
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/studio"), str(ROOT / "tools"), str(ROOT)]
from play import projects, lines, scripts, story, saves, ROM
from gclsubset import courses, cursor_scene, dialogue, letter, project
from tools.ips import apply_ips


@unittest.skipUnless(ROM.is_file() and shutil.which("node"), "needs U33J and Node")
class Stories(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.stock = ROM.read_bytes()
        cls.script = cursor_scene.trial(travel=True)
        cls.script["sprites"].append(letter.preset())
        cls.words = story.content(cls.script)
        cls.edits = cls.script["scripts"]

    def test_project(self):
        name = self.script["save"] if self.script["save"] in saves() else "ShinBok2.sav"
        if name not in saves():
            self.skipTest("no local save")
        original = saves()[name].read_bytes()
        trial = projects.launch({"project": self.script, "save": name})
        self.assertEqual(trial["textCount"], dialogue.FIRST + len(self.words["texts"]))
        self.assertEqual(base64.b64decode(trial["battery"]), original)
        self.assertTrue(trial["setup"]["story"])
        self.assertEqual(trial["project"]["sprites"], self.script["sprites"])
        self.assertEqual(len(trial["scripts"]), len(self.edits))
        self.assertTrue(any(not c["oldSize"] for c in trial["scripts"]))
        base, _ = projects.compile_assets(self.stock, content=self.words)
        installed = bytearray(self.stock)
        for r in trial["patches"]:
            addr = r["address"] - project.ROM
            data = base64.b64decode(r["data"])
            installed[addr:addr + len(data)] = data
        self.assertEqual(installed, base)
        self.assertEqual(saves()[name].read_bytes(), original)

    def test_story_visits_a_course_later(self):
        name = next(iter(saves()), None)
        if not name:
            self.skipTest("no local save")
        course = courses.describe(2193)["source"]
        plan = dict(version=1, save=name, startAt="save", courses=[course])
        trial = projects.launch(dict(save=name, project=plan))
        self.assertEqual(trial["scripts"], [])
        self.assertEqual(base64.b64decode(trial["battery"]), saves()[name].read_bytes())
        self.assertFalse(trial["setup"]["staged"])
        self.assertNotIn("course", trial["setup"])
        self.assertTrue(trial["setup"]["story"])
        self.assertEqual(trial["project"]["startAt"], "save")
        with self.assertRaisesRegex(ValueError, "course"):
            projects.launch(dict(save=name, project=dict(self.script, startAt="course")))

    def test_recent_text(self):
        item = self.words["texts"][0]
        data = dict(texts=self.words["texts"])
        reply = lines.lookup(dict(data, ids=[item["id"], 1298, item["id"]]))["lines"]
        self.assertEqual([row["id"] for row in reply], [item["id"], 1298])
        self.assertIsNone(reply[0]["japanese"])
        self.assertTrue(reply[0]["edited"])
        self.assertEqual(reply[1]["japanese"], reply[1]["text"])
        edited = lines.compile_line(dict(data, id=1298, text="Press A\\nto return."))
        self.assertEqual(edited["before"], reply[1]["text"])
        self.assertEqual(edited["widths"], [7, 10])
        self.assertEqual(base64.b64decode(edited["data"]), b"Press A\nto return.\0")
        found = lines.lookup(dict(texts=[dict(id=1298, text=edited["text"])], search="TO RETURN."))
        self.assertIn(1298, [r["id"] for r in found["lines"]])

    def test_protected_text(self):
        for data, pattern in [
            (dict(id=1298, expect="previous", text="Close"), "changed"),
            (dict(id=1298, text="M"*23), "22 columns"),
            (dict(id=1298, text="Return<END>"), "terminator"),
            (dict(id=1298, text="Return<PROC=2>"), "procedure"),
            (dict(id=1298, text="<ALTER>Return</ALTER>"), "answers"),
            (dict(id=9977, text="Not loaded"), "existing"),
            (dict(id=1298, text="A"*29), "window"),
            (dict(id=1298, text="A<LOAD=FF>"), "unsupported"),
            (dict(id=1298, text="A", texts=[dict(id=1298, text="A")]), "unchanged"),
        ]:
            with self.subTest(data=data), self.assertRaisesRegex(ValueError, pattern):
                lines.compile_line(data)
        with self.assertRaisesRegex(ValueError, "96"):
            lines.lookup(dict(ids=[1]*97))

    def test_cartridge(self):
        patch = scripts.export(self.edits, content=self.words)
        rom = apply_ips(self.stock, base64.b64decode(patch["patch"]))
        table = project.TEXT + project._read(rom, dialogue.POINTER)
        self.assertGreaterEqual(table, project.FREE)
        for text in self.words["texts"]:
            word = project._read(rom, table + 4 * text["id"])
            pos = dialogue._DATA + (word & 0x7fffffff) - project.ROM
            self.assertEqual(rom[pos:rom.index(0, pos)].decode("ascii"), text["text"])
        for edit in self.edits:
            word = project._read(rom, project.DIRECTORY + 4*(edit["id"]-1))
            self.assertGreaterEqual(project.CODE + 4 + (word & 0xffffff), project.FREE)
        bare = scripts.export([], content=self.words)
        self.assertNotEqual(bare["sha256"], patch["sha256"])
        self.assertEqual(apply_ips(self.stock, base64.b64decode(bare["patch"])),
                         projects.compile_assets(self.stock, content=self.words)[0])

    def test_cross_calls(self):
        sources = [dict(id=16000, source="proc 16000 { @16001(); }"),
                   dict(id=16001, source="proc 16001 { return(1); }")]
        known = dict(scripts=[sources[0]])
        result = scripts.compile_live(dict(free=project.FREE, edits=[sources[1]], context=known))
        self.assertEqual([a["id"] for a in result], [16001])
        with self.assertRaisesRegex(ValueError, "undefined procedure"):
            scripts.compile_live(dict(free=project.FREE, edits=[], context=known))
        with self.assertRaisesRegex(ValueError, "no procedure"):
            scripts.compile_many(sources)
        with self.assertRaisesRegex(ValueError, "too large"):
            project.compile_redirects({16001: sources[1]["source"]}, story.ART_START-4, allow_new=True,
                                      limit=story.ART_START)

    def test_rejections(self):
        for bad in ({"english": "../source"}, {"sprites":["absent"]}, {"texts":[{"id":9980,"text":"gap"}]},
                    {"texts":[{"id":9977,"text":"x"}]*2}, {"texts":[{"id":9977,"text":"X"*40}]},
                    {"sprites":["cursor", "cursor"]}, {"sprites":[dict(letter.preset(), id=0x530d)]}):
            with self.subTest(value=str(bad)[:60]), self.assertRaises(ValueError):
                projects.compile_assets(self.stock, content=bad)
        for bad in ({"english":[]}, {"sprites":"cursor"}, {"texts": {}}):
            with self.assertRaises(ValueError):
                story.content(bad)

    @unittest.skipUnless((ROOT/"build/english/project.json").is_file() and (ROOT/"build/boktai3.elf").is_file(),
                         "needs a recovered English project and make")
    def test_english(self):
        inputs = dict(self.words, english="revised")
        image, layout = projects.compile_assets(self.stock, content=inputs)
        self.assertLess(layout["free"], story.ART_START)
        self.assertEqual(layout["limit"], story.ART_START)
        self.assertEqual(image[0xef0000:0xef0040], story.edition("revised")[0xef0000:0xef0040])
        self.assertNotEqual(image[0xef0000:0xef0040], bytes(64))
        line = dict(id=1298, text="Wake up!")
        changes = dict(inputs, texts=[line, *inputs["texts"]])
        altered, _ = projects.compile_assets(self.stock, content=changes)
        table = project.TEXT + project._read(altered, dialogue.POINTER)
        word = project._read(altered, table + 4*line["id"])
        loc = dialogue._DATA + (word & 0x7fffffff) - project.ROM
        self.assertEqual(altered[loc:loc+9], b"Wake up!\0")
        broken = bytearray(story.edition("revised"))
        struct.pack_into("<I", broken, dialogue._INDEX - project.ROM + 4*line["id"], 0x80000001)
        with self.assertRaisesRegex(ValueError, "conflicting"):
            dialogue.rebuild({line["id"]:line["text"]}, rom=broken, reference=story.edition("revised"))


if __name__ == "__main__":
    unittest.main()

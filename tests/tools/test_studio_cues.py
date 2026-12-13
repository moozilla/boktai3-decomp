"""A paired tab and an offline project use the same GCL for each actor."""
from copy import deepcopy
from pathlib import Path
import shutil
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/studio"), str(ROOT / "tools"), str(ROOT)]
from play import ROM, projects, saves
from gclsubset import stage


class Cues(unittest.TestCase):
    def setUp(self):
        self.opening = dict(entry=2799, track=16210, background=0x7CD3,
                            cast=[dict(name="first-call", sprite="cursor", pose="idle",
                                       at=[81, 51], hidden=True)],
                            cues=[dict(at=0, music=114), dict(at=12, actor="first-call", pose="point", visible=True,
                                       flip=True, to=[118, 63], over=12, sound=221),
                                  dict(at=42, call=888), dict(at=60, load=2201)])
        self.project = dict(version=1, sprites=["cursor"],
                            backdrops=[dict(name="white", id=0x7CD3, colors=["#ffffff"],
                                            rows=["1" * 240 for _ in range(160)])])
        self.input = dict(self.project, scenes=[self.opening],
                          songs=[dict(id=114, name="Light", bpm=120, tracks=[
                              dict(instrument="bell", notes="D5:12 F#5:6 A5:6 | D5+F#5:18 r:6")])])
        self.project["scripts"] = stage.expand(self.input, [])
        self.request = dict(project=self.project, entry=2799)

    def test_compile_and_recover(self):
        scripts = self.project["scripts"]
        self.assertIn("-delay(13)", scripts[1]["source"])
        self.assertIn("-delay(30)", scripts[1]["source"])
        data = stage.direct(self.request)
        self.assertEqual(data["edits"], [])
        self.assertEqual(self.opening["cast"], data["scene"]["cast"])
        self.assertIn("blink", data["poses"]["first-call"])
        self.assertNotIn("thumbnails", data)
        thumbnail = stage.direct(dict(self.request, thumbnails=True))["thumbnails"]["first-call"]
        self.assertEqual(len(thumbnail["rows"]), 32)
        self.assertEqual(stage.expand(dict(self.project, scenes=[data["scene"]]), []), scripts)

    def test_signed_move_preserves_sound_and_other_actions(self):
        before = deepcopy(self.request)
        key = stage.direct(self.request)["revision"]
        change = dict(actor="first-call", at=12, to=[-16, 180], over=21)
        moved = stage.direct(dict(self.request, expect=key, changes=[change]))
        self.assertNotEqual(key, moved["revision"])
        self.assertEqual(len(moved["edits"]), 1)
        text = moved["edits"][0]["source"]
        for command in ("Show", "SetMirror", "SetFrame", "-position(-16, 180, 0)",
                        "-song(221)", "@888();", "load(ref(2201))"):
            self.assertIn(command, text)
        self.assertEqual(self.request, before)
        self.project["scripts"][1] = moved["edits"][0]
        self.assertEqual(stage.direct(self.request)["revision"], moved["revision"])
        with self.assertRaisesRegex(ValueError, "changed"):
            stage.direct(dict(self.request, expect=key, changes=[change]))
        removed = stage.direct(dict(self.request, changes=[dict(actor="first-call", at=12, remove=True)]))
        self.assertIn("-song(221)", removed["edits"][0]["source"])
        self.assertNotIn("MoveTo", removed["edits"][0]["source"])

    def test_keep_custom_gcl(self):
        for pos, field in ((0, "  @888"), (1, "      chara Script_ScheduleOnce")):
            target = deepcopy(self.project)
            text = target["scripts"][pos]["source"]
            target["scripts"][pos]["source"] = text.replace(field, "  @456();\n" + field)
            with self.assertRaisesRegex(ValueError, "custom"):
                stage.read(target, 2799)

    def test_reject_conflicts_and_invalid_moves(self):
        with self.assertRaisesRegex(ValueError, "overwrite"):
            stage.expand(self.input, [dict(id=16210, source="")])
        for extra in (dict(load=16210), dict(at=True), dict(to=[0, 0]), dict(visible=1),
                      dict(pose="sideways"), dict(at=90), dict(remove=False), dict(at=1, remove=True)):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                change = dict(actor="first-call", at=12, pose="blink")
                change.update(extra)
                stage.revise(self.project, 2799, [change])
        for extra in (dict(load=2799), dict(at=3, load=2201), dict(sound=-1), dict(actor="off")):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                stage.build(dict(self.opening, cues=[dict({"at": 0}, **extra), *self.opening["cues"]]),
                            self.project)

    @unittest.skipUnless(ROM.is_file() and shutil.which("node"), "requires a cartridge and Node")
    def test_launch_and_reopen(self):
        name = next(iter(saves()), None)
        if not name:
            self.skipTest("requires a local checkpoint")
        restored = projects.launch(dict(project=self.input, save=name))
        self.assertEqual(restored["project"]["songs"], self.input["songs"])
        source = [{k: e[k] for k in ("source", "id")} for e in restored["scripts"]]
        self.assertEqual(stage.read(dict(restored["project"], scripts=source), 2799),
                         stage.read(self.project, 2799))


if __name__ == "__main__":
    unittest.main()

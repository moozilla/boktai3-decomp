"""Script assembly and stock VM guards for the optional Vanargand encounter."""
import os
from pathlib import Path
import shutil
import unittest

from tools.gclsubset import cursor_scene, dialogue, intervention as i, project as p, sprites, vmcheck

BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class Intervention(unittest.TestCase):
    def test_phase_is_local(self):
        original = p.describe(13052)["source"]
        local = i.vanargand(16040)
        self.assertEqual(local.replace("ref(16040)", "ref(on_vanargand_phase_one)"), original)
        with self.assertRaisesRegex(ValueError, "binding"):
            i.vanargand(16040, source=local)
        with self.assertRaisesRegex(ValueError, "threshold"):
            i.vanargand(16040, damage=0)

    def test_inputs_and_equipment(self):
        self.assertEqual(sum(r["frames"] for r in i.inputs()), 2376)
        self.assertNotEqual(i.inputs(), i.inputs(repair=False))
        self.assertLess(len(i.inputs(accept=False)), len(i.inputs()))
        for ids in [(10, 20, 30, 48), (10, 20, 40, 30), (10, 20, 30)]:
            with self.assertRaisesRegex(ValueError, "accessory IDs"):
                i.equip(ids)
        for slots in [(0, 0, 2, 3), (-1, 1, 2, 3), (0, 1, 2, 48)]:
            with self.assertRaisesRegex(ValueError, "slots"):
                i.wearing(i.WORN, slots=slots)
        with self.assertRaisesRegex(ValueError, "eight"):
            i.watch_life(10, 16040, capture=["1"] * 9)
        self.assertIn("$accessory_ids[43] = 47", i.equip(i.BLUE, slots=(18, 12, 22, 43)))

    def test_trial(self):
        obj = i.trial()
        edits = {row["id"]: row["source"] for row in obj["scripts"]}
        self.assertIn("-phase_thresholds(86,", edits[13052])
        self.assertIn("-health_limits(local.boss_hp, 0, 0)", edits[13052])
        self.assertNotIn(6167, edits)
        self.assertEqual(obj["gear"]["accessories"]["10"]["effects"][1]["kind"], 86)
        rom, art = sprites.rebuild(obj["sprites"])
        rom, text = dialogue.rebuild({r["id"]: r["text"] for r in obj["texts"]}, rom,
                                     free_start=p.FREE+art["freeUsed"])
        _, code = p.rebuild(edits, rom, layout="redirect", allow_new=True,
                            text_count=text["textCount"], free_start=text["freeStart"]+text["freeUsed"])
        self.assertEqual(len(code["changes"]), len(edits))

    def test_mobile_pickup(self):
        self.assertEqual(sum(row["frames"] for row in i.inputs(fetch=True)), 2440)
        with self.assertRaisesRegex(ValueError, "healing"):
            i.delivery(item=10)
        with self.assertRaisesRegex(ValueError, "ticks"):
            i.delivery(ticks=0)
        book = dialogue.Book()
        edits = i.scripts(book, fetch=True)
        self.assertNotIn("Player_SetLife", edits[16046])
        self.assertIn("Drop_Create", edits[16049])
        self.assertIn("Player_ApplyItem", edits[16052])
        edits.update(i.delivery(item=2, ticks=24))
        self.assertIn("-category(6) -item(2)", edits[16051])
        image, text = dialogue.rebuild(book.texts)
        _, code = p.rebuild(edits, image, layout="redirect", allow_new=True,
                            text_count=text["textCount"], free_start=text["freeStart"]+text["freeUsed"])
        self.assertEqual(len(code["changes"]), len(edits))

    @vmcheck.needs_harness
    def test_vm_captures_once_and_waits_for_life(self):
        # Simulate a life dip across three successive checks. Capture values
        # from the old inventory, then replace them before the callback.
        watch = i.watch_life(10, 16060, capture=i._records(i.SLOTS), delay=2)
        image, _ = p.rebuild({
            1430: f"""proc 1430 {{
              $player_life = 0;
              $accessory_ids[0] = 9;
              $accessory_ids[3] = 46;
              {watch}
              $accessory_ids[0] = 10;
              $accessory_ids[3] = 47;
              {cursor_scene.after(7, "$player_life = 11;")}
              {cursor_scene.after(15, "$player_life = 10;")}
            }}""",
            16060: """proc 16060 {
              if (arg1 == 9 && arg4 == 46 && $player_life == 10 && $accessory_ids[3] == 47) {
                @16061();
              }
            }""",
            16061: "proc 16061 {}",
        }, layout="redirect", allow_new=True)
        self.assertEqual([n for n in vmcheck.calls(image) if n in (16060, 16061)], [16060, 16061])

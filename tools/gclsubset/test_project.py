"""Whole-bank integration checks, including a gameplay assertion on the actual VM."""
import os
import shutil
import tempfile
import unittest
from pathlib import Path

from tools.gclsubset import project as p, workspace
from tools.gclsubset import vmcheck

BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))


def easier_first_question():
    source = p.describe(5761)["source"]
    comparison = "$scale_weight < $st05_440_area_correct_weight"
    assert source.count(comparison) == 1
    return source.replace(comparison, "$scale_weight + ($st05_440_area_story < 5) "
                          "< $st05_440_area_correct_weight")


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class ProjectTest(unittest.TestCase):
    def test_coverage(self):
        stats = p.summary()
        self.assertEqual((stats["slots"], stats["procedures"], stats["aliases"]), (16992, 5616, 11376))
        self.assertEqual(stats["packets"], 43040)
        self.assertEqual(stats["codeBytes"], 560840)
        self.assertEqual(stats["totalBytes"], sum(stats[k] for k in ("codeBytes", "linkedBytes", "preservedBytes", "unknownBytes")))
        self.assertLess(stats["matchedBytes"], stats["codeBytes"])
        self.assertEqual(p.describe(5761)["status"], "matched")
        self.assertEqual(p.describe(0)["address"] + stats["mainBytes"], p.END)
        image, report = p.rebuild({}, layout="linked")
        self.assertEqual(image, BASE.read_bytes())
        self.assertEqual(report["ranges"], [])

    def test_manifest_and_workspace(self):
        self.assertEqual(workspace.check(), p.summary())
        with tempfile.TemporaryDirectory(dir=p.ROOT / "build") as temp:
            root = Path(temp)
            workspace.export(root, (0, 1, 5761))
            self.assertEqual(workspace.edits(root), {})
            judge = root / "src/5761.gcl"
            judge.write_text(easier_first_question())
            self.assertEqual(workspace.edits(root), {5761: easier_first_question()})
            with self.assertRaisesRegex(ValueError, "refusing to replace"):
                workspace.export(root, (0, 1, 5761))
            judge.write_text("proc 3 {}")
            with self.assertRaisesRegex(ValueError, "declares"):
                workspace.edits(root)
            judge.unlink()
            with self.assertRaisesRegex(ValueError, "missing source"):
                workspace.edits(root)
            with self.assertRaisesRegex(ValueError, "build/"):
                workspace.private(root / ".." / ".." / "outside")
            (root / "escape").symlink_to(p.ROOT)
            with self.assertRaisesRegex(ValueError, "build/"):
                workspace.private(root / "escape" / "outside")

    def test_packets(self):
        for pid in (0, 1, 1430, 5761, 6551):
            r = p.describe(pid)
            self.assertEqual(r["slot"], pid - 1 if pid else None)
            self.assertEqual(p.locate(r["address"])["id"], pid)
            for packet in r["packets"]:
                self.assertEqual(r["address"] + packet["offset"], packet["address"])
                self.assertGreater(packet["size"], 0)
                self.assertLessEqual(packet["offset"] + packet["size"], r["size"])
                index = packet["address"] + packet["size"] - 1
                self.assertEqual(p.locate(index), dict(id=pid, slot=r["slot"], name=r["name"], **packet))
                if packet["kind"] == "call":
                    line = r["source"].split("\n")[packet["line"]-1]
                    self.assertEqual(line[packet["column"]-1], "@")
        self.assertIsNone(p.locate(p.CODE))
        self.assertIsNone(p.locate(p.describe(0)["address"]-1))
        self.assertIsNone(p.locate(p.END))
        r["packets"].clear()
        self.assertTrue(p.describe(6551)["packets"])  # no mutable cache leak

    def test_vanargand_trace(self):
        packet = p.locate(0x08e54968)
        self.assertEqual((packet["id"], packet["key"]), (13052, 0x7c56))
        spawn = p.describe(13052)
        self.assertIn("chara Vanargand(", spawn["source"].splitlines()[packet["line"]-1])
        self.assertIn("local.level = @enemy_level(offset: 0);", spawn["source"])
        self.assertEqual(len(spawn["frameEvidence"]), 14)
        for name in ("health_limits", "attack_parameters", "part_thresholds", "phase_thresholds",
                     "phase_scripts", "defeat_scripts"):
            self.assertIn("-" + name + "(", spawn["source"])
        for pid in (904, 914, 6158, 6161, 6165, 13052, *range(6052, 6059)):
            self.assertEqual(p.describe(pid)["blockers"], [])
        entry = p.describe(6161)["source"]
        edited = entry.replace("x: 1280, z: 1280", "x: 880, z: 1440", 1)
        self.assertNotEqual(edited, entry)
        self.assertIn("x: 1280, z: 1280", edited)  # entrance 61 retains its own placement
        _, report = p.rebuild({6161: edited}, layout="redirect")
        self.assertEqual(report["changes"][0]["id"], 6161)

    def test_native_outputs_must_be_storage(self):
        # Frame locals and arguments occupy two bytes, while
        # Script_DecodeVariableReference always reads a 4-byte descriptor.
        for stmt, expected in (
            ("if (SceneBody_ReadPositionFromScript(key(0xbf83), local1, local2, local3) == 0) {}",
             "BEC2 argument 2"),
            ("command Terrain_GetFloorHeight(1, 2, arg1);", "0CD4 argument 3"),
            ("command Path_GetPoint(1, 2, $point_x, $point_y, 7);", "3DB8 argument 5"),
            ("command ReadSlidingDoorPosition() -name(key(1)) -position($point_x, $point_y);",
             "EAAF -position argument 3"),
            ("command GameFlag_Test(0) -category(1) -bit(1);", "1E6E argument 1"),
            ("command Drop_Move() -category(6) -item(1);", "Drop_Move needs"),
        ):
            with self.subTest(stmt=stmt), self.assertRaisesRegex(ValueError, expected):
                p.rebuild({1430: "proc 1430 locals 3 { " + stmt + " }"})
        p.rebuild({1430: """proc 1430 {
          if (SceneBody_ReadPositionFromScript(key(0xbf83), $point_x, $point_y, $point_z) == 0) {
            command Drop_Move() -category(6) -item(1) -position($point_x, $point_y, $point_z);
          }
        }"""})

    def test_entrance_arguments(self):
        entry = p.describe(6161)
        call = next(c for c in entry["packets"] if c.get("target") == 914)
        args = p.arguments(6161, call["address"] + 2)
        self.assertEqual(args, call["arguments"])
        self.assertEqual([(a["name"], a["value"]) for a in args],
                         [("x", 1280), ("z", 1280), ("facing", 0), ("entrance", 47)])
        source = entry["source"]
        for a in reversed(args[:2]):
            self.assertEqual(source[a["start"]:a["end"]], "1280")
            source = source[:a["start"]] + ("880", "1440")[a["index"]] + source[a["end"]:]
        source = source.replace("{", "{ gs.byte[0x321] = 2;", 1)
        _, report = p.rebuild({6161: source}, layout="redirect")
        changed = report["changes"][0]
        self.assertEqual(changed["fields"], [d["storage"] for d in changed["descriptors"]])
        self.assertIn("gs:0x321:t2", changed["fields"])
        call = next(c for c in changed["packets"] if c.get("target") == 914)
        edited = p.arguments(6161, call["address"], source, base=changed["address"])
        self.assertEqual(edited, call["arguments"])
        self.assertEqual([a["value"] for a in edited], [880, 1440, 0, 47])
        self.assertEqual(p.locate(edited[1]["operandAddress"], report)["arguments"], edited)
        self.assertEqual(p.arguments(6161, call["address"]), [])
        args[0]["value"] = -1
        self.assertEqual(p.locate(args[0]["operandAddress"])["arguments"][0]["value"], 1280)

    def test_place_player(self):
        # One stock caller per helper, including appearances with saved facing.
        edits = {}
        for target, pid in [(909, 1930), (910, 2545), (911, 2745), (912, 3244), (913, 3676),
                            (914, 6161), (915, 1930), (916, 2547), (917, 3156), (918, 4480),
                            (919, 2962), (920, 5057), (921, 4596), (922, 4680), (924, 3074),
                            (925, 3584)]:
            with self.subTest(target=target):
                row = p.describe(pid)
                packet = next(q for q in row["packets"] if q.get("target") == target)
                edit = p.place_player(pid, packet["address"]+2, -18, 40)
                source = edit["source"]
                self.assertEqual(edit["target"], target)
                self.assertEqual(edit["kind"], "direct" if 914 <= target <= 918 else
                                 "door" if target in (919, 920) else "box")
                self.assertIn("x: -18, z: 40", source.splitlines()[edit["line"]-1])
                again = p.place_player(pid, p.FREE+edit["offset"], 2000, 2048, source, base=p.FREE,
                                       changed=[pid])
                self.assertEqual(again["source"], source.replace("x: -18, z: 40", "x: 2000, z: 2048", 1))
                self.assertEqual(again["entrance"], edit["entrance"])
                self.assertEqual(again["facing"], edit["facing"])
                if edit["kind"] == "direct":
                    self.assertEqual(again["target"], target)
                    self.assertEqual((edit["facing"] is None), target in (917, 918))
                else:
                    self.assertEqual((again["kind"], again["target"]), ("override", 932))
                if target == 914:
                    self.assertEqual(source, row["source"].replace("x: 1280, z: 1280", "x: -18, z: 40", 1))
                if target in (909, 920):
                    edits[pid] = again

        _, report = p.rebuild({pid: r["source"] for pid, r in edits.items()}, layout="redirect")
        self.assertEqual([r["id"] for r in report["changes"]], [1930, 5057])
        for change in report["changes"]:
            edit = edits[change["id"]]
            placed = p.locate(change["address"] + edit["offset"], report)
            self.assertEqual(placed["target"], 932)
            self.assertEqual([a["value"] for a in placed["arguments"][:2]], [2000, 2048])
            calls = [q["target"] for q in change["packets"] if "target" in q]
            index = calls.index(932)
            self.assertEqual(calls[index+1], 928)
            if change["id"] == 1930:
                self.assertEqual(calls[index-1], 931)
                self.assertIn(915, calls)  # neighboring entrance untouched
            else:
                self.assertIn(961, calls[:index])
                self.assertIn(919, calls[index+1:])  # outer else preserved
                self.assertTrue({5058, 5029} <= set(change["targets"]))  # door and arrival callbacks

    def test_placement_guards(self):
        packet = next(x for x in p.describe(4959)["packets"] if x.get("target") == 909)
        with self.assertRaisesRegex(ValueError, "constant"):
            p.place_player(4959, packet["address"], 0, 0)
        with self.assertRaisesRegex(ValueError, "caller"):
            p.place_player(909, p.describe(909)["address"], 0, 0)
        base = p.describe(1930)["address"]
        site = p.describe(1930)["packets"][0]["address"]
        for address, x, kwargs, error in [
            (site, 32768, {}, "signed 16-bit"), (site, False, {}, "signed 16-bit"),
            (base, 1, {}, "does not select"), (site, 1, {"changed": [931]}, "shared entrance"),
            (site, 1, {"changed": [1930]}, "current source")]:
            with self.assertRaisesRegex(ValueError, error):
                p.place_player(1930, address, x, 30, **kwargs)
        for source, error in [("proc 1930 { @932(1, 2, 3); }", "guard"),
                              ("proc 1930 { @909(key(1), 2, # save this\n 4); }", "comment"),
                              ("proc 1930 { @909(key(1), 2); }", "constant"),
                              ("proc 1930 { @909(key(1), 2, 3+4); }", "constant")]:
            with self.assertRaisesRegex(ValueError, error):
                p.place_player(1930, base+2, 10, 30, source)

    def test_scoped_bindings(self):
        scratch = "r700:0xf6:t1"
        descriptor = next(f for f in p.fields() if f["storage"] == scratch)
        self.assertIsNone(descriptor["name"])
        self.assertFalse(descriptor["verified"])
        for pid, name in ((1218, "statue_layout"), (2787, "shutter_x"), (3066, "rain_item_choice")):
            self.assertIn("$" + name, p.describe(pid)["source"])
            self.assertTrue(any(c["name"] == name and pid in c["procedures"] for c in descriptor["contexts"]))
            binding = next(f for f in p.fields(pid) if f["storage"] == scratch)
            self.assertEqual(binding["name"], name)
            self.assertTrue(binding["verified"])
        code = p.describe(1718)["source"]
        _, report = p.rebuild({1718: code.replace("iterations(60)", "iterations(30)")})
        self.assertIn("particle_velocity_x", [f["name"] for f in report["changes"][0]["descriptors"]])

    def test_live_bindings(self):
        all_fields = {f["storage"]: f for f in p.fields()}
        self.assertEqual(len(all_fields), 828)
        quiz = {f["name"]: f for f in p.fields(5761)}
        weight = quiz["scale_weight"]
        self.assertEqual(weight["pointer"], 0x02000700)
        self.assertEqual(weight["offset"], 0x2f4)
        self.assertEqual(quiz["st05_440_area_correct_weight"]["pointer"], 0x02000708)
        mem = bytearray(0x40000)
        with self.assertRaisesRegex(ValueError, "inactive"):
            p.read_field(mem, weight)
        mem[0x700:0x704] = (0x0203e200).to_bytes(4, "little")
        mem[0x3e4f4] = 18
        self.assertEqual(p.read_field(mem, weight), (0x0203e4f4, 18))
        mem[0x3e421] = 2
        flags = all_fields["r700:0x220.0:t4(10)"]
        self.assertEqual(p.read_field(mem, flags, 9), (0x0203e421, 1))
        self.assertEqual(p.read_field(mem, flags, 8), (0x0203e421, 0))
        with self.assertRaisesRegex(ValueError, "bounds"):
            p.read_field(mem, flags, 10)
        mem[0x710:0x714] = (0x0203c400).to_bytes(4, "little")
        mem[0x3c430:0x3c432] = (-420).to_bytes(2, "little", signed=True)
        self.assertEqual(p.read_field(mem, all_fields["gs:0x30:t1"])[1], -420)

    def test_overlay(self):
        base = bytearray(BASE.read_bytes())
        base[0x100] ^= 1
        before = bytes(base)
        crawl = p.describe(6551)
        image, report = p.rebuild({5761: easier_first_question(),
                                   6551: crawl["source"].replace("-index(0)", "-index(1)")}, rom=base)
        self.assertEqual(base, before)
        self.assertEqual(report["layout"], "overlay")
        changes = {row["id"]: row for row in report["changes"]}
        self.assertEqual(changes[5761]["address"], p.FREE)
        self.assertGreater(changes[5761]["size"], changes[5761]["oldSize"])
        self.assertEqual(changes[6551]["address"], crawl["address"])
        self.assertEqual(p.locate(p.FREE+2, report)["id"], 5761)
        self.assertIsNone(p.locate(changes[5761]["oldAddress"], report))
        self.assertEqual(p.gcx.Image(image).proc_address(5760), p.FREE-p.ROM)
        for span in report["ranges"]:
            a, b = span["start"] - p.ROM, span["end"] - p.ROM
            self.assertNotEqual(image[a:b], base[a:b])
            base[a:b] = image[a:b]
        self.assertEqual(bytes(base), image)
        with self.assertRaisesRegex(ValueError, "conflicting"):
            p.rebuild({}, rom=image)
        base = bytearray(before)
        base[p.FREE-p.ROM+1] = 1
        with self.assertRaisesRegex(ValueError, "occupied"):
            p.rebuild({5761: easier_first_question()}, rom=base)

    def test_zero_alias_and_new_procedure(self):
        with self.assertRaisesRegex(ValueError, "aliases ID 1"):
            p.rebuild({8: "proc 8 {}"})
        edits = {1: p.describe(1)["source"].replace("{", "{ @8();", 1), 8: "proc 8 {}"}
        with self.assertRaisesRegex(ValueError, "requires linked"):
            p.rebuild(edits, allow_new=True, layout="overlay")
        image, report = p.rebuild(edits, allow_new=True)
        linked = p.gcx.Image(image)
        self.assertEqual(report["layout"], "linked")
        self.assertEqual(report["body"], p.FREE+8)
        self.assertEqual(report["added"], [8])
        self.assertEqual(report["aliases"], 11375)
        self.assertEqual(linked.procs[0], 0)
        self.assertEqual(linked.body+p.ROM, report["body"])
        self.assertNotEqual(linked.procs[7], 0)
        self.assertEqual(linked.procs[8], 0)
        self.assertEqual(p.locate(linked.proc_address(7)+p.ROM, report)["id"], 8)
        q = p.describe(5761)["packets"][1]
        moved = linked.proc_address(5760)+p.ROM+q["offset"]
        mapped = p.locate(moved, report)
        self.assertEqual(mapped["line"], q["line"])
        self.assertEqual(mapped["address"], moved)
        self.assertIsNone(p.locate(q["address"], report))
        call = next(c for c in p.describe(6161)["packets"] if c.get("target") == 914)
        base = linked.proc_address(6160) + p.ROM
        for arg in p.locate(base + call["offset"], report)["arguments"]:
            self.assertEqual(arg["operandAddress"], base + arg["offset"])
        # Native Script_GetProcedure masks all zero slots to the same new base.
        self.assertEqual(linked.body + (linked.procs[8] & 0xffffff), linked.proc_address(0))

    def test_live_redirect(self):
        edits = {6551: p.describe(6551)["source"].replace("-index(0)", "-index(1)"),
                 1430: "proc 1430 {}", 5761: easier_first_question()}
        base = BASE.read_bytes()
        image, info = p.rebuild(edits, layout="redirect", free_start=p.FREE+128)
        self.assertEqual(info["layout"], "redirect")
        self.assertEqual(image[p.CODE-p.ROM:p.END-p.ROM], base[p.CODE-p.ROM:p.END-p.ROM])
        self.assertEqual([span["what"].split()[0] for span in info["ranges"]], ["proc"]*3 + ["slot"]*3)
        for change in info["changes"]:
            self.assertGreaterEqual(change["address"], p.FREE+128)
            self.assertIsNone(p.locate(change["oldAddress"], info))
            self.assertEqual(p.locate(change["address"], info)["id"], change["id"])
        for pid in (0, 1):
            with self.assertRaisesRegex(ValueError, "redirect"):
                p.rebuild({pid: p.describe(pid)["source"]}, layout="redirect")

    def test_tail_limits(self):
        with self.assertRaisesRegex(ValueError, "overflow"):
            p.rebuild({5761: easier_first_question()}, free_start=p.LIMIT-16)
        with self.assertRaisesRegex(ValueError, "word-aligned"):
            p.rebuild({}, free_start=p.FREE+1)
        rom = bytearray(BASE.read_bytes())
        rom[p.FREE-p.ROM] = 1
        image, report = p.rebuild({5761: easier_first_question()}, rom, free_start=p.FREE+4)
        self.assertEqual(image[p.FREE-p.ROM], 1)
        self.assertEqual(report["changes"][0]["address"], p.FREE+4)

    def test_rejects_dangling_references(self):
        for text, why in [("@8();", "undefined"), ("print(text(65535));", "outside"),
                          ("command 0xffff();", "unknown registry")]:
            with self.subTest(text=text), self.assertRaisesRegex(ValueError, why):
                p.rebuild({1: "proc 1 { " + text + " }"})

    @vmcheck.needs_harness
    def test_quiz_vm(self):
        # Drive the actual judge at boot. Stub only its side effects because
        # the dialogue windows and rock puzzle stage have not been initialized.
        controls = {i: f"proc {i} {{}}" for i in (5762, 5763, 1025, 4932, 4949)}
        setup = []
        for chapter, advance, goal in [(2, 4, 5), (6, 7, 7), (9, 10, 0)]:
            setup.append(f"$st05_440_area_story = {chapter}; $quiz_next_story = {advance}; "
                         f"$st05_440_area_correct_weight = {goal};")
            for weight in range(19):
                setup.append(f"$scale_weight = {weight}; @judge_scale_answer(choice: 0);")
        setup.append("@judge_scale_answer(choice: 1);")
        controls[1430] = p.describe(1430)["source"].replace("{", "{\n" + "\n".join(setup), 1)
        for edits, first in [({}, (5,)), ({5761: easier_first_question()}, (4, 5))]:
            with self.subTest(first=first):
                image, _ = p.rebuild({**controls, **edits})
                calls = vmcheck.calls(image)
                calls = [i for i in calls if i in (5761, 5762, 5763, 4949)]
                self.assertEqual(calls[::2], [5761] * 58)
                self.assertEqual(calls[1::2], [5763 if weight in accepted else 5762
                                              for accepted in (first, (7,), range(19))
                                              for weight in range(19)] + [4949])

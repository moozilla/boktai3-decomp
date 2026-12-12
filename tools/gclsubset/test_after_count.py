"""Evidence for the inaccessible second set of town conversations."""
import os
from pathlib import Path
import shutil
import unittest

from tools.gclsubset import after_count, project, rooms, table_data, usage

BASE = Path(os.environ.get("BOKTAI3_ROM", project.ROOT / "baserom.gba"))


class Walk(unittest.TestCase):
    def test_checkpoints_and_conversation(self):
        for speaker, contact in (("girl", 2318), ("woman", 2236)):
            trial = after_count.trial(speaker=speaker)
            self.assertEqual(trial["save"], "0015.sav")
            self.assertEqual(trial["scripts"], [])
            self.assertEqual(trial["ready"], 2125)
            self.assertEqual(trial["chapters"][0]["at"], contact)
            self.assertEqual(sum(s["frames"] for s in trial["steps"][:-2]), contact)
            self.assertEqual(trial["steps"][-2], dict(keys="a", frames=5))
        for bad in (True, 0, 195):
            with self.assertRaises(ValueError):
                after_count.edits(threshold=bad)
        with self.assertRaises(ValueError):
            after_count.trial(speaker="unknown")


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class Residents(unittest.TestCase):
    def test_story_assignments(self):
        rows, _, _ = rooms._stock()
        writers = {r["id"] for r in usage.field("story")["uses"] if r["role"] == "write"}
        self.assertEqual(writers, {537, 541, 543, 875, 1664, 2787})
        for pid, value in ((541, 1), (543, 1), (1664, 194), (2787, 19)):
            self.assertIn(f"$story = {value};", project.describe(pid)["source"])
        targets = []
        for pid, row in rows.items():
            for call in row["calls"]:
                if call["target"] not in (537, 875, 5079):
                    continue
                slot = 5 if call["target"] == 5079 else 0
                kind, value = call["args"][slot][:2]
                if kind == "number":
                    targets.append(value)
                else:
                    self.assertEqual((pid, call["target"], kind, value), (5079, 875, "arg", 6))
        self.assertEqual(max(targets), 193)
        self.assertTrue(all("advance_story(value: 55)" in project.describe(i)["source"] for i in (1151, 3250)))

    def test_unique_bases_and_previous_message_boundaries(self):
        original = project._bank().rom
        offsets = [word & table_data.MASK for word in table_data._directory(original)]
        for pid, bases in ((3004, (53, 60)), (3122, (82, 90)), (3121, (118,))):
            for base in bases:
                refs = usage.text(base)["uses"]
                self.assertEqual({u["id"] for u in refs}, {pid})
                self.assertTrue(all("MessageWindow_SetMessageTable" in u["source"] for u in refs))
                self.assertEqual(offsets.count(offsets[base]), 1)
                address = table_data.DATA + offsets[base]
                self.assertNotIn(address.to_bytes(4, "little"), original)
                # MessageWindow_UpdatePageAdvance increments the string ID,
                # but END in TextState_StepPlayback completes the prior talk.
                start = table_data.DATA + offsets[base-1] - project.ROM
                previous = original[start:address-project.ROM].rstrip(bytes(1))
                self.assertTrue(previous.endswith(b"<END>"))

    def test_unchanged_operands_elsewhere(self):
        original = project._bank().rom
        expected = bytearray(original)
        patch = b"PATCH"
        for i in (0xe0da87, 0xe0ffa1, 0xe1001f, 0xe100ca):
            self.assertEqual(original[i-1:i+2], b"\x06\xb7\x28")
            expected[i:i+2] = b"\x37\x00"
            patch += i.to_bytes(3, "big") + b"\x00\x02\x37\x00"
        self.assertEqual(after_count.ips(), patch + b"EOF")
        edits = after_count.edits()
        self.assertEqual(set(edits), {3004, 3120, 3121, 3122})
        self.assertEqual(project.rebuild(edits, layout="overlay")[0], expected)
        # The walk uses real doors. No scene, story, inventory or text edits.
        trial = after_count.trial(fixed=True)
        self.assertEqual({r["id"]: r["source"] for r in trial["scripts"]}, edits)
        self.assertEqual(trial["steps"], after_count.trial()["steps"])
        self.assertEqual(after_count.ips(threshold=55), patch + b"EOF")
        self.assertNotEqual(after_count.ips(threshold=58), patch + b"EOF")

    def test_talk_handler_and_older_source(self):
        for pid, character in ((3004, 11), (3121, 12), (3122, 13)):
            record = project.describe(pid)
            self.assertEqual(record["stageRole"], f"talk_to_character_{character}")
            self.assertTrue(all(q["helper"] == 1155 for q in record["eventSites"]))
        new = {pid: project.describe(pid)["source"] for pid in (1155, 8796)}
        self.assertIn("-talk_proc(arg.talk_proc)", new[8796])
        old = {pid: s.replace("near_range", "unused_width").replace("proximity_range", "unused_depth")
               .replace("talk_proc:", "unused_proc:").replace("arg.talk_proc", "arg.unused_proc")
               for pid, s in new.items()}
        self.assertEqual(project.rebuild(old)[0], project._bank().rom)
        rows = [dict(id=pid, address=project.FREE+i*0x1000,
                     size=project.describe(pid)["size"], source=src)
                for i, (pid, src) in enumerate(old.items())]
        live = usage.view(rows)
        for row in rows:
            links = live.references(row["id"])
            self.assertTrue(links)
            self.assertTrue(all(link["edited"] and link["address"] == row["address"]+link["offset"]
                                for link in links))
            self.assertEqual([(link["line"], link["kind"], link["role"]) for link in links],
                             [(link["line"], link["kind"], link["role"])
                              for link in usage.references(row["id"])])

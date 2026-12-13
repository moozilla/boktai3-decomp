"""Cross-check GCL encounter evidence and exercise the stock interpreter."""
import os
from pathlib import Path
import re
import shutil
import unittest

from tools.gclsubset import project as p, rooms, vmcheck, wanted

BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class WantedTest(unittest.TestCase):
    def test_links(self):
        info = wanted.describe()
        self.assertEqual(wanted.edits(info["source"]), {})
        self.assertEqual([row["slot"] for row in info["targets"].values()], list(range(6)))
        kinds = set()
        for name, row in info["targets"].items():
            slot, reward = row["slot"], row["reward"]
            self.assertEqual(row["end"]-row["start"], row["count"]*2)
            self.assertIn(f"$wanted_status[{slot}] == 1", p.describe(1640)["source"])
            self.assertIn(f"text({row['hint']})", p.describe(2524)["source"])
            self.assertIn(f"text({row['message']})", p.describe(2213)["source"])
            self.assertIn(f"ref({p.describe(reward)['name']})", p.describe(2213)["source"])
            for pid in (reward, 2269):
                self.assertIn(f"text({row['table']})", p.describe(pid)["source"])
            for variant in row["variants"]:
                kinds.add(variant["normal"])
                src = p.describe(variant["normal"])["source"]
                self.assertIn(f"@roll_wanted_monster(kind: {variant['kind']})", src)
                rare = p.describe(variant["replacement"])
                self.assertIn(f"@{rare['name']}(", src)
                self.assertIn("-on_defeat(ref(defeat_wanted_monster))", rare["source"])
                self.assertIn(f"-script_values(65535, 65535, {slot})", rare["source"])
                self.assertEqual(wanted.encounter(variant["normal"])["species"], name)
        self.assertEqual(kinds, {pid for pid, row in p._bank().records.items()
                                 if "@roll_wanted_monster(" in row["source"]})
        self.assertIsNone(wanted.encounter(1500))  # regular-only Ghoul
        for pid, row in p._bank().symbols["procs"].items():
            if "spawnKey" in row:
                # A labeled vector can continue over several lines. Match
                # the options through the end of that native statement.
                options = re.findall(r"(?m)^\s*-\w+\([^;]*;", p.describe(pid)["source"])
                used = set(re.findall(r"\blocal\.(\w+)", " ".join(options)))
                for label in row["locals"].values():
                    self.assertIn(label, used, (pid, label))

    def test_site(self):
        example = next(site for site in rooms.scene(4006)["sites"]
                       if site["target"] == 1521 and site.get("selected") == 1523)
        self.assertEqual(example["wanted"], wanted.encounter(1523))
        self.assertEqual(example["wanted"]["kind"], 21)
        self.assertEqual(example["wanted"]["slot"], 4)
        self.assertEqual(example["wanted"]["replacement"], 1525)

    def test_guardrails_and_isolation(self):
        src = wanted.describe()["source"]
        for invalid in [-1, True, 0.5, 101]:
            with self.assertRaises(ValueError):
                wanted.edits(dict(src, chance=invalid))
        for invalid in [[], [{"category": 0, "item": 1}]*17, [None],
                        [{"category": 0, "item": 55}], [{"category": 2, "item": 48}]]:
            with self.assertRaises(ValueError):
                wanted.edits(dict(src, rewards=dict(src["rewards"], hound=invalid)))
        src["rewards"]["skeleton"] = [{"category": 0, "item": 3}]
        edits = wanted.edits(src)
        self.assertEqual(set(edits), {2217, 2269})
        self.assertNotIn("text(5453)", edits[2269])
        self.assertIn("text(5454)", edits[2269])
        image, _ = p.rebuild(edits, layout="redirect")
        for row in wanted.describe()["targets"].values():
            a, b = row["start"]-p.ROM, row["end"]-p.ROM
            self.assertEqual(image[a:b], p._bank().rom[a:b])

    @vmcheck.needs_harness
    def test_stock_vm(self):
        """Run real 1640/1641/2213 and reward callbacks. Observe 1119 just before item creation."""
        for threshold, custom in ((0, False), (100, False), (100, True)):
            with self.subTest(threshold=threshold, custom=custom):
                self._run(threshold, custom)

    def _run(self, threshold, custom):
        info = wanted.describe()
        source = info["source"]
        source["chance"] = threshold
        if custom:
            for name, row in info["targets"].items():
                source["rewards"][name] = [dict(category=0, item=10+row["slot"])]
        edits = wanted.edits(source)
        # Invoke the inventory-free Skeleton first. Mummy and Hound then add items.
        before = ["@create_title_windows();"]
        before += [f"command Inventory_RemoveAllItemsOfKindFromScript() -i({i});" for i in range(38)]
        expected = []
        placements = []
        for name in ("skeleton", "ghoul", "golem", "vorn", "mummy", "hound"):
            row = info["targets"][name]
            slot, kind = row["slot"], row["variants"][0]["kind"]
            before += [f"$wanted_encounter_rolled = 0; $dungeon = {row['dungeon']};",
                       f"$story = {row['story']-1}; $wanted_status[{slot}] = 1;"]
            if name == "golem":
                before.append("$light_phase = 2;")
            if name in ("mummy", "hound"):
                before.append(f"command Inventory_AddItem() -item({22 if name == 'mummy' else 3});")
            for eligible in (False, True):
                if eligible:
                    before.append(f"$story = {row['story']};")
                before.append(f"@roll_wanted_monster(kind: {kind});")
                rolled = int(eligible and threshold == 100)
                before.append(f"if ($wanted_encounter_rolled == {rolled}) {{@5763();}} else {{@5762();}}")
                expected += [1640, 5763]
            if not threshold:
                continue
            before += [f"@defeat_wanted_monster(0, 0, 0, 0, 0, {slot});",
                       f"if ($wanted_status[{slot}] == 2) {{@5763();}} else {{@5762();}}",
                       f"$wanted_count = 1; @claim_wanted_reward(species: {slot});",
                       f"if ($wanted_status[{slot}] == 3) {{@5763();}} else {{@5762();}}"]
            expected += [1641, 5763, 2213, row["reward"]]
            if not custom:
                expected.append(1128)
            expected += [1119, 5763, 5763]
            accepted = " || ".join(f"(arg.category == {i['category']} && arg.item == {i['item']})"
                                   for i in source["rewards"][name])
            placements.append(f"(arg.flag == {row['flag']} && ({accepted}))")
        # Fast-forward dialogue while keeping its actual callback argument. Skip
        # the unrelated room actors and issue only the generated re-entry tail.
        if custom:
            edits[2269] = "proc 2269 {\n" + edits[2269][edits[2269].index("  switch ("):]
            before.append("$wanted_count = 2; @2269();")
            expected += [1119, 5763]*6
        edits[1430] = "proc 1430 {\n" + "\n".join(before) + "\n}"
        edits.update({5762: "proc 5762 {}", 5763: "proc 5763 {}", 1022: "proc 1022 {call(arg.proc);}",
                      1026: "proc 1026 {}"})
        if placements:
            edits[1119] = ("proc 1119 {if (arg.spawn_mode == $wanted_count && "
                           "arg.flags == 16777474 && (" + " || ".join(placements)
                           + ")) {@5763();} else {@5762();}}")
        image, _ = p.rebuild(edits, layout="redirect")
        observed = {1640, 1641, 2213, *range(2214, 2220), 1119, 1128, 5762, 5763}
        self.assertEqual([i for i in vmcheck.calls(image) if i in observed], expected)

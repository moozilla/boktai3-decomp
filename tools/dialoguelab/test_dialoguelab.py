"""Read-only corpus and interoperability tests. Run this file directly."""
import argparse
from contextlib import redirect_stderr
import io
import json
from pathlib import Path
import re
import subprocess
import unittest

import dialoguelab as lab


def edit_cases(source):
    """One set of expected verdicts for both validators. Build examples in memory."""
    def menu(answer):
        return r"<LABEL=X></LABEL>Q\n <ALTER>" + answer + "</ALTER> <ALTER>B</ALTER>"

    for answer in ("Yes", r"\\name", r"\{", "A B"):
        yield menu("A"), menu(answer), True
    for answer in ("", " ", "　", "{05FF}", r"\n", r"A\nB", " {05FF}　"):
        yield menu("A"), menu(answer), False
    for tag in ("<NAME>", "<BIKE>", "<EXTEND=2>", "<VAR=1>"):
        yield menu(tag), menu(tag), True
    yield "A", "{05FF}", False
    yield "A<END>", "A<END>B", False
    yield "A<END>BC", "D<END>BC", True
    yield "A<END>BC", "A<END>BD", False
    yield "A<END>BC", "<END>BC", False
    yield "A<END>BC", "A<END>", False
    yield "A<END>BC<END>", "A<END>D<END>", False
    yield menu("A"), menu("A").replace("<ALTER>", "", 1), False
    yield source[6199], source[6199] + "OK", False
    yield source[8596], source[8596].replace("<END>", "OK<END>"), True
    question = source[6206]
    for answer in (r"\n", "{05FF}", "　"):
        yield question, re.sub(r"<ALTER>.*?</ALTER>", lambda _: "<ALTER>" + answer + "</ALTER>",
                               question, count=1), False
    for i in (229, 230, 231, 5820, 9263):
        yield source[i], source[i], True
        yield source[i], source[i] + "!", False


class DialogueTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        lab.setup(ROOT)
        cls.data = lab.dataset(ROOT, TARGET)
        cls.banks = lab.read_banks(ROOT, TARGET)
        cls.by_event = {b["event"]: b for b in cls.data["books"] if "event" in b}
        cls.examples = list(edit_cases(cls.data["source"]))
        payload = dict(cls.data, examples=cls.examples)
        result = subprocess.run(["node", str(lab.HERE / "test_engine.js")],
                                input=json.dumps(payload, ensure_ascii=False), text=True,
                                stdout=subprocess.PIPE, check=True)
        cls.report = json.loads(result.stdout)
        print("Engine checks passed")
        for key in ("swaps", "rejected", "layout", "lengths", "fixes", "recoveries", "balanceCount", "changed"):
            v = cls.report[key]
            print(f"{key} = {len(v) if hasattr(v, '__len__') else v}")

    def test_edit_guards(self):
        for n, (original, edit, valid) in enumerate(self.examples):
            with self.subTest(case=n):
                if valid:
                    lab.validate(original, edit)
                else:
                    with self.assertRaises(ValueError):
                        lab.validate(original, edit)
        for bad in ("1\tT\tA\n1\tT\tB", "1\tT\tA\tB", "1\tT"):
            with self.assertRaises(ValueError):
                lab.rows(bad)

    def test_playback_and_sites(self):
        import gcx
        source = self.data["source"]
        self.assertEqual(sum("<END>" in s for s in source.values()), 1795)
        self.assertEqual({i for i, s in source.items() if s.partition("<END>")[2]},
                         {229, 230, 231, 5820, 9263})
        image = gcx.Image(self.banks[0])
        for pid, text_id, sites in ((1005, 2128, [23, 29]), (1006, 2151, [62, 66])):
            lines = gcx.disassemble(image, pid - 1, names=False)
            raw = [n for n, (_, op) in enumerate(lines, 1) if op == f"command 0x1c64 r: text#{text_id}"]
            self.assertEqual(raw, sites)
            book = next(b for b in self.data["books"] if b["pid"] == pid)
            self.assertEqual([c["line"] for c in book["cues"] if text_id in c["ids"]], raw)
        self.assertEqual(self.by_event[36]["cues"][0]["ids"], [6198, 6199])
        self.assertNotIn("PLAYER", self.data["faces"])

    def test_bank_coverage(self):
        import cutscenes
        books = self.data["books"]
        self.assertEqual(len(self.data["source"]), 9895)
        actual = {(b["pid"], c["line"], c["id"]) for b in books for c in b["cues"]}
        expected = set()
        for pid, lines in cutscenes.scan()["procs"].items():
            for n, (_, t) in enumerate(lines, 1):
                if m := re.fullmatch(r"command 0x(?:1c64|71e7) r: text#(\d+)", t):
                    expected.add((pid, n, int(m[1])))
        self.assertEqual(expected, actual)
        self.assertEqual(len(actual), 1600)
        pages = set()
        for b in books:
            for c in b["cues"]:
                group = c["ids"]
                self.assertEqual(group, list(range(c["id"], c["id"] + len(group))))
                if c["menu"]:
                    self.assertEqual(len(group), 1)
                else:
                    self.assertIn("<END>", self.data["source"][group[-1]])
                    self.assertFalse(any("<END>" in self.data["source"][i] for i in group[:-1]))
                pages.update(group)
        self.assertEqual(len(pages), 6935)

    def test_event_runs_and_answer_order(self):
        import cutscenes
        self.assertEqual(sum(bool(b.get("fork")) for b in self.by_event.values()), 10)
        self.assertEqual(len(self.by_event), 212)
        for event, b in self.by_event.items():
            self.assertEqual(b["mode"], "event")
            start = next(s for s in cutscenes.scan()["starts"] if s["event"] == event)
            for c in b["cues"]:
                row = cutscenes.table()[event][c["step"]]
                self.assertTrue(any(m["kind"] == 1 and m["cmd"] == 0
                                    and (m["args"][0] & 65535) == start["ids"][0] for m in row))
                if c["route"] >= 0:
                    route = b["fork"]["routes"][c["route"]]
                    self.assertGreaterEqual(c["step"], route["step"])
                    self.assertGreaterEqual(c["case"], route["case"])
        book = self.by_event[36]
        self.assertEqual(book["fork"]["callback"], 3311)
        self.assertEqual([r["step"] for r in book["fork"]["routes"]], [14, 28])
        # The reverse-order event would fail a branch split by bank order.
        other = self.by_event[150]
        self.assertGreater(other["fork"]["routes"][0]["step"], other["fork"]["routes"][1]["step"])
        self.assertEqual(other["cues"][-1]["route"], 1)

    def test_answer_advisories(self):
        _, _, _, source, target, digest = self.banks
        swaps = {}
        for i, initial in target.items():
            labels = re.findall(r"<ALTER>(.*?)</ALTER>", initial)
            if len(labels) < 2 or labels[0].strip() == labels[1].strip():
                continue
            labels[0], labels[1] = labels[1], labels[0]
            order = iter(labels)
            edit = re.sub(r"<ALTER>.*?</ALTER>", lambda _: f"<ALTER>{next(order)}</ALTER>", initial)
            try:
                warning = lab.validate(source[i], edit, initial)
            except ValueError:
                continue
            self.assertEqual(warning, "Answer swap detected against starting text", i)
            swaps[i] = edit
        self.assertEqual(sorted(swaps), self.report["swaps"])
        self.assertIn(6206, swaps)
        start = target[6206]
        patch = dict(format="dialoguelab/1", base=digest,
                     changes=[dict(id=6206, before=start, after=swaps[6206])])
        out = io.StringIO()
        with redirect_stderr(out):
            result = lab.materialize(ROOT, TARGET, patch)
        self.assertIn("#6206 · Answer swap detected", out.getvalue())
        self.assertIn("original slot", out.getvalue())
        self.assertEqual(lab.rows(result)[6206], swaps[6206])

        def menu(*xs):
            return " ".join(f"<ALTER>{x}</ALTER>" for x in xs)

        jp, base = menu("A", "B", "C"), menu("1", "2", "3")
        self.assertIsNone(lab.validate(jp, "Prompt " + base, base))
        self.assertEqual(lab.validate(jp, menu(" 1", "2", "3"), base), "Answer text changed")
        dynamic = menu("<EXTEND=0>A", "<EXTEND=1>B")
        moved_text = menu("<EXTEND=0>B", "<EXTEND=1>A")
        self.assertEqual(lab.validate(dynamic, moved_text), "Answer swap detected in literal text")
        for values, note in (("BAC", "Answer swap detected against Japanese"),
                             ("132", "Answer swap detected against starting text"),
                             ("1DD", "Repeated answer labels"),
                             ("2D3", "An answer label appears in another slot"),
                             ("XDZ", "Answer text changed")):
            self.assertEqual(lab.validate(jp, menu(*values), base), note)

    def test_menu_followups(self):
        books = self.data["books"]
        answers = {c["id"]: c["answers"] for b in books for c in b["cues"] if c.get("answers")}
        self.assertEqual(len(answers), 40)
        self.assertEqual([r[0]["id"] for r in answers[3992]["routes"]], [3994, 4002])
        self.assertEqual(len(answers[9749]["routes"]), 6)
        sites = {(b["pid"], c["line"], c["id"]) for b in books for c in b["cues"]}
        for info in answers.values():
            for route in info["routes"]:
                for hit in route:
                    self.assertIn((hit["path"][-1], hit["line"], hit["id"]), sites)

    def test_keyboard(self):
        import gcx
        from datafmt import text_bank
        rom, _, _, source, target, digest = self.banks
        image = gcx.Image(rom)
        for pid in (1458, 1459, 1775):
            ops = [op for _, op in gcx.disassemble(image, pid - 1, names=False)
                   if op.startswith("command 0xfe3f ")]
            self.assertTrue(any("h: text#9516 k: text#9601 " in op for op in ops))
        _, inverse = lab.mapping()
        self.assertEqual(len(lab.NAME_KEYS), 170)
        self.assertTrue(all(len(text_bank.encode_string(source[i], inverse)) == 2 for i in lab.NAME_KEYS))
        patch = dict(format="dialoguelab/1", base=digest,
                     changes=[dict(id=9516, before=target[9516], after="A")])
        warnings = io.StringIO()
        with redirect_stderr(warnings):
            lab.materialize(ROOT, TARGET, patch)
        self.assertIn("1 modified name-entry", warnings.getvalue())

    def test_browser_encoder_agreement(self):
        from datafmt import text_bank
        _, _, _, source, target, _ = self.banks
        _, inverse = lab.mapping()
        bad = []
        for s in source.values():
            lab.validate(s, s)
        for i, s in target.items():
            try:
                lab.validate(source[i], s)
            except ValueError:
                bad.append(i)
                continue
            self.assertEqual(len(text_bank.encode_string(s, inverse)), self.report["lengths"].get(str(i)), i)
        self.assertEqual(self.report["rejected"], bad)

    def test_materialize_and_restore(self):
        from datafmt import text_bank
        rom, manifest, original, source, target, _ = self.banks
        patch = self.report["patch"]
        edits = {c["id"]: c["after"] for c in patch["changes"]}
        self.assertGreaterEqual(len(edits), 2)
        for overlay, bank in ((False, source), (True, target)):
            warnings = io.StringIO()
            with redirect_stderr(warnings):
                result = lab.materialize(ROOT, TARGET, patch, overlay)
            count = sum(bank[i] != source[i] for i in lab.NAME_KEYS)
            if count:
                self.assertIn(f"{count} modified name-entry keys", warnings.getvalue())
            else:
                self.assertEqual(warnings.getvalue(), "")
            self.assertEqual(lab.rows(result), bank | edits)
            for f in (original, result):
                self.assertEqual(len(re.findall(r"^\d+\tB\t", f, re.M)), 82)
            project = lambda text: [l for l in text.splitlines() if "\tT\t" not in l]
            self.assertEqual(project(original), project(result))
        # Encoding the untouched source recovers the whole bank byte for byte.
        encoded = text_bank.encode(original, manifest.start, manifest.end)
        raw = b"".join(x.to_bytes(size, "little") for size, x, _ in encoded)
        self.assertEqual(raw, rom[manifest.start-lab.BASE:manifest.end-lab.BASE])

    def test_invalid_patch(self):
        patch = self.report["patch"]
        first = patch["changes"][0]
        for invalid in (dict(patch, base=""), dict(patch, changes=[first, first]),
                        dict(patch, changes=[dict(first, id=-1)]),
                        dict(patch, changes=[dict(first, before="")]),
                        dict(patch, changes=[dict(first, after=first["after"]+r"\x00")]),
                        dict(patch, changes=[dict(first, after=first["after"]+"<")])):
            with self.assertRaises(ValueError):
                lab.materialize(ROOT, TARGET, invalid)

    def test_offline_interactions(self):
        subprocess.run(["node", str(lab.HERE / "test_page.js")],
                       input=lab.render(self.data), text=True, check=True)

    def test_single_file(self):
        html = lab.render(self.data)
        self.assertEqual(html.count("</script>"), 3)
        self.assertNotIn(str(ROOT), html)
        self.assertIn("connect-src 'none'", html)
        self.assertNotRegex(html, r"<script[^>]+src=")
        self.assertFalse(any(token in html for token in ("/*catalogue*/", "/*theme.css*/", "/*app.js*/")))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=lab.HERE.parents[1])
    parser.add_argument("--target", type=Path)
    args = parser.parse_args()
    ROOT, TARGET = args.root.resolve(), args.target
    unittest.main(argv=[__file__], verbosity=2, warnings="ignore")

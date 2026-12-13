"""Existing and extended text IDs, including a real Script_LoadScript boot."""
import os
from pathlib import Path
import shutil
import struct
import unittest

from tools.gclsubset import courses, dialogue as d, project as p, table_data, vmcheck

BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))


class PagesTest(unittest.TestCase):
    def test_pages(self):
        b = d.Book()
        self.assertEqual(b.message("<LABEL=OTENKO>Otenko</LABEL>:\nWait!", "Listen."), d.FIRST)
        choice = b.choice("Wake it with...", "A heartbeat", "A sunbeam")
        self.assertEqual(choice, d.FIRST + 3)
        self.assertEqual(d.inspect(b.texts[choice])["choices"], ["A heartbeat", "A sunbeam"])
        self.assertEqual(b.texts[choice+1], d.END)
        self.assertEqual(b.rows()[2], dict(id=d.FIRST+2, text=d.END))
        self.assertEqual(d.inspect("a\\nbあ")["widths"], [1, 3])
        self.assertEqual(d._encode("aあ"), b"a\x80\x01\x00")

    def test_unsafe_markup(self):
        for s in ("", "a\0b", "<LABEL", "<WEIGHT>a", "</LABEL>", "<END>oops",
                  "<EXTEND=100>", "<PROC=256>", "<ALTER></ALTER>", "<ALTER>x\ny</ALTER>",
                  "W"*29, "あ"*15, "a\nb\nc\nd", "<PROC=0>"*17):
            with self.subTest(page=s), self.assertRaises(ValueError):
                d.inspect(s)
        b = d.Book()
        with self.assertRaises(ValueError):
            b.message("Safe", "<END>")
        with self.assertRaises(ValueError):
            b.choice("Choose", "Just one")
        self.assertEqual(b.rows(), [])


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class TextTableTest(unittest.TestCase):
    def test_inline_operand_is_not_evaluated(self):
        for command in ("MessageWindow_SetMessageTable", "ChoiceMenu_Reload"):
            with self.subTest(command=command), self.assertRaisesRegex(ValueError, "literal -text"):
                p.rebuild({1430: f"proc 1430 {{ command {command}() -text(arg1); }}"})

    def test_existing(self):
        base = BASE.read_bytes()
        self.assertEqual(d.rebuild({})[0], base)
        image, report = d.rebuild({1340: "Seconds"})
        self.assertEqual(report["table"], table_data.INDEX)
        self.assertEqual(report["textCount"], 9977)
        pos = table_data.DATA + (p._read(image, table_data.INDEX+4*1340) & table_data.MASK)
        self.assertEqual(image[pos-p.ROM:pos-p.ROM+8], b"Seconds\0")
        with self.assertRaisesRegex(ValueError, "conflicting"):
            d.rebuild({1340: "Time"}, image, free_start=p.FREE + 8)

    def test_composition(self):
        base = bytearray(BASE.read_bytes())
        base[0x12345] ^= 1
        course = courses.describe(2193)["source"]
        course["events"] = [dict(x=63, y=18, kind=2)]
        input_image, first = courses.rebuild({2193: course}, base)
        start = p.FREE+first["freeUsed"]
        book = d.Book()
        sid = book.message("Hold still.", "<WEIGHT>Listen.</WEIGHT>")
        image, t = d.rebuild({**book.texts, 1340: "Seconds"}, input_image, free_start=start)
        self.assertEqual(t["table"], start)
        self.assertEqual(t["textCount"], d.FIRST+3)
        self.assertEqual(p._read(image, start+4*2192), p._read(input_image, table_data.INDEX+4*2192))
        self.assertEqual(image[0x12345], base[0x12345])
        replay = bytearray(input_image)
        for row in t["ranges"]:
            lo, hi = row["start"]-p.ROM, row["end"]-p.ROM
            replay[lo:hi] = image[lo:hi]
        self.assertEqual(replay, image)
        free = start+t["freeUsed"]
        edits = {1430: f"proc 1430 {{ command Script_DiscardValueIfZero(text({sid})); }}"}
        out, info = p.rebuild(edits, rom=image, text_count=t["textCount"],
                              free_start=free, layout="redirect")
        self.assertEqual(out[start-p.ROM:free-p.ROM], image[start-p.ROM:free-p.ROM])
        self.assertTrue(info["freeUsed"] > 0)
        with self.assertRaisesRegex(ValueError, "script or section"):
            p.rebuild(edits, rom=image, free_start=free)
        for count, at in ((t["textCount"]+1, free), (t["textCount"], start), (False, free)):
            with self.subTest(count=count, at=at), self.assertRaises(ValueError):
                p.rebuild(edits, rom=image, text_count=count, free_start=at)
        corrupt = bytearray(image)
        struct.pack_into("<I", corrupt, start-p.ROM+4*2192, 0x80000000)
        with self.assertRaisesRegex(ValueError, "binary"):
            p.rebuild(edits, rom=corrupt, text_count=t["textCount"], free_start=free)

    def test_guards(self):
        for values in ({2193: "road"}, {d.FIRST+1: "gap"}, {-1: "under"}, {32768: "over"},
                       {True: "boolean"}, {"100": "string"}):
            with self.subTest(values=values), self.assertRaises(ValueError):
                d.rebuild(values)
        with self.assertRaisesRegex(ValueError, "overflow"):
            d.rebuild({d.FIRST: "too far"}, free_start=p.LIMIT-4)
        busy = bytearray(BASE.read_bytes())
        busy[p.FREE-p.ROM+8] = 1
        with self.assertRaisesRegex(ValueError, "occupied"):
            d.rebuild({d.FIRST: "collision"}, busy)

    @vmcheck.needs_harness
    def test_text_pointer_seen_by_game(self):
        image, t = d.rebuild({d.FIRST: "Did you hear it?"})
        # A raw page still gets a completion record, since MessageWindow
        # advances to the next directory entry after a NUL.
        self.assertEqual(t["changes"][-1]["text"], d.END)
        edits = {1430: "proc 1430 { @16000(); }",
                 16000: f"proc 16000 {{ r700.int[0x378] = text({d.FIRST}); }}"}
        image, _ = p.rebuild(edits, image, allow_new=True, layout="redirect",
                             text_count=t["textCount"], free_start=p.FREE+t["freeUsed"])
        # At 0821A7D4 the stock decoder has just returned from the
        # lookup for operand type fourteen with the page pointer in r0.
        rows = vmcheck.probes(image, lookup=0x0821ADD4, result=0x0821A7D4)
        self.assertIn(16000, [int(r["r0"], 16) for r in rows if r["probe"] == "call"])
        self.assertIn(d.FIRST, [int(r["r0"], 16) for r in rows if r["probe"] == "lookup"])
        self.assertIn(t["changes"][0]["start"],
                      [int(r["r0"], 16) for r in rows if r["probe"] == "result"])

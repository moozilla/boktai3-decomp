"""Reproducible Field Lab fixtures, independent of the ROM and the main index."""
import base64
import contextlib
import gzip
import hashlib
import io
import json
from pathlib import Path
import re
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from fieldlab.__main__ import main, source_base
from fieldlab.catalog import Catalog, classify, safe_path, trace
from fieldlab.query import Query, find
from fieldlab.scan import FORMAT, Scanner, load_clang, scan
from fieldlab.web import render


C = "src/use.c"
H = "include/types.h"
PORT = {
    "types": {
        "struct State": {"k": "struct", "size": 8, "fields": [
            {"name": "epoch", "off": 0}, {"name": "unknown04", "off": 4}]},
        "struct View": {"k": "struct", "size": 8, "fields": [
            {"name": "epoch", "off": 0}, {"name": "reached", "off": 5}]},
    },
    "globals": {"gState": {"addr": 0x02001000}, "gSlot": {"addr": 0x02001200}},
}


def member(name, off, size, typ, target="", ptr=0, n=0, line=1, bit=0, bits=0):
    return [name, off, size, typ, target, ptr, n, line, bit, bits]


def stream(root, full=True):
    records = [
        ["start", "testrevision", Scanner.FLAGS, FORMAT, full],
        ["digest", C, hashlib.sha256((root / C).read_bytes()).hexdigest()],
        ["digest", H, hashlib.sha256((root / H).read_bytes()).hexdigest()],
        ["record", "a", "State", H, 1, 8, "struct", [
            member("epoch", 0, 4, "int"), member("unknown04", 4, 4, "u8[4]", n=4)]],
        ["record", "b", "View", H, 2, 8, "struct", [
            member("epoch", 0, 4, "int", line=2), member("reached", 4, 1, "u8", line=2)]],
        ["record", "c", "Unrelated", H, 3, 8, "struct", [
            member("epoch", 0, 4, "int", line=3), member("elsewhere", 4, 1, "u8", line=3)]],
        ["record", "d", "Box", H, 4, 20, "struct", [
            member("states", 0, 16, "struct State[2]", "a", n=2, line=4),
            member("slot", 16, 4, "struct View *", "b", ptr=1, line=4)]],
        ["record", "e", "Union", H, 5, 8, "union", [
            member("whole", 0, 8, "u8[8]", n=8), member("first", 0, 4, "int")]],
        ["record", "f", "State", C, 1, 4, "struct", [member("epoch", 0, 4, "int")]],
        ["func", "Pass", C, 1, 4, [[0, "a"]], False],
        ["func", "Consume", C, 5, 10, [[0, "b"]], False],
        ["use", "a", "unknown04", C, 2, 11, "Pass", "W", "Assign"],
        ["use", "b", "reached", C, 6, 11, "Consume", "R", ""],
        ["use", "b", "reached", C, 6, 11, "Consume", "R", ""],
        ["use", "b", "reached", C, 7, 10, "Consume", "M", "OrAssign"],
        ["use", "b", "reached", C, 8, 8, "Consume", "A", "address"],
        ["use", "c", "elsewhere", C, 9, 8, "Consume", "R", ""],
        ["call", "Consume", 0, "a", C, 3, "Pass"],
        ["prototype", "Consume", H, 1, [[0, "a"]]],
        ["global", "gSlot", "b", 1, 0, H, 2],
        ["global", "gSlot", "b", 1, 0, C, 1],
        ["global", "gState", "a", 0, 0, H, 1],
        ["end", {"digest": 2}],
    ]
    return "\n".join(json.dumps(row) for row in records) + "\n"


class Fixture(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for path in (C, H):
            (self.root / path).parent.mkdir(exist_ok=True)
            (self.root / path).write_text("decl\nstate->unknown04[0] = 1;\nConsume(state);\n}\n"
                                          "int Consume(struct View *v) {\nif (v->reached) {\n"
                                          "v->reached |= 1;\nreturn &v->reached;\n}\n}\n")
        progress = {"files": [C], "categories": [{"units": [{"functions": [
            ["Consume", "08001230", 64, 0, 0, 0]]}]}]}
        (self.root / "PROGRESS.json").write_text(json.dumps(progress))
        self.raw = stream(self.root)
        self.data = Catalog(self.root, PORT, "https://example.invalid/blob/revision").load(io.StringIO(self.raw))
        self.query = Query(self.data)
        self.catalog = self.root / "catalog.json"
        self.catalog.write_text(json.dumps(self.data))

    def get(self, text, **kw):
        return self.query.describe(find(self.data, text)[0], **kw)

    def test_opaque_name_heuristic(self):
        self.assertEqual(classify("unknown4E2"), "unknown")
        self.assertEqual(classify("padding_0x2E"), "gap")
        self.assertEqual(classify("paddingMode"), "named")
        self.assertEqual(classify("unrelated"), "named")
        self.assertEqual(find(self.data, "unknown"), [("field", 1, 4)])
        self.assertEqual(find(self.data, ""), [])

    def test_never_join_by_offset_or_tag(self):
        self.assertEqual(len(find(self.data, "State")), 2)
        self.assertEqual(len(self.data["relations"]), 1)
        self.assertEqual(self.data["relations"][0]["anchors"], [("epoch", 0, 4)])
        self.assertEqual(self.get("Unrelated+4")["related"], [])
        manual = self.get("View+4", compare="Unrelated")["manual"][0]
        self.assertEqual(manual["status"], "offset comparison only")
        self.assertNotIn("evidence", manual)
        self.assertFalse(any("Unrelated" in row["peer"] for row in self.query.leads()))

    def test_lead_provenance_and_scores(self):
        leads = self.query.leads(category="gap")
        self.assertEqual(len(leads), 1)
        lead = leads[0]
        self.assertEqual(lead["focus"], "State.unknown04")
        self.assertEqual(lead["peer"], "View.reached")
        self.assertEqual(lead["offset"], 4)
        self.assertEqual(lead["score"], 8 + 3 + 1 + 2 + 2)
        evidence = lead["evidence"]
        self.assertEqual(evidence["witnesses"], 2)
        self.assertEqual(evidence["evidence"][0]["kind"], "argument")
        self.assertEqual(evidence["evidence"][0]["peer"]["location"], "src/use.c:5")
        self.assertEqual(self.query.leads("View", category="names"), [])

    def test_nested_by_value_storage_and_pointer_stop(self):
        hits = find(self.data, "Box.states[1].unknown04[2]")
        self.assertEqual(hits, [("record", 3, 14)])
        self.assertEqual(self.get("Box+14")["fields"][-1]["field"], "State.unknown04")
        self.assertFalse(find(self.data, "Box.states[2].epoch"))
        self.assertFalse(find(self.data, "Box.slot.reached"))
        self.assertEqual(self.get("Box+0x10")["fields"][0]["pointerTo"], "View")
        self.assertTrue(self.get("View")["owners"][0]["pointer"])
        self.assertFalse(self.get("State")["owners"][0]["pointer"])
        self.assertEqual(len(trace(self.data, 4, 2)), 2)
        self.assertEqual(self.get("Box+20")["status"], "offset outside record")

    def test_source_roles_and_witnesses(self):
        view = self.get("View.reached")
        field = view["fields"][0]
        self.assertEqual(field["counts"], {"R": 1, "M": 1, "A": 1})
        self.assertEqual(field["accesses"][0]["url"], "https://example.invalid/blob/revision/src/use.c#L6")
        self.assertEqual([e["mode"] for e in self.get("View 4", mode="write")["fields"][0]["accesses"]],
                         ["modify"])
        peer = self.get("State+0x04", compare="View")["related"][0]
        self.assertEqual(peer["members"][0]["accesses"][0]["mode"], "read")
        self.assertEqual(self.get("View+4")["port"]["state"], "different")
        self.assertEqual(self.get("State+4")["port"]["state"], "agree")
        with self.assertRaises(ValueError):
            self.get("View+4", compare="Missing")

    def test_companions_stay_in_the_declared_record(self):
        data = self.data
        # View.epoch and Unrelated.elsewhere are both in Consume. Only one is a sibling.
        data["uses"].append([2, 1, 0, "R", "", 1])
        query = Query(data)
        related = query.companions(3, 6)
        self.assertEqual([x["field"] for x in related], ["View.epoch"])
        self.assertEqual(related[0]["functions"], 1)

    def test_addresses_and_pointer_slots(self):
        self.assertEqual(self.get("0800123A")["function"], "Consume")
        self.assertEqual(self.get("0x0800126f")["count"], 4)
        self.assertFalse(find(self.data, "08001270"))
        self.assertEqual(self.get("02001004")["storage"]["fields"][0]["field"], "State.unknown04")
        self.assertEqual(self.get("02001004")["selectedAddress"], 0x02001004)
        self.assertEqual(self.get("02001004")["address"], 0x02001000)
        slot = self.get("02001203")
        self.assertEqual(len(slot["declarations"]), 2)
        self.assertIsNone(slot["target"]["offset"])
        self.assertNotIn("storage", slot)
        self.assertFalse(find(self.data, "02001204"))
        self.assertEqual(len(find(self.data, "gSlot")), 1)

    def test_stale_inputs_rejected(self):
        with self.assertRaisesRegex(ValueError, "Incomplete"):
            Catalog(self.root).load(io.StringIO(self.raw.rsplit("\n", 2)[0]))
        new = self.root / "src/extra.c"
        new.write_text("")
        with self.assertRaisesRegex(ValueError, "file list"):
            Catalog(self.root).load(io.StringIO(self.raw))
        new.unlink()
        (self.root / H).write_text("changed")
        with self.assertRaisesRegex(ValueError, "changed"):
            Catalog(self.root).load(io.StringIO(self.raw))

    def test_cli_and_json(self):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            status = main(["find", "View+4", "--catalog", str(self.catalog), "--json", "--mode", "read"])
        self.assertEqual(status, 0)
        modes = [a["mode"] for a in json.loads(out.getvalue())[0]["fields"][0]["accesses"]]
        self.assertEqual(modes, ["read", "modify"])
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            status = main(["leads", "View", "--catalog", str(self.catalog), "--kind", "gap"])
        self.assertEqual(status, 0)
        self.assertIn("State.unknown04", out.getvalue())

    def test_safe_paths_and_links(self):
        for path in ("src/../../outside", "../src/thing", "/etc/file", "tools/no.c"):
            with self.assertRaises(ValueError):
                safe_path(path)
        for bad in ("http://example.invalid", "https://u:p@example.invalid", "https://example.invalid/?token=x"):
            with self.assertRaises(ValueError):
                source_base(self.root, "test", bad)

    def test_offline_html_encodes_source_text(self):
        self.data["sites"][0][2] = "</script><script>throw 'unsafe';</script>"
        self.catalog.write_text(json.dumps(self.data))
        html = self.root / "page.html"
        render(self.catalog, html)
        text = html.read_text()
        self.assertNotIn("throw 'unsafe'", text)
        payload = re.search(r'id="catalog"[^>]+>([^<]+)</script>', text)[1]
        self.assertEqual(gzip.decompress(base64.b64decode(payload)), self.catalog.read_bytes())
        self.assertNotIn("<script src=", text)


class SyntaxFixture(unittest.TestCase):
    def test_typed_member_roles_from_clang(self):
        try:
            load_clang()
        except (RuntimeError, ImportError) as exc:
            self.skipTest(str(exc))
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "src").mkdir()
            (root / "include").mkdir()
            (root / H).write_text("""
struct View { int field; };
struct Holder { struct View inner; struct View *ptr; int list[3]; int index; };
""")
            (root / C).write_text("""
#include "types.h"
void address(int *);
int consume(struct Holder *obj) {
    obj->inner.field = 1;
    obj->ptr->field |= 2;
    ++obj->list[obj->index];
    address(&obj->inner.field);
    return obj->inner.field + sizeof(obj->ptr->field);
}
""")
            output = root / "stream"
            with contextlib.redirect_stderr(io.StringIO()):
                scan(root, output)
            with output.open() as fh:
                data = Catalog(root).load(fh)
            self.assertEqual(data["errors"], [])
            roles = {f["name"]: f["uses"] for f in data["fields"]}
            self.assertEqual(roles["field"], {"W": 1, "M": 1, "A": 1, "R": 1})
            self.assertEqual(roles["inner"], {})
            self.assertEqual(roles["ptr"], {"R": 1})
            self.assertEqual(roles["list"], {"M": 1})
            self.assertEqual(roles["index"], {"R": 1})


if __name__ == "__main__":
    unittest.main()

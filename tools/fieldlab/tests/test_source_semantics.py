"""Regression tests for record identity, array access and included source paths."""
import contextlib
from io import StringIO
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from fieldlab.catalog import Catalog, trace
from fieldlab.query import Query, find
from fieldlab.scan import FORMAT, Scanner, load_clang


def observe(files):
    with TemporaryDirectory() as tmp, contextlib.chdir(tmp):
        for path, text in files.items():
            Path(path).parent.mkdir(exist_ok=True)
            Path(path).write_text(text)
        stream = StringIO()
        scan = Scanner(stream)
        scan.emit("start", "", scan.FLAGS, FORMAT, False)
        for name in files:
            if name.endswith(".c"):
                scan.parse(name)
        scan.emit("end", scan.counts.copy())
        data = Catalog(".").load(stream.getvalue().splitlines())
        assert not data["errors"], data["errors"]
        return data


def member(data, name):
    return next(f for f in data["fields"] if f["name"] == name)


def offsets(data, path):
    return [row[2] for row in find(data, path)]


class SourceSemantics(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            load_clang()
        except (RuntimeError, ImportError) as exc:
            raise unittest.SkipTest(str(exc)) from exc
        cls.d = observe({"src/one.c": """struct Table {
    int prefix;
    unsigned short grid[3][4];
    int *pointer;
    union { int word; struct { short lo, hi; }; };
    unsigned :0;
    unsigned last;
};
void take(unsigned short *);
void update(struct Table *p) {
    take(p->grid[1]);
    p->grid[0][1] = 1;
    p->pointer[1] = p->grid[0][2];
    p->hi++;
    (void)sizeof(p->word);
}
"""})

    def test_stride(self):
        self.assertEqual(offsets(self.d, "Table.grid[1]"), [12])
        self.assertEqual(offsets(self.d, "Table.grid[2][3]"), [26])
        self.assertEqual(offsets(self.d, "Table.grid[3]"), [])
        self.assertEqual(offsets(self.d, "Table.grid[1][4]"), [])
        self.assertEqual(offsets(self.d, "Table.grid[1][2][0]"), [])
        self.assertEqual(offsets(self.d, "Table.grid[-1]"), [])

    def test_filters(self):
        query = Query(self.d)
        hi = self.d["fields"].index(member(self.d, "hi"))
        for mode in ("read", "write", "modify"):
            self.assertEqual(len(query.field(hi, 3, mode)["accesses"]), 1)

    def test_named_member(self):
        d = observe({"src/t.c": "struct S { int pad; union { int a; short b; } named; };"})
        self.assertEqual(offsets(d, "S.named.a"), [4])
        self.assertEqual(offsets(d, "S.a"), [])

    def test_decay(self):
        self.assertEqual(member(self.d, "grid")["uses"], {"W": 1, "A": 1, "R": 1})

    def test_pointer_only_use_does_not_qualify_a_lead(self):
        data = observe({"src/palette.c": """struct Palette { unsigned short colors[32]; };
struct Other { unsigned char unknown00[64]; };
void output(unsigned short *);
void render(struct Other *p) {
    struct Palette *palette = (struct Palette *)p;
    output(palette->colors);
}
"""})
        self.assertEqual(member(data, "colors")["uses"], {"A": 1})
        self.assertEqual(len(data["relations"]), 1)
        self.assertFalse(data["leads"])

    def test_control(self):
        self.assertEqual(member(self.d, "hi")["uses"], {"M": 1})
        self.assertEqual(member(self.d, "word")["uses"], {})
        self.assertEqual(member(self.d, "pointer")["uses"], {"R": 1})
        hit = Query(self.d).field(self.d["fields"].index(member(self.d, "hi")), 3)["accesses"][0]
        self.assertEqual((hit["location"], hit["column"]), ("src/one.c:14", 8))

    def test_promoted(self):
        self.assertEqual(offsets(self.d, "Table.hi"), [34])
        rid = find(self.d, "Table+34")[0][1]
        self.assertIn("hi", [self.d["fields"][i]["name"] for i, _ in trace(self.d, rid, 34)])

    def test_zero_width(self):
        rid = find(self.d, "Table+36")[0][1]
        self.assertEqual([self.d["fields"][i]["name"] for i, _ in trace(self.d, rid, 36)], ["last"])

    def test_header_target(self):
        files = {"include/link.h": "struct Local; struct Header { struct Local *local; };"}
        for name in "ab":
            files["src/" + name + ".c"] = ('#include "link.h"\nstruct Local { int %s; };\n'
                'void %s(struct Header *h) { h->local->%s++; }' % (name, name, name))
        for order in [files, dict(reversed(files.items()))]:
            d = observe(order)
            self.assertEqual(len(find(d, "Local+0")), 2)
            self.assertIsNone(member(d, "local")["ref"], "shared declaration has two distinct private targets")
            self.assertFalse(d["relations"])

    def test_included_locations(self):
        d = observe({"src/site.c": 'struct Packet {\n#include "part.h"\n};\nvoid set(struct Packet *p) {\n#include "op.h"\n}\n',
                     "include/part.h": "int value;", "include/op.h": "p->value = 2;"})
        item = Query(d).field(0, 2)
        self.assertEqual(item["declaration"]["location"], "include/part.h:1")
        self.assertEqual(item["accesses"][0]["location"], "include/op.h:1")

    def test_provenance(self):
        d = observe({"src/a.c": """struct A { int unk0; };
struct B { int named; };
struct C { int extra; };
struct B *direct(struct A *a) { return (struct B *)a; }
struct C *lossy(struct A *a) { return (struct C *)(unsigned char)(unsigned long)a; }
"""})
        self.assertEqual([p[1] for r in d["relations"] for p in r["proof"]], ["direct"])

    def test_comparison(self):
        d = observe({"src/a.c": "struct Base { int unk0; };\nstruct Other { int code; };",
                     "src/b.c": "struct Other { int code; };"})
        result = Query(d).describe(find(d, "Base+0")[0], compare="Other")
        self.assertEqual(len(result["manual"]), 2)
        self.assertEqual(len({r.get("declaration", {}).get("location") for r in result["manual"]}), 2)

    def test_declared_pointer(self):
        d = observe({"src/a.c": "struct A { int unk0; };\nextern struct A *link;",
                     "src/b.c": "struct B { int code; };\nextern struct B *link;"})
        self.assertEqual(len(d["relations"]), 1)
        self.assertEqual(d["relations"][0]["proof"][0][0], "global")
        self.assertFalse(d["uses"])
        self.assertFalse(d["leads"])


if __name__ == "__main__":
    unittest.main()

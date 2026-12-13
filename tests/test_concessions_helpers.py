"""tools/concessions.py: steering behind an inline's call boundary (the helper kinds) and empty
loop bodies. Each case is a small synthetic tree; none is game source."""
import os
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import concessions as c  # noqa: E402


class Tree(unittest.TestCase):
    def tree(self, files):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        for rel, text in files.items():
            os.makedirs(Path(tmp.name, rel).parent, exist_ok=True)
            Path(tmp.name, rel).write_text(text)
        c._selector_cache.pop(tmp.name, None)
        c._literal_params_cache.pop(tmp.name, None)
        return tmp.name

    def found(self, files, rel="src/a.c"):
        root = self.tree(files)
        return [(s.line, s.kind) for s in c.helper_sites(rel, files[rel], root) if not s.excused]


class SelectorParam(Tree):
    HEADER = """enum Style { STYLE_DASH, STYLE_GRAB };
static inline void Orbit_Begin(struct P *p, enum Style style)
{
    if (style == STYLE_GRAB)
        p->angle = p->facing;
    else
        p->angle = Round(p->facing);
}
"""

    def test_constant_at_every_call(self):
        files = {"include/orbit.h": self.HEADER,
                 "src/a.c": '#include "orbit.h"\nvoid f(struct P *p)\n{\n    Orbit_Begin(p, STYLE_GRAB);\n}\n',
                 "src/b.c": '#include "orbit.h"\nvoid g(struct P *p)\n{\n    Orbit_Begin(p, STYLE_DASH);\n}\n'}
        self.assertEqual(self.found(files), [(4, "selector-param")])

    def test_a_runtime_caller_makes_it_a_real_decision(self):
        files = {"include/orbit.h": self.HEADER,
                 "src/a.c": '#include "orbit.h"\nvoid f(struct P *p)\n{\n    Orbit_Begin(p, STYLE_GRAB);\n}\n',
                 "src/b.c": '#include "orbit.h"\nvoid g(struct P *p, enum Style s)\n{\n    Orbit_Begin(p, s);\n}\n'}
        self.assertEqual(self.found(files), [])

    def test_ternary_and_local_selectors(self):
        unit = """static inline void Note(struct C *c, u32 phase)
{
    c->flags |= phase == PHASE_PROBE ? 0x40 : 2;
}
static inline void Rate(struct R *r, u32 rate, s16 source)
{
    r->rate = rate;
    if (source == 1 && rate < 2)
        r->rate = 2;
}
void f(struct C *c, struct R *r, u32 v)
{
    Note(c, PHASE_PROBE);
    Note(c, PHASE_WAIT);
    Rate(r, v, 1);
}
"""
        self.assertEqual(self.found({"src/a.c": unit}),
                         [(13, "selector-param"), (14, "selector-param"), (15, "selector-param")])

    def test_a_parameter_used_as_a_value_is_not_a_selector(self):
        unit = """static inline s32 Clamp(s32 x, s32 high)
{
    if (x > high)
        x = high;
    return x;
}
s32 f(s32 v)
{
    return Clamp(v, 9) + Clamp(3, 9);
}
"""
        self.assertEqual(self.found({"src/a.c": unit}), [])

    def test_excused_at_the_definition(self):
        unit = """// concession-ok(selector-param): the two styles are one documented operation
static inline void Pick(struct P *p, u32 grab)
{
    if (grab)
        p->x = 1;
}
void f(struct P *p)
{
    Pick(p, 1);
}
"""
        self.assertEqual(self.found({"src/a.c": unit}), [])


class StoreHelper(Tree):
    def test_store_devices(self):
        files = {"include/state.h": """static inline void State_Write(s16 *slot, s32 value)
{
    *slot = value;
}
#define State_Store(field, value) \\
    ({ __typeof__(&gState->field) field_ = &gState->field; *field_ = (value); })
static inline void Merge(u8 *field, u8 bits)
{
    bits |= *field;
    *field = bits;
}
static inline void Set(struct P *p, u32 value)
{
    p->duration = value;
}
""", "src/a.c": """#include "state.h"
void f(struct P *p, s32 v)
{
    State_Write(&gState->life, v);
    State_Store(delay, 5);
    Merge(&p->bits, 4);
    Set(p, v);
}
"""}
        self.assertEqual(self.found(files), [(4, "store-helper"), (5, "store-helper"), (6, "store-helper")])


class FieldAddress(Tree):
    def test_member_address_returned_or_written_out(self):
        unit = """static inline struct Collider *Prepare(struct Actor *a, u8 parts)
{
    struct Collider *body = &a->base.colliderA;
    body->cost = 1u << parts;
    return body;
}
static inline u32 Test(struct Actor *a, u32 mask, u32 **flags)
{
    u32 active = a->flags & mask;
    *flags = &a->flags;
    return active != 0;
}
static inline struct Item *At(struct List *l, s32 i)
{
    return &l->items[i];
}
static inline struct Vec *Where(struct Target *t)
{
    if (t->flags & 1)
        return &t->target.collider->position;
    return &t->target.actor->position;
}
void f(struct Actor *a, struct List *l, s32 i)
{
    u32 *flags;
    struct Collider *body = Prepare(a, 2);
    if (Test(a, 4, &flags))
        *flags = 0;
    At(l, i)->used = 1;
    Where(a->target)->x = 0;
}
"""
        self.assertEqual(self.found({"src/a.c": unit}), [(26, "field-address"), (27, "field-address")])


class SingleUsePredicate(Tree):
    UNIT = """static inline u8 Removed(struct Actor *a)
{
    u16 mask = 0x1000;

    if (mask & a->flags)
        return 1;
    return 0;
}
static inline u8 Ready(struct Actor *a)
{
    return a->timer == 0 ? TRUE : FALSE;
}
static inline s32 Distance(struct Actor *a)
{
    return a->x - a->target;
}
void f(struct Actor *a)
{
    if (Removed(a))
        return;
    if (Ready(a) && Ready(a->next))
        g(Distance(a));
}
"""

    def test_only_a_once_used_predicate(self):
        self.assertEqual(self.found({"src/a.c": self.UNIT}), [(19, "single-use-predicate")])

    def test_a_header_predicate_is_shared_api(self):
        files = {"include/p.h": self.UNIT.split("static inline s32")[0],
                 "src/a.c": '#include "p.h"\nvoid f(struct Actor *a)\n{\n    if (Removed(a))\n        return;\n}\n'}
        self.assertEqual(self.found(files), [])


class EmptyLoopBody(unittest.TestCase):
    def kinds(self, text):
        return [s.kind for s in c.sites(text, "src/a.c") if s.kind == "empty-loop-body"]

    def test_counting_loops_with_nothing_in_them(self):
        self.assertEqual(self.kinds("void f(struct S *s)\n{\n    s32 j;\n    for (j = 0; j < s->n; j++) {\n"
                                    "        DEBUG_PRINT();\n    }\n}\n"), ["empty-loop-body"])
        self.assertEqual(self.kinds("void f(s32 n)\n{\n    while (n--)\n        ;\n}\n"), ["empty-loop-body"])
        self.assertEqual(self.kinds("void f(s32 n)\n{\n    do {\n    } while (--n);\n}\n"), ["empty-loop-body"])

    def test_busy_waits_and_real_bodies_are_ordinary(self):
        self.assertEqual(self.kinds("void f(void)\n{\n    while (REG_DMA3CNT_H & 0x8000) {\n    }\n}\n"), [])
        self.assertEqual(self.kinds("void f(void)\n{\n    while (gVBlankOccurred == 0)\n        ;\n}\n"), [])
        self.assertEqual(self.kinds("void f(void)\n{\n    while (!Poll())\n        ;\n}\n"), [])
        self.assertEqual(self.kinds("void f(s32 n)\n{\n    do {\n        n--;\n    } while (n);\n}\n"), [])
        self.assertEqual(self.kinds("void f(void)\n{\n    do {\n    } while (0);\n}\n"), [])
        self.assertEqual(self.kinds("s32 f(const u16 *keys, s32 n, u16 key)\n{\n    s32 j;\n"
                                    "    for (j = 0; j < n && keys[j] != key; j++)\n        ;\n    return j;\n}\n"), [])
        self.assertEqual(self.kinds("s32 f(s32 amount)\n{\n    for (; amount > 99; amount -= 100)\n"
                                    "        ;\n    return amount;\n}\n"), [])

    def test_lint_accepts_an_excuse(self):
        text = ("void f(s32 n)\n{\n    // concession-ok(empty-loop-body): a delay loop the hardware manual asks for\n"
                "    while (n--)\n        ;\n}\n")
        self.assertEqual([s.kind for s in c.warnings(c.sites(text, "src/a.c"))], [])
        self.assertEqual(c.lint(text, "src/a.c"), [])


if __name__ == "__main__":
    unittest.main()

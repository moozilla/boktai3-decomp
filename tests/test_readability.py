"""tools/readability.py: what the census finds in small synthetic units, and what it does not
let a respelling hide."""
import sys
import unittest
from pathlib import Path

try:
    import pycparser  # noqa: F401  (the project venv has it; tools/test_all.py runs the venv)
except ImportError:  # pragma: no cover
    raise unittest.SkipTest("pycparser is not installed (run under build/venv)")

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import readability as r  # noqa: E402

TYPEDEFS = frozenset({"u8", "s8", "u16", "s16", "u32", "s32", "bool8"})

HEADER = """\
enum ActorState { ACTOR_STATE_IDLE, ACTOR_STATE_WALK, ACTOR_STATE_JUMP };
#define ACTOR_FLAG_HIDDEN 0x40
struct Actor { u32 state; u32 flags; u16 unk1C; u16 counter2AC; };
static inline u16 Actor_ReadRaw(struct Actor *actor)
{
    return *(u16 *)((u8 *)actor + 0x1C);
}
"""


def census(files, rom, lint=None):
    """Run pass 1 and pass 2 over {path: text}; ROM is {function: address}."""
    facts = {path: r.file_facts(path, text, TYPEDEFS, set(rom)) for path, text in files.items()}
    facts = {k: r.json.loads(r.json.dumps(v)) for k, v in facts.items()}
    rom_index = {}
    for path, ff in facts.items():
        for f in ff["functions"]:
            if f["name"] in rom:
                rom_index[f["name"]] = (rom[f["name"]], path)
    records, helpers = r.census(facts, lint or {}, rom_index)
    return {rec["name"]: rec for rec in records}, {h["name"]: h for h in helpers}


def reasons(rec):
    return sorted({f["reason"] for f in rec["findings"]})


class Findings(unittest.TestCase):
    def test_clean_function(self):
        unit = '#include "actor.h"\n' + """\
void Actor_Hide(struct Actor *actor)
{
    s32 i;
    for (i = 0; i < 4; i++)
        actor->flags |= ACTOR_FLAG_HIDDEN;
    actor->state = ACTOR_STATE_IDLE;
}
"""
        recs, _ = census({"include/actor.h": HEADER, "src/objects/actor.c": unit}, {"Actor_Hide": 0x08000100})
        self.assertEqual(recs["Actor_Hide"]["class"], "clean", recs["Actor_Hide"]["findings"])

    def test_placeholders_and_raw_offsets(self):
        unit = """\
struct A { u32 w13c; };
u32 Thing_Read(void *arg0, u32 b)
{
    struct A *sp10 = arg0;
    u32 value = ((u8 *)arg0)[8];
    value += *(u16 *)((u8 *)arg0 + 0x1C);
    return sp10->w13c + value + b;
}
"""
        recs, _ = census({"src/objects/thing.c": unit}, {"Thing_Read": 0x08000200})
        rec = recs["Thing_Read"]
        details = {(f["reason"], f["detail"]) for f in rec["findings"]}
        self.assertIn(("placeholder-name", "arg0"), details)
        self.assertIn(("placeholder-name", "b"), details)
        self.assertIn(("placeholder-name", "sp10"), details)
        self.assertIn(("placeholder-name", "struct A"), details)
        self.assertIn(("placeholder-field", "w13c"), details)
        self.assertEqual(sum(f["reason"] == "raw-offset" for f in rec["findings"]), 2)
        self.assertEqual(rec["class"], "hard")

    def test_loop_counters_coordinates_and_p_are_names(self):
        unit = """\
s32 Grid_Sum(struct Grid *p, s32 x, s32 z)
{
    s32 i, total = 0;
    for (i = 0; i < 8; i++)
        total += p->cells[i] + x * z;
    return total;
}
"""
        recs, _ = census({"src/scene/grid.c": unit}, {"Grid_Sum": 0x08000300})
        self.assertEqual(recs["Grid_Sum"]["class"], "clean", recs["Grid_Sum"]["findings"])

    def test_offset_named_member_and_numbered_name(self):
        unit = '#include "actor.h"\n' + """\
void Actor_UpdateState26Command(struct Actor *actor)
{
    actor->counter2AC++;
}
"""
        recs, _ = census({"include/actor.h": HEADER, "src/a/b.c": unit},
                         {"Actor_UpdateState26Command": 0x08000400})
        self.assertEqual(reasons(recs["Actor_UpdateState26Command"]), ["numbered-name", "offset-field"])
        self.assertEqual(recs["Actor_UpdateState26Command"]["class"], "minor")

    def test_padded_view_cast_is_a_raw_offset(self):
        unit = """\
struct ShopSaleView { u8 unknown0[0x1AF0]; s32 pair; };
s32 Shop_Tick(struct Shop *shop)
{
    return ((struct ShopSaleView *)shop)->pair;
}
"""
        recs, _ = census({"src/ui/shop.c": unit}, {"Shop_Tick": 0x08000500})
        self.assertIn("raw-offset", reasons(recs["Shop_Tick"]))

    def test_goto_and_macro_defined_functions(self):
        unit = """\
STATE_COMMAND_WAIT(Npc_WaitForState4A, 0x4a)
s32 Npc_Find(struct Npc *npc)
{
    if (npc->id)
        goto found;
    return 0;
found:
    return 1;
}
"""
        recs, _ = census({"src/npc/npc.c": unit}, {"Npc_WaitForState4A": 0x08000600, "Npc_Find": 0x08000610})
        self.assertEqual(reasons(recs["Npc_Find"]), ["goto"])
        self.assertEqual(reasons(recs["Npc_WaitForState4A"]), ["numbered-name"])


class NotGameable(unittest.TestCase):
    """Moving text around must not change the census."""

    def test_respelling_keeps_findings(self):
        a = """\
u32 Thing_Read(void *arg0)
{
    return *(u16 *)((u8 *)arg0 + 0x1C);
}
"""
        b = """\
u32
Thing_Read (void * arg0)
{
    return * ( u16 * ) ( ( ( u8 * ) arg0 ) +
                         0x1C );  /* comment */
}
"""
        ra, _ = census({"src/x/a.c": a}, {"Thing_Read": 1})
        rb, _ = census({"src/x/a.c": b}, {"Thing_Read": 1})
        strip = lambda rec: sorted((f["reason"], f["detail"]) for f in rec["findings"])  # noqa: E731
        self.assertEqual(strip(ra["Thing_Read"]), strip(rb["Thing_Read"]))

    def test_raw_offset_moved_into_a_helper_still_counts(self):
        unit = '#include "actor.h"\n' + """\
u16 Actor_GetSpeed(struct Actor *actor)
{
    return Actor_ReadRaw(actor);
}
"""
        recs, helpers = census({"include/actor.h": HEADER, "src/a/actor.c": unit}, {"Actor_GetSpeed": 1})
        found = recs["Actor_GetSpeed"]["findings"]
        self.assertTrue(any(f["reason"] == "raw-offset" and "via Actor_ReadRaw" in f["detail"] for f in found))
        self.assertIn("Actor_ReadRaw", helpers)

    def test_raw_offset_macro_counts_at_the_caller(self):
        unit = """\
#define FIELD_AT(p, off) (*(u32 *)((u8 *)(p) + (off)))
u32 Panel_Read(struct Panel *panel)
{
    return FIELD_AT(panel, 0x24);
}
"""
        recs, _ = census({"src/ui/panel.c": unit}, {"Panel_Read": 1})
        self.assertIn("raw-offset", reasons(recs["Panel_Read"]))

    def test_conditional_branches_follow_the_matching_build(self):
        unit = """\
s32 Thing_Get(struct Thing *thing)
{
#ifdef UBFIX
    s32 var_4 = 0;
    return var_4;
#else
    return thing->value;
#endif
}
"""
        recs, _ = census({"src/x/t.c": unit}, {"Thing_Get": 1})
        self.assertEqual(recs["Thing_Get"]["class"], "clean", recs["Thing_Get"]["findings"])


class Roles(unittest.TestCase):
    def test_magic_number_needs_a_visible_constant_in_the_same_role(self):
        named = '#include "actor.h"\nvoid Actor_Walk(struct Actor *a2) { a2->state = ACTOR_STATE_WALK; }\n'
        literal = '#include "actor.h"\nvoid Actor_Jump(struct Actor *actor) { actor->state = 1; actor->flags = 1; }\n'
        hidden = 'struct Actor { u32 state; };\nvoid Other_Set(struct Actor *actor) { actor->state = 1; }\n'
        recs, _ = census({"include/actor.h": HEADER, "src/a/w.c": named, "src/a/j.c": literal,
                          "src/b/o.c": hidden},
                         {"Actor_Walk": 1, "Actor_Jump": 2, "Other_Set": 3})
        magic = [f["detail"] for f in recs["Actor_Jump"]["findings"] if f["reason"] == "magic-number"]
        self.assertEqual(magic, ["1 -> ACTOR_STATE_WALK"])  # flags has no named use: no finding
        self.assertNotIn("magic-number", reasons(recs["Other_Set"]))  # the header is not included


    def test_hard_coded_address_with_a_named_one(self):
        regs = "#define REG_BASE 0x4000000\n#define REG_ADDR_IME (REG_BASE + 0x208)\n"
        unit = '#include "io.h"\nvoid Irq_Disable(void) { *(u16 *)0x4000208 = 0; *(u16 *)0x4000300 = 0; }\n'
        recs, _ = census({"include/io.h": regs, "src/e/irq.c": unit}, {"Irq_Disable": 1})
        magic = [f["detail"] for f in recs["Irq_Disable"]["findings"] if f["reason"] == "magic-number"]
        self.assertEqual(magic, ["0x4000208 -> REG_ADDR_IME"])


class Lint(unittest.TestCase):
    def test_linter_sites_map_to_reasons(self):
        unit = """\
void Thing_Set(struct Thing *thing)
{
    u32 mask = 4;
    thing->flags |= mask;
}
"""
        lint = {"src/x/t.c": [[3, "warning", "literal-local", ""], [4, "warning", "literal-param", ""],
                              [4, "warning", "const-local", ""]]}
        recs, _ = census({"src/x/t.c": unit}, {"Thing_Set": 1}, lint)
        self.assertEqual(reasons(recs["Thing_Set"]), ["constant-argument", "parked-constant", "steering"])
        self.assertEqual(recs["Thing_Set"]["class"], "hard")

    def test_classify_thresholds(self):
        self.assertEqual(r.classify([])["class"], "clean")
        self.assertEqual(r.classify([("constant-argument", 1, "")])["class"], "clean")
        self.assertEqual(r.classify([("view-cast", 1, "")])["class"], "minor")
        self.assertEqual(r.classify([("placeholder-name", 1, "a")])["class"], "minor")
        self.assertEqual(r.classify([("placeholder-name", 1, "a"), ("placeholder-name", 2, "b")])["class"], "hard")
        self.assertEqual(r.classify([("raw-offset", 1, "")] * 1 + [("view-cast", 1, "")])["class"], "hard")


if __name__ == "__main__":
    unittest.main()

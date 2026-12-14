"""tools/concessions.py: the concession kinds, the concession-ok escape hatch and the score."""
import os
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import concessions as c  # noqa: E402


def kinds(text, path=None, **kw):
    return [s.kind for s in c.counted(c.sites(text, path, **kw))]


class Kinds(unittest.TestCase):
    def test_macro_parameter_can_supply_a_hard_register(self):
        import depin
        source = '#define READ(out, reg) register unsigned tmp __asm__(reg) = 4; out = tmp'
        self.assertEqual(kinds(source), ["pin"])
        hint, = depin.hints(source)
        self.assertEqual(depin.drop(source, hint),
                         '#define READ(out, reg) unsigned tmp = 4; out = tmp')
        self.assertEqual(kinds('register unsigned normal; asm(SAVE_CONTEXT);'), [])

    def test_asm_forms(self):
        self.assertEqual(kinds('void f(void) { register int x asm("r4"); }'), ["pin"])
        self.assertEqual(kinds('void f(void) { register int x asm("ip") = 0; }'), ["pin"])
        self.assertEqual(kinds('void f(int x) { asm("" : "+r"(x)); }'), ["operand"])
        self.assertEqual(kinds('void f(void) { asm("" ::: "r4"); }'), ["clobber"])
        self.assertEqual(kinds('void f(void) { asm(""); asm volatile("" ::: "memory"); }'), ["barrier", "barrier"])

    def test_empty_bodies_and_debug_nop(self):
        self.assertEqual(kinds("void f(void) { do {\n} while (0); }"), ["empty-loop"])
        self.assertEqual(kinds("void f(int x) { if (g(x)) { } }"), ["empty-if"])
        self.assertEqual(kinds("void f(int x) { if (g(x)) {\n DEBUG_PRINT();\n } }"), [])
        self.assertEqual(kinds("void f(void) { DEBUG_NOP(); }"), ["debug-nop"])
        self.assertEqual(kinds("void f(void) { do { g(); } while (0); }"), ["grouping-loop"])

    def test_volatile_objects_not_hardware(self):
        self.assertEqual(kinds("void f(void) { volatile u32 zero = 0; }"), ["volatile"])
        self.assertEqual(kinds("void f(void) { u16 *volatile p = q; }"), ["volatile"])
        self.assertEqual(kinds("void f(s32 *p) { g(*(volatile s32 *)&p->x); }"), ["volatile"])
        self.assertEqual(kinds("void f(void) { volatile u16 *reg = (vu16 *)0x4000000; *(vu16 *)&REG_IE = 1; }"), [])

    def test_volatile_typedef_locals(self):
        for alias in ("vu8", "vu16", "vu32", "vs8", "vs16", "vs32"):
            with self.subTest(alias=alias):
                self.assertEqual(kinds("void f(void) { " + alias + " zero; }"), ["volatile"])
                self.assertEqual(kinds("void f(void) { " + alias + " values[2] = {0}; }"), ["volatile"])
                self.assertEqual(kinds("void f(void) { " + alias + " *reg = REG_ADDR; }"), [])
        self.assertEqual(kinds("void f(vu32 *zero) { *zero = 0; }"), [])
        self.assertEqual(kinds("// vu32 zero;\nvoid f(void) { u32 zero; }"), [])
        for alias in ("vu8", "vu16", "vu32", "vu64", "vs8", "vs16", "vs32", "vs64",
                      "vbool8", "vbool16", "vbool32"):
            for declaration in (f"{alias} zero;", f"{alias} zero = 0;",
                                f"const {alias} zero = 0;", f"{alias} const zero = 0;",
                                f"{alias} buffer[4];", f"{alias} first, second;",
                                f"volatile {alias} zero = 0;"):
                with self.subTest(declaration=declaration):
                    self.assertEqual(kinds(f"void f(void) {{ {declaration} }}"), ["volatile"])

    def test_volatile_value_parameters(self):
        self.assertEqual(kinds("void f(volatile int value) { use(value); }"), ["volatile"])
        self.assertEqual(kinds("void f(u8 *out, volatile s32 value) { use(out, value); }"), ["volatile"])
        self.assertEqual(kinds("void f(vu16 value) { use(value); }"), ["volatile"])
        self.assertEqual(kinds("void f(volatile u16 *reg) { use(*reg); }"), [])
        self.assertEqual(kinds("int f(int value) { return (volatile u32 const)value; }"), [])

    def test_volatile_typedef_hardware_and_noncode(self):
        source = '''typedef vu32 HardwareWord;
extern vu16 gInterruptFlags;
struct DmaRegisters { vu32 source, destination, control; };
static inline void f(void)
{
    vu32 *dma = (vu32 *)0x040000D4;
    const vu16 *status = (const vu16 *)0x04000004;
    /* vu32 zero; */
    Print("vu32 zero;");
}
'''
        self.assertEqual(kinds(source), [])

    def test_volatile_typedef_macro_and_line_numbers(self):
        source = '#define CLEAR() do { vu32 zero = 0; Copy(&zero); } while (0)\n\nvoid f(void)\n{\n    vu16 value;\n}\n'
        self.assertEqual(c.sites(source, kinds=("volatile",)),
                         [c.Site(1, "volatile"), c.Site(5, "volatile")])
        self.assertEqual(c.sites(source, kinds=("pin",)), [])

    def test_volatile_typedef_allow_and_library_rules(self):
        source = "void f(void) {\n    // concession-ok(volatile): the DMA fill source must be stored in memory\n    vu32 zero = 0;\n}\n"
        self.assertEqual(c.sites(source), [c.Site(3, "volatile", True)])
        self.assertEqual(c.lint(source), [])
        self.assertEqual(kinds("void f(void) { vu32 zero; }", "src/lib/runtime.c"), [])

    def test_comments_are_not_code(self):
        self.assertEqual(kinds('void f(void) { /* asm("") */ g(); } // DEBUG_NOP()'), [])

    def test_const_local_in_scalar_declaration_group(self):
        source = """void f(void)
{
    u32 kind, zero;
    s16 one = 1, phase;
    u8 direction, count;
    u32 value = Select(0, one);
}
"""
        self.assertEqual(c.sites(source), [c.Site(3, "const-local"), c.Site(4, "const-local")])

    def test_dead_local_updates_discard_only_their_own_scalar(self):
        source = """void f(s32 frame)
{
    {
        u32 folded = (u32)frame;
        folded += folded >> 3;
        folded += folded >> 5;
    }
}
"""
        self.assertEqual(c.sites(source), [c.Site(5, "dead-local-update")])
        self.assertEqual(kinds(source.replace("folded >> 5;", "folded >> 5;\n        emit(folded);")), [])
        self.assertEqual(kinds(source.replace("folded >> 5", "ReadSample()")), [])
        self.assertEqual(kinds(source.replace("(u32)frame;", "Publish(&folded);")), [])

    def test_tracked_kinds_are_not_counted(self):
        text = "void f(u8 *p) { again: g(); goto again; }"
        self.assertEqual(kinds(text), [])
        self.assertEqual([s.kind for s in c.sites(text)], ["goto"])

    def test_constant_raw_offsets_count_and_variable_ones_do_not(self):
        self.assertEqual(kinds("void f(struct A *p) { *(u16 *)((u8 *)p + 0x172) = 1; }"), ["raw-offset"])
        self.assertEqual(kinds("u16 f(const u16 *t, u32 o) { return *(const u16 *)((const u8 *)t + o); }"), [])

    def test_single_use_macro_site(self):
        text = "#define ONCE(x) do { g(x); } while (0)\nvoid f(int x) { ONCE(x); }"
        self.assertEqual(kinds(text, single_use={"ONCE"}), ["single-use-macro"])

    def test_alias_and_cflags(self):
        self.assertEqual(c.aliases('extern int CpuSetResult(const void *, void *, u32) asm("CpuSet");\n'),
                         {"CpuSetResult": False})
        self.assertIsNone(c.cflags("// CFLAGS: -O2 -mthumb-interwork\n"))
        self.assertFalse(c.cflags("// CFLAGS: -O2 -mthumb-interwork -fno-expensive-optimizations\n").excused)
        self.assertTrue(c.cflags("// CFLAGS: -O0\n", "src/lib/x.c").excused)


class Allow(unittest.TestCase):
    def test_same_line_and_line_above(self):
        same = "void f(void) { DEBUG_NOP();  // concession-ok(debug-nop): the release build kept this hook\n}"
        above = "void f(void) {\n    // concession-ok(debug-nop): the release build kept this hook\n    DEBUG_NOP();\n}"
        self.assertEqual(kinds(same), [])
        self.assertEqual(kinds(above), [])
        self.assertEqual(c.lint(same), [])
        self.assertEqual(c.lint(above), [])

    def test_an_allow_does_not_reach_further(self):
        text = "// concession-ok(debug-nop): the release build kept this hook\n\nvoid f(void) { DEBUG_NOP(); }"
        self.assertEqual(kinds(text), ["debug-nop"])
        self.assertTrue(any("nothing" in p or "no debug-nop" in p for p in c.lint(text)))

    def test_pins_cannot_be_excused(self):
        text = 'void f(void) { register int x asm("r4"); // concession-ok(pin): the original did this\n}'
        self.assertEqual(kinds(text), ["pin"])
        self.assertTrue(any("never" in p for p in c.lint(text)))

    def test_reason_and_kind_are_required(self):
        self.assertTrue(any("reason" in p for p in c.lint("void f(void) { DEBUG_NOP(); // concession-ok(debug-nop)\n}")))
        self.assertTrue(any("unknown" in p for p in c.lint("x; // concession-ok(hack): because it matched better\n")))

    def test_library_sources_are_exempt_from_judgment_calls(self):
        self.assertEqual(kinds("void f(void) { volatile u8 chIdx; }", "src/lib/m4a/m4a.c"), [])
        self.assertEqual(kinds('void f(void) { register int x asm("r4"); }', "src/lib/m4a/m4a.c"), ["pin"])


class Score(unittest.TestCase):
    def test_share_of_lines_without_a_concession(self):
        body = "void f(void)\n{\n    a();\n    b();\n    c();\n    DEBUG_NOP();\n}\n"
        self.assertEqual(c.score(body, 0), 100.0)
        self.assertEqual(c.score(body, 1), 80.0)  # 5 code lines (the signature counts), 1 with a concession
        self.assertLess(c.score("void f(void) {\n" + "a();\n" * 5000 + "}\n", 1), 100)


class Tree(unittest.TestCase):
    def test_every_allow_comment_is_valid(self):
        """The repository's concession-ok comments name an excusable kind, give a reason and excuse something."""
        sys.path.insert(0, str(ROOT / "tools"))
        from statement_macros import single_use_names
        once = frozenset(single_use_names(ROOT))
        problems = []
        for sub in ("src", "include"):
            for dirpath, _, files in os.walk(ROOT / sub):
                for f in files:
                    if f.endswith((".c", ".h")):
                        path = Path(dirpath, f)
                        text = path.read_text(errors="replace")
                        if "concession-ok" in text:
                            rel = path.relative_to(ROOT)
                            # the same literal-param finder as the command line (literal_param_sites
                            # is the legacy inventory and misses calls through included helpers)
                            params = c.literal_argument_sites(rel, text, ROOT)
                            problems += c.lint(text, rel, single_use=once,
                                               tree=c._annotation_sites(rel, text, params))
        self.assertEqual(problems, [])


def warns(text, path=None):
    return [s.kind for s in c.warnings(c.sites(text, path))]


class GroupingLoop(unittest.TestCase):
    """A one-pass do-while with no exit of its own only groups statements: scored, not a warning."""

    def test_loop_step_grouping_is_scored(self):
        text = ("void f(void) {\n    for (; i < 16; i++) {\n        g(i);\n        do {\n            p += 4;\n"
                "            slot++;\n        } while (0);\n    }\n}\n")
        self.assertEqual(kinds(text, kinds=c.SCORED), ["grouping-loop"])
        self.assertEqual(warns(text), [])

    def test_exits_owned_by_nested_loops_and_switches_do_not_count(self):
        for body in ("for (;;) { if (a) break; }", "switch (a) { case 1: break; }", "while (x) break;"):
            text = "void f(void) {\n    do {\n        " + body + "\n        b = 1;\n    } while (0);\n}\n"
            self.assertEqual(kinds(text), ["grouping-loop"], body)

    def test_own_break_or_continue_is_a_structured_exit(self):
        for body in ("if (a) break;", "switch (a) { case 1: continue; }"):
            text = "void f(void) {\n    do {\n        " + body + "\n        b = 1;\n    } while (0);\n}\n"
            self.assertEqual(kinds(text), [], body)
            self.assertEqual(warns(text), ["once-loop"], body)

    def test_macro_bodies_and_excuses(self):
        self.assertEqual(kinds("#define SET(x) do { x = 0; } while (0)\nvoid f(void) {\n    SET(a);\n}\n"), [])
        ok = ("void f(void) {\n    do {\n        a = 0;\n    } while (0);  // concession-ok(grouping-loop):"
              " expansion of the SDK's DmaClear macro\n}\n")
        self.assertEqual(kinds(ok), [])


class Warnings(unittest.TestCase):
    def test_once_loop_with_a_body_but_not_in_a_macro(self):
        self.assertEqual(warns("void f(void) {\n    do {\n        if (a)\n            break;\n        zero = 0;\n    } while (0);\n}\n"),
                         ["once-loop"])
        self.assertEqual(warns("#define SET(x) do { x = 0; } while (0)\nvoid f(void) {\n    SET(a);\n}\n"), [])
        self.assertEqual(kinds("void f(void) {\n    do { } while (0);\n}\n"), ["empty-loop"])

    def test_small_forms(self):
        self.assertEqual(warns("void f(void) {\n    int zero = 0;\n    a = ({ int v = t; v; });\n    *(&z) = 1;\n    u32 *new_var;\n}\n"),
                         ["const-local", "stmt-expr", "addr-deref", "placeholder-name"])

    def test_expression_macro_with_one_wrapped_assignment(self):
        macro = " \\\n".join((
            "#define SAMPLE(table, i) ({",
            "    const u16 *sample;",
            "    do { sample = &(table)[i]; } while (0);",
            "    sample;",
            "})",
        )) + "\n"
        text = "\n" + macro + "void f(void) {\n    use(SAMPLE(table, 1), SAMPLE(table, 2));\n}\n"
        self.assertEqual(c.warnings(c.sites(text)), [c.Site(2, "stmt-expr")])
        # An ordinary expression macro can capture an argument for repeated reads.
        capture = "#define SQUARE(x) ({ int value = (x); value * value; })\n"
        self.assertEqual(warns(capture), [])
        # A loop with additional statements may do work beyond assigning the result.
        checked = macro.replace("sample = &(table)[i];", "checkIndex(i); sample = &(table)[i];")
        self.assertEqual(warns(checked), [])

    def test_subtracting_a_negated_variable(self):
        for expression in ("rows[z] - -x", "rows[z] - (-x)"):
            with self.subTest(expression=expression):
                self.assertEqual(warns("int f(void) { return " + expression + "; }\n"),
                                 ["subtract-negative"])
        for expression in ("x - -1", "x-- - y", "x + y", "-(-value >> shift)", 'g("x - -y")'):
            with self.subTest(expression=expression):
                self.assertEqual(warns("int f(void) { return " + expression + "; }\n"), [])

    def test_duplicate_branches_preserve_literal_differences(self):
        text = """void f(u32 flag) {
    if (flag) {
        use("yes");
    } else {
        use("yes");
    }
}
"""
        self.assertEqual(warns(text), ["duplicate-branches"])
        self.assertEqual(warns(text.replace('} else {\n        use("yes");', '} else {\n        use("no");')), [])
        self.assertEqual(warns(text.replace('} else {', '} else if (flag > 1) {')), [])

    def test_duplicate_switch_arms_require_a_default(self):
        text = """void f(int mode) {
    switch (mode) {
        case 0:
            load(3);
            break;
        default:
            load(3);
            break;
    }
}
"""
        self.assertEqual(warns(text), ["duplicate-branches"])
        self.assertEqual(warns(text.replace("default:", "case 1:")), [])
        self.assertEqual(warns(text.replace("case 0:\n            load(3);\n            break;", "case 0:")), [])
        self.assertEqual(warns(text.replace("            break;\n", "")), [])

    def test_duplicate_branches_match_the_same_field_update(self):
        # spacing and comments do not make two arms different
        source = """void f(struct Actor *p, int tick, u32 mask)
{
    if (tick) {
        p->flags |= mask;
    } else {
        p->flags /* same value */ |= mask;
    }
}
"""
        self.assertEqual(c.sites(source, kinds=("duplicate-branches",)), [c.Site(3, "duplicate-branches")])
        self.assertEqual(warns(source.replace("flags /* same value */", "effectFlags")), [])
        self.assertEqual(warns(source.replace("/* same value */ |= mask", "&= mask")), [])
        # a condition with a side effect still decides nothing between two equal arms
        self.assertEqual(warns(source.replace("if (tick)", "if (AdvanceTimer())")), ["duplicate-branches"])
        self.assertEqual(warns('Print("if (tick) { p->flags |= mask; } else { p->flags |= mask; }");'), [])

    def test_const_local_requires_a_declaration_not_a_jump_or_return(self):
        for statement in ("goto zero;", "goto one;", "return zero;", "return one;", "return *zero;"):
            with self.subTest(statement=statement):
                self.assertEqual(warns("int f(void) {\n    " + statement + "\n}\n"), [])
        # Typedef names still count, and returning a real local must not add a second report.
        self.assertEqual(warns("int f(void) {\n    FlagWord zero = 0;\n    return zero;\n}\n"),
                         ["const-local"])
        self.assertEqual(warns("int f(void) {\n    unsigned int one = 1;\n    return one;\n}\n"),
                         ["const-local"])

    def test_const_local_number_names(self):
        for decl in ("u32 zeroX = 0;", "u32 two = 2;", "int four;", "s32 minusOne = -1;", "u32 one_ = 1;"):
            with self.subTest(decl=decl):
                self.assertEqual(warns("void f(void) {\n    " + decl + "\n    g();\n}\n"), ["const-local"])
        for decl in ("u32 zeroed;", "u32 oneshot;", "u32 tenth;"):
            with self.subTest(decl=decl):
                self.assertEqual(warns("void f(void) {\n    " + decl + "\n    g();\n}\n"), [])

    def test_const_local_number_named_inline_parameter(self):
        text = ("static inline void Restore(struct A *a, void *control, u32 kind,\n                           u32 zero)\n"
                "{\n    a->done = zero;\n    a->kind = kind;\n}\n")
        site, = [s for s in c.sites(text) if s.kind == "const-local"]
        self.assertEqual(site.line, 2)
        self.assertEqual(warns(text.replace("u32 zero", "const u16 two").replace("= zero", "= two")), ["const-local"])
        # an ordinary function's parameter, a pointer, and a name that only starts with a number word
        for header in ("void Restore(struct A *a, u32 zero)", "static inline void Restore(u32 *zero)",
                       "static inline void Restore(u32 oneshot)"):
            with self.subTest(header=header):
                self.assertEqual(warns(header + "\n{\n    g();\n}\n"), [])

    def test_grouped_literal_initializers(self):
        body = """void draw(void) {
    u32 redBlue = 0x7c1f, product = 0xf83e0;
    int i = 0, limit = 8;
    int mutable = 3, value = update(&mutable);
    int nested = consume('(', pair(i, value = 7)), one = 1;
    u32 scales[] = {4, 8}, mask = 31;
    i++;
}
"""
        sites = c.warnings(c.sites(body))
        self.assertEqual([(s.line, s.kind) for s in sites],
                         [(2, "literal-local"), (3, "literal-local"), (5, "const-local"),
                          (6, "literal-local")])

    def test_shadowed_flag_writes_do_not_change_the_outer_local(self):
        body = """void tick(void) {
    u32 mask = 0x400;
    if (enabled) {
        use(mask);
        u32 index, mask;
        mask = 4;
        change(&mask);
    }
    use(mask);
}
"""
        self.assertEqual(warns(body), ["literal-local"])
        self.assertEqual(warns(body.replace("    use(mask);\n}", "    mask++;\n}")), [])
        self.assertEqual(warns(body.replace("        use(mask);", "        mask++;")), [])

    def test_member_write_does_not_modify_a_same_named_local(self):
        body = """void update(struct Actor *actor, struct Sprite sprite) {
    int state = 4;
    actor -> state = state;
    sprite.state++;
}
"""
        self.assertEqual(warns(body), ["literal-local"])

    def test_number_named_record_members_are_not_locals(self):
        body = """struct Header {
    int one;
};
void clear(void) {
    struct {
        struct { int value; } inner;
        u32 zero;
    } scratch;
    u32 zero = 0;
}
"""
        self.assertEqual(warns(body), ["const-local"])

    def test_literal_local_is_never_changed(self):
        self.assertEqual(warns("void f(u32 a) {\n    u32 mask = 0x17;\n    if (mask & a)\n        g();\n}\n"),
                         ["literal-local"])
        # a complemented literal is one too, initialized or assigned on its own line
        for body in ("    u32 mask = ~1;\n", "    u32 mask = ~0x141C0u;\n", "    u32 mask;\n    mask = ~ 8;\n"):
            with self.subTest(body=body):
                self.assertEqual(warns("void f(u32 *a) {\n" + body + "    *a &= mask;\n}\n"), ["literal-local"])
        self.assertEqual(warns("void f(u32 *a, u32 b) {\n    u32 mask = ~b;\n    *a &= mask;\n}\n"), [])
        # a counter, an accumulator, something passed by address, and a later scope's own variable
        for body in ("    int i = 0;\n    while (i < 4)\n        g(i++);\n",
                     "    u32 sum = 0;\n    sum += a;\n    g(sum);\n",
                     "    u32 out = 0;\n    h(&out);\n    g(out);\n",
                     "    s32 state = 1;\n    if (a)\n        state = 2;\n    g(state);\n"):
            with self.subTest(body=body):
                self.assertEqual(warns("void f(u32 a) {\n" + body + "}\n"), [])
        # only the block the declaration is in counts
        self.assertEqual(warns("void f(u32 a) {\n    {\n        u32 bit = 8;\n        g(bit);\n    }\n    {\n        u32 bit;\n        bit = a;\n        g(bit);\n    }\n}\n"),
                         ["literal-local"])

    def test_literal_local_holding_a_complemented_literal(self):
        # `~8` is as much a literal as `8`: the local only parks the clearing mask
        self.assertEqual(warns("void f(u32 *flags) {\n    u32 mask = ~8;\n    *flags &= mask;\n}\n"),
                         ["literal-local"])
        self.assertEqual(warns("void f(u32 *flags) {\n    u32 mask;\n    mask = ~0x20;\n    *flags &= mask;\n}\n"),
                         ["literal-local"])
        # a complement of a variable is not a literal
        self.assertEqual(warns("void f(u32 *flags, u32 a) {\n    u32 mask = ~a;\n    *flags &= mask;\n}\n"), [])

    def test_register_storage_does_not_hide_constant_locals(self):
        source = ("void f(void) {\n    register u32 zero;\n    const register u32 mask = 4;\n"
                  "    register int index = 0;\n    while (index < 4)\n        g(index++);\n"
                  "    zero = 0;\n    g(zero, mask);\n}\n")
        self.assertEqual(warns(source), ["const-local", "register-local", "literal-local", "register-local",
                                         "register-local"])

    def test_plain_register_keyword_is_a_warning_and_a_pin_is_not(self):
        self.assertEqual(warns("void f(struct A *p) {\n    register struct A *q = p;\n    g(q);\n}\n"),
                         ["register-local"])
        self.assertEqual(warns("void f(register int n) {\n    g(n);\n}\n"), ["register-local"])
        pinned = "void f(int n) {\n    register int m asm(\"r4\") = n;\n    g(m);\n}\n"
        self.assertEqual(warns(pinned), [])
        self.assertEqual([s.kind for s in c.sites(pinned, kinds=c.SCORED)], ["pin"])
        # a comment, a macro body or a library source is not counted
        self.assertEqual(warns("/* register use */\n#define R(x) register int x\nvoid f(void) {}\n"), [])
        self.assertEqual(warns("void f(void) {\n    register int n = g();\n    h(n);\n}\n", "src/lib/x.c"), [])

    def test_literal_local_with_separate_assignment(self):
        source = """void f(void)
{
    int layer;
    Prepare();
    layer = 0;
    Draw(layer, layer);
}
"""
        # reported where the literal is
        self.assertEqual(c.sites(source, kinds=("literal-local",)), [c.Site(5, "literal-local")])

    def test_separate_literal_assignment_can_change_or_be_conditional(self):
        for body in (
            "    layer = 0;\n    layer++;\n    Draw(layer);\n",
            "    layer = 0;\n    Read(&layer);\n    Draw(layer);\n",
            "    if (visible)\n        layer = 0;\n",
            "    if (visible) {\n        layer = 0;\n        Draw(layer);\n    }\n",
            "    if (visible)\n        layer = 1;\n    else\n        layer = 0;\n    Draw(layer);\n",
            "    goto draw;\n    layer = 0;\ndraw:\n    Draw(layer);\n",
        ):
            with self.subTest(body=body):
                source = "void f(int visible) {\n    int layer;\n" + body + "}\n"
                self.assertEqual(c.sites(source, kinds=("literal-local",)), [])
        # an inner local of the same name is its own local: the outer one is not reported
        source = ("void f(int visible) {\n    int layer;\n    {\n        int layer;\n        layer = 0;\n"
                  "        Draw(layer);\n    }\n    Draw(layer);\n}\n")
        self.assertEqual(c.sites(source, kinds=("literal-local",)), [c.Site(5, "literal-local")])

    def test_literal_local_catches_a_separate_assignment(self):
        text = """void f(void) {
    u32 blueMask;
    g("blueMask }");
    blueMask = 0x7C00;
    h(blueMask);
}
"""
        self.assertEqual(
            [site.line for site in c.sites(text) if site.kind == "literal-local"], [4]
        )

    def test_literal_local_ignores_mutable_or_conditional_assignments(self):
        for body in (
            "    mask = 0x7C00;\n    mask &= a;\n    g(mask);\n",
            "    mask = 0x7C00;\n    h(&mask);\n    g(mask);\n",
            "    if (a)\n        mask = 0x7C00;\n    else\n        mask = a;\n    g(mask);\n",
            "    if (a) {\n        u32 mask = a;\n        g(mask);\n    }\n    mask = a;\n    g(mask);\n",
            "    h(&mask);\n    mask = 0x7C00;\n    g(mask);\n",
        ):
            with self.subTest(body=body):
                # not a literal-local; the first body is a literal-first (tests/test_lint_gaps2.py)
                self.assertEqual([k for k in warns("void f(u32 a) {\n    u32 mask;\n" + body + "}\n")
                                  if k != "literal-first"], [])
        self.assertEqual(warns("void f(u32 a) {\n    u32 mask;\n    mask = 0x7C00;\n    mask &= a;\n    g(mask);\n}\n"),
                         ["literal-first"])

    def test_literal_assignment_expression_requires_an_unread_local(self):
        source = """u32 f(u32 sample)
{
    u32 horizontalMask;
    u32 spread = sample & (horizontalMask = 0x7f);
    return spread;
}
"""
        self.assertEqual(c.sites(source, kinds=("literal-local",)), [c.Site(4, "literal-local")])
        self.assertEqual(warns(source.replace("return spread;", "return spread + horizontalMask;")), [])
        self.assertEqual(warns(source.replace("    u32 horizontalMask;\n", "extern u32 horizontalMask;\n")), [])
        self.assertEqual(warns(source.replace("sample & (horizontalMask = 0x7f)",
                                              'Lookup("(horizontalMask = 0x7f)")')), [])

    def test_same_named_member_does_not_change_literal_local(self):
        for store in ("p->state = state;", "record. state += state;", "p-> state++;"):
            with self.subTest(store=store):
                body = "void f(void) {\n    u32 state = 12;\n    " + store + "\n"
                self.assertEqual(warns(body + "}\n"), ["literal-local"])
                self.assertEqual(warns(body + "    state++;\n}\n"), [])

    def test_volatile_view_not_hardware(self):
        self.assertEqual(warns("void f(u16 *p) {\n    u32 a = *(volatile u16 *)p;\n}\n"), ["volatile-view"])
        self.assertEqual(warns("void f(void) {\n    u32 a = *(volatile u16 *)REG_ADDR_IE;\n    u32 b = *(volatile u16 *)0x04000200;\n}\n"), [])

    def test_local_union_defined_in_a_function(self):
        self.assertEqual(warns("void f(void) {\n    union {\n        u32 mask;\n        u32 *cursor;\n    } r;\n}\n"), ["local-union"])
        self.assertEqual(warns("void f(void) {\n    union Fixed value;\n}\n"), [])

    def test_file_scope_member_union_is_not_local(self):
        source = """\
struct ActorCommand {
    union {
        s16 args[4];
        struct {
            s16 kind, value, initial, count;
        } attachment;
    } data;
};

static inline void ReadCommand(void)
{
union Local {
    u32 word;
    u16 halves[2];
} sample;
}
"""
        reports = [site for site in c.sites(source) if site.kind == "local-union"]
        self.assertEqual([site.line for site in reports], [12])

    def test_warnings_do_not_score_and_library_is_exempt(self):
        text = "void f(void) {\n    int zero = 0;\n}\n"
        self.assertEqual(kinds(text), [])
        self.assertEqual(warns(text, "src/lib/m4a/m4a.c"), [])

    def test_a_justification_silences_and_an_admission_does_not(self):
        good = "void f(void) {\n    do {\n        if (b) break; a = 0;\n    } while (0);  // concession-ok(once-loop): expansion of the SDK's DmaClear macro\n}\n"
        bad = good.replace("expansion of the SDK's DmaClear macro", "keeps the table in r4 through reload")
        self.assertEqual(warns(good), [])
        self.assertEqual(c.lint(good), [])
        self.assertTrue(any("admission" in p for p in c.lint(bad)))


class LiteralParam(unittest.TestCase):
    """literal-param needs every call, so each case is a small tree on disk."""
    HEADER = """static inline u32 WordFlags_Test(const u32 *flags, u32 mask)
{
    return *flags & mask;
}
"""

    def tree(self, files):
        import tempfile
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        for sub in ("src", "include"):
            os.makedirs(os.path.join(tmp.name, sub))
        for rel, text in files.items():
            Path(tmp.name, rel).write_text(text)
        return tmp.name

    def found(self, files):
        return {rel: [(s.line, s.kind) for s in sites] for rel, sites in c.literal_params(self.tree(files)).items()}

    def test_literal_at_every_call(self):
        root = self.tree({
            "include/word_flags.h": "#ifndef GUARD\n#define GUARD\n" + self.HEADER + "#endif\n",
            "src/a.c": '#include "word_flags.h"\nvoid f(struct P *p) {\n    if (WordFlags_Test(&p->flags, 1))\n        g();\n}\n',
            "src/b.c": '#include "word_flags.h"\nu32 h(struct P *p) {\n'
                       "    return WordFlags_Test(&p->flags, FLAG_READY | 0x10) + WordFlags_Test(&p->flags, (u32)(1 << 4));\n}\n",
        })
        site, = c.literal_params(root)["include/word_flags.h"]
        self.assertEqual(site, c.Site(3, "literal-param"))
        self.assertEqual(c.literal_param_calls(site), 3)
        self.assertEqual(site.note, "3 call sites, each with a constant for `mask`")
        self.assertEqual(c.literal_params(root).get("src/a.c"), None)
        self.assertEqual(c.warnings(c.literal_param_sites("include/word_flags.h", root=root)), [site])

    def test_named_enum_mask_still_counts_at_every_constant_call(self):
        header = self.HEADER.replace("u32 mask", "enum Access mask")
        call = "int Use(u32 *p) { return WordFlags_Test(p, CAN_READ | CAN_WRITE); }"
        self.assertEqual(self.found({"src/a.c": header + call}), {"src/a.c": [(1, "literal-param")]})
        self.assertEqual(self.found({"src/a.c": header + call.replace("CAN_READ | CAN_WRITE", "*p")}), {})

    def test_bitwise_helpers_but_not_setters(self):
        files = {"src/a.c": """static inline void Set(u32 mask, u32 *flags)
{
    *flags |= mask;
}
static inline void Clear(struct P *p, u16 bits)
{
    p->flags &= ~bits;
}
static inline s32 Scale(s32 value, u32 shift)
{
    return value >> shift;
}
static inline void Store(struct P *p, u8 state)
{
    p->state = state;
}
void f(struct P *p) {
    Set(4, &p->flags);
    Clear(p, 0x100);
    Store(p, 3);
    p->x = Scale(p->x, 8);
}
"""}
        # Store is a setter: assigning the parameter to a field is ordinary C
        self.assertEqual(self.found(files), {"src/a.c": [(1, "literal-param"), (5, "literal-param"),
                                                         (9, "literal-param")]})

    def test_a_setter_is_quiet(self):
        for body in ("entry->value = value;", "*out = value;", "entry->value = value;\n    entry->dirty = 1;",
                     "table[0] = value;"):
            with self.subTest(body=body):
                text = ("static inline void Set(struct E *entry, u32 *out, u32 *table, u32 value)\n{\n    " + body
                        + "\n}\nvoid f(struct E *e, u32 *p) {\n    Set(e, p, p, 3);\n}\n")
                self.assertEqual(self.found({"src/a.c": text}), {})
        merged = ("static inline void Add(u8 bits, struct E *entry)\n{\n    entry->flags = bits | entry->flags;\n}\n"
                  "void f(struct E *e) {\n    Add(1, e);\n}\n")
        self.assertEqual(self.found({"src/a.c": merged}), {"src/a.c": [(1, "literal-param")]})

    def test_candidate_text_stands_in_for_the_file(self):
        caller = "void f(u32 *p, u32 m) {\n    WordFlags_Test(p, m);\n}\n"
        root = self.tree({"include/word_flags.h": self.HEADER, "src/a.c": '#include "word_flags.h"\n' + caller,
                          "src/b.c": "void g(void) {\n}\n"})
        self.assertEqual(c.literal_params(root), {})
        # the candidate replaces the only call with a variable
        after = '#include "word_flags.h"\n' + caller.replace("WordFlags_Test(p, m)", "WordFlags_Test(p, 2)")
        self.assertEqual(c.literal_params(root, {"src/a.c": after}), {"include/word_flags.h": [c.Site(1, "literal-param")]})
        # a candidate with a helper of its own, which no file on disk knows about
        own = "static inline u32 Low(u32 value, u32 mask)\n{\n    return value & mask;\n}\nu32 g(u32 v) {\n    return Low(v, 15);\n}\n"
        self.assertEqual(c.literal_param_sites("src/b.c", own, root, candidate=True), [c.Site(1, "literal-param")])
        self.assertEqual(c.literal_param_sites("src/b.c", own, root), [])
        self.assertEqual(c.literal_params(root), {})

    def test_a_variable_at_one_call_is_quiet(self):
        caller = "void f(struct P *p, u32 m) {\n    WordFlags_Test(&p->flags, 1);\n    WordFlags_Test(&p->flags, %s);\n}\n"
        for argument in ("m", "p->mask", "1 << m", "Mask(2)", "kMask"):
            with self.subTest(argument=argument):
                self.assertEqual(self.found({"src/a.c": self.HEADER + caller % argument}), {})
        self.assertEqual(self.found({"src/a.c": self.HEADER + caller % "2"}), {"src/a.c": [(1, "literal-param")]})

    def test_no_calls_is_quiet(self):
        self.assertEqual(self.found({"include/word_flags.h": self.HEADER,
                                     "src/a.c": "static inline u32 WordFlags_Test(const u32 *flags, u32 mask);\n"}), {})

    def test_a_longer_body_that_calls_something_is_quiet(self):
        longer = """static inline u32 Test(struct P *p, u32 mask)
{
    u32 *flags = &p->flags;
    u32 value = Read(flags);
    return value & mask;
}
void f(struct P *p) {
    Test(p, 1);
}
"""
        self.assertEqual(self.found({"src/a.c": longer}), {})
        self.assertEqual(self.found({"src/a.c": longer.replace("    u32 value = Read(flags);\n", "").replace("value", "*flags")}),
                         {"src/a.c": [(1, "literal-param")]})

    def test_a_longer_body_that_only_moves_bits_counts(self):
        # out-parameter mask helpers: the field's address goes back to the caller beside the bits
        out = """static inline u16 ReadFlags(struct P *p, u16 mask, u16 **field)
{
    u16 *flags = &p->flags;
    u16 value = *flags & mask;
    *field = flags;
    return value;
}
static inline u8 HasFlags(struct P *p, u32 mask)
{
    u8 found = 0;
    if (p->flags & mask)
        found = 1;
    return found;
}
void f(struct P *p) {
    u16 *field;
    ReadFlags(p, 8, &field);
    HasFlags(p, 0x40);
}
"""
        self.assertEqual(self.found({"src/a.c": out}), {"src/a.c": [(1, "literal-param"), (8, "literal-param")]})

    def test_other_uses_of_the_parameter_are_quiet(self):
        for body in ("return *flags + mask;", "return flags[mask];", "return *flags == mask;",
                     "return Lookup(*flags, mask);", "return *flags & (mask - 1);", "u32 m = mask; return *flags & m;",
                     "return *flags;"):
            with self.subTest(body=body):
                text = ("static inline u32 Test(u32 *flags, u32 mask)\n{\n    " + body + "\n}\n"
                        "void f(u32 *p) {\n    Test(p, 1);\n}\n")
                self.assertEqual(self.found({"src/a.c": text}), {})

    def test_a_pointer_parameter_is_not_one(self):
        text = "static inline u32 Read(u32 *flags)\n{\n    return *flags & 1;\n}\nvoid f(void) {\n    Read(0);\n}\n"
        self.assertEqual(self.found({"src/a.c": text}), {})

    def test_calls_belong_to_the_file_own_clone(self):
        clone = "static inline u32 TestFlags(u32 *flags, u32 mask)\n{\n    return *flags & mask;\n}\n"
        files = {
            "src/a.c": clone + "void f(u32 *p) {\n    TestFlags(p, 1);\n}\n",
            "src/b.c": clone + "void g(u32 *p, u32 m) {\n    TestFlags(p, m);\n}\n",
            "include/shared.h": clone,
            "include/other.h": clone,
            "src/c.c": '#include "shared.h"\nvoid h(u32 *p) {\n    TestFlags(p, 8);\n}\n',
            "src/d.c": '#include "other.h"\nvoid i(u32 *p, u32 m) {\n    TestFlags(p, m);\n}\n',
        }
        self.assertEqual(self.found(files), {"src/a.c": [(1, "literal-param")], "include/shared.h": [(1, "literal-param")]})

    def test_comment_excuses_and_lint_checks_it(self):
        allow = "// concession-ok(literal-param): the SDK header documents this accessor by name\n"
        text = allow + self.HEADER + "void f(u32 *p) {\n    WordFlags_Test(p, 1);\n}\n"
        root = self.tree({"src/a.c": text})
        sites = c.literal_param_sites("src/a.c", text, root)
        self.assertEqual(sites, [c.Site(2, "literal-param", True)])
        self.assertEqual(c.warnings(sites), [])
        self.assertEqual(c.lint(text, "src/a.c", tree=sites), [])
        self.assertEqual(c.lint(text, "src/a.c"), [])  # without the tree pass there is nothing to check against
        stale, = c.lint(text, "src/a.c", tree=[])
        self.assertIn("has no literal-param", stale)


class Compiler(unittest.TestCase):
    """dead-code and proved-zero, from scope's instrumented compiler (skipped when it isn't built)."""

    def kinds_of(self, body):
        import deadcode
        if not deadcode.available():
            self.skipTest("scope's compiler is not built")
        os.makedirs(deadcode.CACHE, exist_ok=True)
        path = os.path.join(deadcode.CACHE, f"_test_{os.getpid()}.c")
        with open(path, "w") as f:
            f.write("typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef int s32;\n"
                    "void g(u32); extern u8 gByte; extern u16 gHalf; extern u32 gWord; extern const u16 gTable[];\n" + body)
        try:
            return sorted({s[0] for s in deadcode.compile_unit(os.path.relpath(path, deadcode.ROOT))})
        finally:
            os.remove(path)

    def test_unreachable_arm_on_a_narrow_value(self):
        self.assertEqual(self.kinds_of("void f(void) {\n    u32 raw = gHalf;\n    if ((s32)raw < 0) {\n        g(raw);\n        return;\n    }\n    g(1);\n}\n"), ["dead-code"])

    def test_explicit_narrow_guard_recovers_a_dead_register_assignment(self):
        path = "src/sample.c"
        body = ("void f(void *resource) {\n"
                "    u32 raw = (u8)(u32)resource;\n"
                "    if ((s32)raw < 0)\n"
                "        resource = 0;\n"
                "}\n")
        compiler_reports = ([], [("dead-code", path, 4, "f", "store")])
        for reports in compiler_reports:
            with self.subTest(reports=reports), patch("deadcode.available", return_value=True), \
                    patch("deadcode.unit", return_value=reports):
                self.assertEqual(c.compiler_sites(path, body), [c.Site(4, "dead-code")])

    def test_narrow_guard_requires_the_value_to_stay_bounded(self):
        path = "src/sample.c"
        for setup in ("    u32 raw = (s8)value;",
                      "    u32 raw = (u8)value + delta;",
                      "    u32 raw = (u8)value;\n    raw = delta;"):
            with self.subTest(setup=setup), patch("deadcode.available", return_value=True), \
                    patch("deadcode.unit", return_value=[]):
                body = f"void f(void) {{\n{setup}\n    if ((s32)raw < 0)\n        value = 0;\n}}\n"
                self.assertEqual(c.compiler_sites(path, body), [])

    def test_respelling_the_guard_does_not_hide_it(self):
        self.assertEqual(self.kinds_of("void f(void) {\n    u32 raw = gByte;\n    if (raw & 0x100) {\n        gWord = raw;\n    }\n    g(1);\n}\n"), ["dead-code", "proved-zero"])

    def test_live_code_and_syntactic_dead_code_are_quiet(self):
        self.assertEqual(self.kinds_of("void f(void) {\n    u32 raw = gHalf;\n    if (raw > 300) {\n        g(raw);\n    }\n    if (0) {\n        g(2);\n    }\n}\n"), [])

    def test_proved_zero(self):
        self.assertEqual(self.kinds_of("void f(u32 i) {\n    const u16 *t = (const u16 *)((u32)gTable + ((u16)i >> 16));\n    g(t[i & 3]);\n}\n"), ["proved-zero"])
        self.assertEqual(self.kinds_of("void f(u32 i) {\n    g((i & 0xFF00) >> 8);\n}\n"), [])

    def test_rejected_narrow_load_combinations_are_not_zero_proofs(self):
        # Serial, EEPROM and RTC bit reads from three real source units.
        # combine tries, then rejects, a narrowing with a zero intermediate;
        # none of these C expressions is identically zero.
        bodies = (
            "void f(void) {\n    if (*(volatile u16 *)0x04000128 & 0x40) g(1);\n}\n",
            "void f(void) {\n    if (*(volatile u16 *)0x0D000000 & 1) g(1);\n}\n",
            "void f(void) {\n    u8 bit = (u16)(*(volatile u16 *)0x080000C4 & 2) >> 1;\n    g(bit);\n}\n",
        )
        for body in bodies:
            with self.subTest(body=body):
                self.assertEqual(self.kinds_of(body), [])

    def test_signed_division_sign_correction_is_not_a_zero_proof(self):
        # (sample >> 3) % 2 on a halfword read as s32: expand_divmod's shifts by 31 are always
        # zero, the remainder is not. A shift the C wrote that is zero still reports.
        head = "extern u16 gHalf;\nstatic inline s32 sample(void) { return gHalf; }\n"
        self.assertEqual(self.kinds_of(head + "void f(void) {\n    g((sample() >> 3) % 2);\n}\n"), [])
        self.assertEqual(self.kinds_of(head + "void f(void) {\n    g((sample() >> 16) % 2);\n}\n"), ["proved-zero"])

    def test_real_zero_proofs_survive_volatile_reads(self):
        for expression in ("(*(volatile u16 *)0x04000128 & 31) >> 5",
                           "*(volatile u16 *)0x04000128 >> 16"):
            with self.subTest(expression=expression):
                self.assertEqual(self.kinds_of("void f(void) {\n    g(" + expression + ");\n}\n"),
                                 ["proved-zero"])


if __name__ == "__main__":
    unittest.main()

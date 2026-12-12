"""One function's RTL dump for one compiler pass, and where two drafts' dumps first diverge.

scope.py FILE.c FUNC dump --list         the passes, in compiler order, with what each one decides
scope.py FILE.c FUNC dump PASS [--short] [--grep RE]   the function's RTL after PASS (--short: one line
                                         per insn, label and loop note, with the C line)
scope.py FILE.c FUNC dump --diff B.c     (or dump --diff A.c B.c) the first pass whose output differs
                                         between the two drafts, and the insns that differ there

Pure text functions; scope.py compiles and calls them. The comparison renumbers pseudos, labels and
insn uids in order of first appearance, so two drafts that expand to the same RTL compare equal even
when an unrelated earlier change shifted every number.
"""
import difflib
import re

# pass -> (agbcc -d letter, what the pass decides that matching work asks about)
PASS_INFO = {
    "rtl": ("r", "expansion: C to RTL, one pseudo per variable and temporary"),
    "jump": ("j", "jump optimization: branch threading and dead code before cse"),
    "cse": ("s", "cse: common subexpressions, constant folding, canonical registers"),
    "addressof": ("F", "addressof: locals whose address is taken go to the stack"),
    "gcse": ("G", "gcse: global cse and PRE (partial redundancy) insertions"),
    "loop": ("L", "loop: invariant hoisting, strength reduction, loop reversal (both loop passes)"),
    "cse2": ("t", "cse2: cse again after loop, following jumps (extended basic blocks)"),
    "flow": ("f", "flow: life analysis, REG_DEAD notes, refs and live lengths, dead stores"),
    "combine": ("c", "combine: insns merged into one; regmove reads this output"),
    "regmove": ("N", "regmove: two-address ties (an output takes its dying input's register)"),
    "sched": ("S", "ARM scheduling before register allocation"),
    "sched2": ("R", "ARM scheduling after reload"),
    "lreg": ("l", "local-alloc: registers for values living in one block, quantity ties"),
    "greg": ("g", "global-alloc and reload: registers by priority, spills, reload choices"),
    "jump2": ("J", "jump2: cross-jumping and branch cleanup after reload"),
    "mach": ("M", "machine-dependent reorg: late splits, final shape"),
}

_ITEM = re.compile(r"^\((insn|jump_insn|call_insn|code_label|barrier|note)(?:/\w)* (\d+) .*?(?=^\(|\Z)",
                   re.S | re.M)
_KEEP_NOTES = ("NOTE_INSN_LOOP_BEG", "NOTE_INSN_LOOP_END", "NOTE_INSN_LOOP_CONT", "NOTE_INSN_LOOP_VTOP")


def function_section(text, func):
    """FUNC's part of a dump that may hold several functions (from its ';; Function' header to the next),
    or None."""
    m = re.search(r"^;; Function " + re.escape(func) + r"\s*$", text, re.M)
    if not m:
        return None
    nxt = re.search(r"^;; Function ", text[m.end():], re.M)
    return text[m.start():m.end() + nxt.start() if nxt else None]


def items(section):
    """[(kind, uid, text, line)]: insns, labels and loop notes of one dump section, in order, with the C
    line of the last line-number note before each (0 when none)."""
    out, line = [], 0
    for m in _ITEM.finditer(section):
        kind, uid, body = m.group(1), int(m.group(2)), m.group(0)
        if kind == "note":
            ln = re.match(r'\(note(?:/\w)* \d+ \d+ \d+ \("[^"]*"\) (\d+)\)', body)
            if ln:
                line = int(ln.group(1))
                continue
            note = next((n for n in _KEEP_NOTES if n in body), None)
            if note:
                out.append(("note", uid, note, line))
            continue
        if kind == "barrier":
            continue
        if kind == "code_label":
            out.append(("label", uid, f"L{uid}", line))
            continue
        out.append((kind, uid, pattern(body), line))
    return out


def pattern(body):
    """An insn's pattern on one line, with its REG_DEAD/REG_UNUSED/REG_EQUAL/REG_EQUIV notes kept short
    (regmove and allocation decisions read them)."""
    head = re.match(r"\((?:insn|jump_insn|call_insn)(?:/\w)* \d+ \d+ \d+ ", body)
    rest = body[head.end():] if head else body
    depth, i = 0, 0
    for i, ch in enumerate(rest):  # the pattern is the first balanced s-expression
        depth += (ch == "(") - (ch == ")")
        if depth == 0 and ch == ")":
            break
    pat = re.sub(r"\s+", " ", rest[:i + 1]).strip()
    notes = re.findall(r"\(expr_list:(REG_\w+) (\([^()]*(?:\([^()]*\))*[^()]*\)|\S+)", rest[i + 1:])
    keep = [k + " " + re.sub(r"\s+", " ", v) for k, v in notes
            if k in ("REG_DEAD", "REG_UNUSED", "REG_EQUAL", "REG_EQUIV")]
    return pat + ("  ; " + ", ".join(keep) if keep else "")


def canonical(stream, first_pseudo=16):
    """STREAM's texts with pseudo numbers (>= first_pseudo), label uids and insn uids renumbered in order of first
    appearance: [(kind, text)]."""
    regs, labels = {}, {}

    def reg(m):
        n = int(m.group(2))
        if n < first_pseudo:
            return m.group(0)
        return f"{m.group(1)}p{regs.setdefault(n, len(regs))})"

    def lab(n):
        return labels.setdefault(n, len(labels))

    out = []
    for kind, uid, text, _ in stream:
        if kind == "label":
            out.append((kind, f"L{lab(uid)}"))
            continue
        t = re.sub(r"(\(reg(?:/\w)*:\w+ )(\d+)\)", reg, text)
        t = re.sub(r"\(label_ref (\d+)\)", lambda m: f"(label_ref L{lab(int(m.group(1)))})", t)
        t = re.sub(r"\(code_label (\d+)[^)]*\)", lambda m: f"L{lab(int(m.group(1)))}", t)
        out.append((kind, t))
    return out


def first_divergence(a, b, passes, *, first_pseudo=16):
    """A and B: {pass: dump section text}. The first pass in PASSES whose canonical streams differ, with
    the opcodes of the difference: (pass, stream_a, stream_b, opcodes), or None when all are equal."""
    for p in passes:
        if p not in a or p not in b:
            continue
        sa, sb = items(a[p]), items(b[p])
        ca, cb = canonical(sa, first_pseudo), canonical(sb, first_pseudo)
        if ca != cb:
            ops = [o for o in difflib.SequenceMatcher(None, ca, cb, autojunk=False).get_opcodes() if o[0] != "equal"]
            return p, sa, sb, ops
    return None


def describe(stream, line_of=None):
    """One printable line per item: uid, C line, text."""
    out = []
    for kind, uid, text, line in stream:
        ln = line_of(uid) if line_of else line
        out.append(f"{uid:>6} {('line ' + str(ln)) if ln else '':>10}  {text}")
    return out


def divergence_report(found, name_a, name_b, all_diffs=None, limit=40):
    """Printable lines for first_divergence's result."""
    if found is None:
        return [f"{name_a} and {name_b}: the same RTL after every pass (up to pseudo, label and uid numbering)"]
    p, sa, sb, ops = found
    lines = [f"first pass that differs: {p} ({PASS_INFO.get(p, ('', ''))[1]})"]
    if all_diffs:
        lines.append("  differing insns per pass: " + ", ".join(f"{q} {n}" for q, n in all_diffs))
    shown = 0
    for tag, i1, i2, j1, j2 in ops:
        if shown >= limit:
            lines.append(f"  ... ({len(ops)} differing runs in all)")
            break
        lines.append(f"  -- {tag}: {name_a} items {i1}-{i2 - 1}, {name_b} items {j1}-{j2 - 1}")
        for row in describe(sa[i1:i2]):
            lines.append(f"  - {row}")
        for row in describe(sb[j1:j2]):
            lines.append(f"  + {row}")
        shown += 1
    return lines


def diff_counts(a, b, passes, *, first_pseudo=16):
    """[(pass, number of differing items)] for every pass both have."""
    out = []
    for p in passes:
        if p in a and p in b:
            ca, cb = canonical(items(a[p]), first_pseudo), canonical(items(b[p]), first_pseudo)
            n = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in
                    difflib.SequenceMatcher(None, ca, cb, autojunk=False).get_opcodes() if t != "equal")
            out.append((p, n))
    return out

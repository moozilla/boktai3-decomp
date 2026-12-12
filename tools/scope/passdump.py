"""One function's RTL dump for one compiler pass, and where two drafts' dumps first diverge.

scope.py FILE.c FUNC dump --list         the passes, in compiler order, with what each one decides
scope.py FILE.c FUNC dump PASS [--short] [--grep RE]   the function's RTL after PASS (--short: one line
                                         per insn, label and loop note, with the C line)
scope.py FILE.c FUNC dump --diff [A.c] B.c [PASS]   show the first differing pass or just PASS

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


_DELIM = re.compile(r'"(?:[^"\\]|\\.)*"|[()]')
_NOTE = re.compile(r"\(expr_list:(REG_(?:DEAD|UNUSED|EQUAL|EQUIV))\s+")


def operand_end(text, start):
    """Exclusive end of one RTL operand. Quoted symbols can contain parentheses."""
    if text[start:start + 1] != "(":
        word = re.match(r"[^\s)]+", text[start:])
        return start + word.end() if word else start
    depth = 0
    for m in _DELIM.finditer(text, start):
        if m[0] == "(":
            depth += 1
        elif m[0] == ")":
            depth -= 1
            if depth == 0:
                return m.end()
    return len(text)


def pattern(body):
    """One pattern with complete lifetime and equivalence notes.

    Nested plus/symbol and memory expressions in REG_EQUAL distinguish
    otherwise identical insns, even when they have the same outer mode.
    """
    head = re.match(r"\((?:insn|jump_insn|call_insn)(?:/\w)* \d+ \d+ \d+\s+", body)
    start = head.end() if head else 0
    end = operand_end(body, start)
    pat = " ".join(body[start:end].split())
    keep = []
    for m in _NOTE.finditer(body, end):
        value = body[m.end():operand_end(body, m.end())]
        keep.append(m[1] + " " + " ".join(value.split()))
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
        t = re.sub(r"\((label_ref(?:/\w)*(?::\w+)?) (\d+)\)", lambda m: f"({m[1]} L{lab(int(m[2]))})", t)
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


def divergence_report(found, name_a, name_b, all_diffs=None, limit=40, *, selected=None):
    """Printable lines for first_divergence's result."""
    if found is None:
        where = selected or "every pass"
        return [f"{name_a} and {name_b}: the same RTL after {where} (up to pseudo, label and uid numbering)"]
    p, sa, sb, ops = found
    heading = "selected pass" if selected else "first pass that differs"
    lines = [f"{heading}: {p} ({PASS_INFO.get(p, ('', ''))[1]})"]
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

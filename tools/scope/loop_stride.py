"""Recover missing indexed stores from a missed loop strength reduction.

Several equal multiply constants can merge before loop.c decides whether to
move them. Find the minimum number of additional one-use copies needed, then
ask which stores through the existing element pointer could supply them.
Do not print an edit unless a second compile proves the entire chain.
"""
from collections import Counter
from pathlib import Path
import re
from tempfile import TemporaryDirectory

if __package__:
    from .field_address import exact_edit
else:
    from field_address import exact_edit


_ADD = re.compile(r"adds (r[0-7]), (?:\1, )?#(0x[\da-f]+|\d+)")
_MOV = re.compile(r"movs (r[0-7]), #(0x[\da-f]+|\d+)")
_ALIAS = re.compile(r"(?:struct |union )?\w+ \*(\w+)\s*=\s*&((\w+)->\w+(?:\.\w+)*\[(\w+)\]);")
_REG = r"\(reg(?:/\w)*:SI (\d+)\)"
_CONST = re.compile(r"\(set " + _REG + r" \(const_int (\d+)\)\)")
_MULT = re.compile(r"\(set " + _REG + r" \(mult:SI " + _REG + " " + _REG + r"\)\)")
_STEP = re.compile(r"\(set " + _REG + r" \(plus:SI \(reg(?:/\w)*:SI \1\) \(const_int (\d+)\)\)\)")


def target_step(rows):
    """Several ROM recurrences and extra draft multiplies with one likely stride."""
    def counts(side):
        code = [row.get(side) or "" for row in rows]
        return (sum(op.startswith("muls ") for op in code),
                Counter(int(m[2], 0) for op in code if (m := _ADD.fullmatch(op))))
    rm, ra = counts("rom")
    dm, da = counts("draft")
    code = [row["draft"] for row in rows if row.get("draft")]
    used = {int(m[2], 0) for insn in code if (m := _MOV.fullmatch(insn))}
    extra = [k for k, n in (ra - da).items() if n >= 2 and k > 1 and k in used]
    if dm > rm and len(extra) == 1:
        return extra[0]


def movement(trace, func, uid):
    """First loop pass only. Require one profitability test, no prior moves
    or other causes, and equal invariants costing one instruction each."""
    active, copies, tests = False, [], []
    for line in trace.splitlines():
        if line.startswith("loopopt fn="):
            if active:
                break
            active = line == f"loopopt fn={func}"
        if not active or not line.startswith((f"match fn={func} ", f"move fn={func} ")):
            continue
        fields = {k: int(v) for k, v in re.findall(r"(\w+)=(-?\d+)\b", line)}
        if fields.get("into") == uid:
            if fields.get("savings") != 1 or fields.get("lifetime") != 1 or "insn" not in fields:
                return
            copies.append(fields["insn"])
        if line.startswith("move ") and fields.get("insn") == uid:
            tests.append(fields)
    if len(tests) != 1 or len(set(copies + [uid])) != len(copies) + 1:
        return
    test = tests[0]
    if any(test.get(k) != 0 for k in ("moved_once", "already_moved", "forces", "match")):
        return
    if any(test.get(k, 0) <= 0 for k in ("threshold", "insn_count", "loop", "regno")):
        return
    n = len(copies) + 1
    if test.get("savings") == test.get("lifetime") == n:
        return dict(uid=uid, loop=test["loop"], reg=test["regno"], threshold=test["threshold"],
                    count=test["insn_count"], units=n, copies=copies)


def multipliers(cse, loc, src, stride):
    """Locate the actual constant and multiply pair on the same source line."""
    pairs = {}
    for (uid, _, value), (other, _, use) in zip(cse, cse[1:]):
        m = _CONST.fullmatch(value)
        if not m or int(m[2]) != stride or loc.get(uid, (None,))[0] != src:
            continue
        mul = _MULT.fullmatch(use)
        if mul and m[1] in (mul[2], mul[3]) and loc.get(uid) == loc.get(other):
            pairs[uid] = loc[uid][1], int(m[1]), int(mul[2] if m[1] == mul[3] else mul[3])
    return pairs


def evidence(scope, src, func, wd, source, stride):
    """Check that all merged UIDs carry this same stride and index. Restrict
    the source proof to one alias and one actual loop decision in this pass."""
    loc = scope.uid_locations(wd)
    pairs = multipliers(scope.insn_list(wd, "cse"), loc, src, stride)
    aliases = [uid for uid, (line, _, _) in pairs.items()
               if 1 <= line <= len(source) and _ALIAS.fullmatch(source[line - 1].strip())]
    if len(aliases) != 1:
        return
    uid = aliases[0]
    decl, reg, index = pairs[uid]
    trace = (Path(wd) / "stderr.txt").read_text()
    move = movement(trace, scope.dump_func(wd, func), uid)
    if not move or move["reg"] != reg:
        return
    if any(u not in pairs or pairs[u][2] != index for u in move["copies"]):
        return
    lines = sorted(pairs[u][0] for u in move["copies"])
    dump = (Path(wd) / "u.i.loop").read_text()
    state = re.search(rf"^Insn {uid}: regno {reg} .*? (not desirable|moved to \d+)", dump, re.M)
    if not state:
        return
    moved = state[1].startswith("moved")
    if moved != (move["threshold"] * move["units"] ** 2 >= move["count"]):
        return
    roots = [int(m[1]) for _, _, text in scope.insn_list(wd, "lreg")
             if (m := _STEP.fullmatch(text)) and int(m[2]) == stride]
    return dict(move, moved=moved, decl=decl, lines=lines, roots=roots)


def proposal(source, before):
    """Identify a single set of scalar member stores on the existing index.
    Predict the minimum from the original loop size. The test on the edited
    source will have a different instruction count and must pass on its own."""
    if before["moved"] or before["roots"] or not before["lines"]:
        return
    decl = before["decl"]
    alias = _ALIAS.fullmatch(source[decl - 1].strip())
    if not alias:
        return
    pointer, expr, base, index = alias.groups()
    assign = re.compile(re.escape(pointer) + r"->(\w+)\s*=(?!=).+;")
    names = r"\b(?:" + "|".join((pointer, base, index)) + r")\b"
    changes = re.compile(names +
                         r"\s*(?:(?:[+\-*/%&|^]|<<|>>)?=(?!=)|\+\+|--)|(?:\+\+|--|&)\s*" + names + r"(?!\s*->)")
    depth, edits, covered = 0, [], []
    for line, text in enumerate(source[decl:], decl + 1):
        depth += text.count("{") - text.count("}")
        if depth < 0:
            break
        if changes.search(text) or text.lstrip().startswith("#"):
            return
        if line in before["lines"] and expr + "." in text:
            covered.append(line)
        if member := assign.fullmatch(text.strip()):
            edits.append((line, pointer + "->" + member[1], expr + "." + member[1]))
    if depth >= 0 or not edits or covered != before["lines"]:
        return
    total = before["units"] + len(edits)
    t = before["threshold"]
    if t * (total - 1) ** 2 < before["count"] <= t * total ** 2:
        return edits


def verify(scope, src, func, wd, body, plan):
    before, edits = plan["before"], plan["edits"]
    with TemporaryDirectory(dir=wd) as directory:
        checked = exact_edit(scope, src, func, directory, edits, body)
        if not checked:
            return
        trial, pre, target = checked
        _, rc, err = scope._diagnostic_product(trial, func, {"AGBCC_LOOP_TRACE": "1"}, directory, pre,
                                               scope.source_group(trial, func), reusable=False)
        if rc or "error" in err:
            return
        after = evidence(scope, trial, func, directory, body.splitlines(), plan["stride"])
        expected = sorted(before["lines"] + [line for line, _, _ in edits])
        if (not after or not after["moved"] or not after["roots"] or after["lines"] != expected
                or after["decl"] != before["decl"]):
            return
        loc = scope.uid_locations(directory)
        replaced = {}
        for rec in scope.pre_records(directory, scope.dump_func(directory, func)):
            pair = scope.pre_plus_const(rec["rtl"])
            file, line = loc.get(rec["redundant"], (None, None))
            if pair and file == trial and line in expected:
                replaced[line] = dict(offset=pair[1], expr=rec["expr"], uid=rec["redundant"])
        knob = f"{before['uid']}:{before['loop']}"
        replay = scope.fast_score(src, func, {"AGBCC_MOVE": knob}, plain=False)
        return dict(after=after, pre=replaced, size=len(target), knob=knob,
                    move_only=replay and replay[1], verdict=f"exact ({len(target)} bytes)")


def diagnose(scope, src, func, wd, rows):
    stride = target_step(rows)
    if not stride:
        return
    body = (Path(scope.ROOT) / src).read_text()
    source = body.splitlines()
    before = evidence(scope, src, func, wd, source, stride)
    if not before or not (edits := proposal(source, before)):
        return
    plan = dict(kind="stride", stride=stride, before=before, edits=edits)
    try:
        result = verify(scope, src, func, wd, body, plan)
    except (SystemExit, OSError):
        return
    if result:
        return dict(plan, result=result)


def display(plan):
    b, result, step = plan["before"], plan["result"], plan["stride"]
    a = result["after"]

    def test(m):
        return f"{m['threshold']} x {m['units']} x {m['units']} {'>=' if m['moved'] else '<'} {m['count']}"

    print(f"  Missing {step}-byte steps. At line {b['decl']} the index multiplier"
          f" (UID {b['uid']}) stays in loop {b['loop']} on pass 1.")
    print(f"    {test(b)} including equal constants from lines " + ", ".join(map(str, b["lines"])))
    print(f"    At that loop size the threshold needs {len(plan['edits'])} more one-use copies.")
    for line, old, new in plan["edits"]:
        print(f"    Line {line}  change {old} to {new}")
    print(f"    After this edit, loop.c moves the multiplier ({test(a)})."
          f" {len(a['roots'])} self-adds of {step} now reach local allocation.")
    offsets = sorted({r["offset"] for n, r in result["pre"].items()
                      if any(line == n for line, _, _ in plan["edits"])})
    if offsets:
        print("    PRE shares address calculations at the edited stores"
              " for offsets " + ", ".join(map(str, offsets)) + ".")
    if result["move_only"]:
        print(f"    AGBCC_MOVE={result['knob']} alone gives {result['move_only']}.")
    print(f"    The edited C matches all {result['size']} bytes with and without -g.")

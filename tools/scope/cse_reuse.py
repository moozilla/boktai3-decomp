"""Recover a missing computation on a taken edge from the surviving user's RTL.

The ROM repeats an earlier Thumb operation just before a surviving user.
In jump's output the user consumes a fresh definition. CSE1 replaces its
operand by the earlier result and deletes the fresh definition. Test only
a unique traversed edge spanning the two definitions, then check whether
either CSE pass in isolation also suffices.
"""
from collections import defaultdict
from pathlib import Path
import re


REG = re.compile(r"\(reg(?:/\w)*:\w+ (\d+)\)")


def traversed(trace):
    """Jumps actually taken on extended paths, not just eligible to follow."""
    targets = {(int(p), int(j)): int(t) for p, j, t in re.findall(
        r"^follow k=\d+ pass=([12]) jump=(\d+) label=(\d+)", trace, re.M)}
    edges = defaultdict(set)
    for p, path in re.findall(r"^path pass=([12]) [^\n]*branches=\d+:(.*)$", trace, re.M):
        for j in re.findall(r"\b(\d+)T\b", path):
            key = int(p), int(j)
            if key in targets:
                edges[key[1], targets[key]].add(key[0])
    return edges


def definitions(insns):
    defs = defaultdict(list)
    for uid, rtl in insns.items():
        if rtl.startswith("(set ") and (m := REG.match(rtl, 5)):
            defs[int(m[1])].append(uid)
    return defs


def candidates(rows, before, after, order, edges, shape):
    """Find sole-operand substitutions backed by an earlier physical instruction."""
    old_defs, new_defs = definitions(before), definitions(after)
    missing, emitted = set(), {}
    for row in rows:
        if row["tag"] == "-":
            missing.add(shape(row["rom"]))
            continue
        uid = row.get("uid")
        if uid and row.get("draft"):
            emitted[uid] = shape(row["draft"])
        demand, missing = missing, set()
        if not demand or uid not in before or uid not in after:
            continue
        a, b = before[uid], after[uid]
        if REG.sub("R", a) != REG.sub("R", b):
            continue
        changes = [(int(x), int(y)) for x, y in zip(REG.findall(a), REG.findall(b)) if x != y]
        if len(changes) != 1:
            continue
        old, new = changes[0]
        if len(old_defs[old]) != 1 or len(new_defs[new]) != 1:
            continue
        lost, kept = old_defs[old][0], new_defs[new][0]
        if lost in after or kept not in order or emitted.get(kept) not in demand:
            continue
        for (jump, label), passes in edges.items():
            if (1 in passes and jump in order and label in order
                    and order[kept] < order[jump] < order[label] < order[lost] < order[uid]):
                yield dict(jump=jump, label=label, kept=kept, lost=lost,
                           old=old, new=new, use=uid, passes=sorted(passes))


def verify(scope, src, func, candidate):
    """Jump UIDs belong to the -g trace. The caller already rejected -g-sensitive baselines."""
    def compile_edge(setting):
        result = scope.fast_compile(src, func, {"CSE_NOFOLLOW_JUMP": setting}, plain=False)
        if result:
            data, addr, _ = result
            size = scope.inventory()[2][scope.rom_name(src, func)]
            target = scope.rom_bytes()[scope.off(addr):scope.off(addr) + size]
            return abs(len(data) - size) + sum(x != y for x, y in zip(data, target)), size

    setting = str(candidate["jump"])
    result = compile_edge(setting)
    if not result or result[0]:
        return
    singles = {}
    if candidate["passes"] == [1, 2]:
        for n in candidate["passes"]:
            if not (single := compile_edge(f"{setting}:{n}")):
                return
            singles[n] = single[0]
    return dict(knob="CSE_NOFOLLOW_JUMP=" + setting, size=result[1], mismatch=0, single_pass=singles)


def diagnose(scope, src, func, wd, rows):
    if not any(row["tag"] == "-" for row in rows):
        return
    trace = scope.function_trace((Path(wd) / "stderr.txt").read_text(), scope.dump_func(wd, func))
    edges = traversed(trace)
    path = Path(wd) / "u.i.jump"
    if not edges or not path.is_file():
        return
    order = {int(m[1]): m.start() for m in re.finditer(
        r"^\((?:code_label|insn|jump_insn|call_insn)(?:/\w)* (\d+) ", path.read_text(), re.M)}
    before, after = ({u: rtl for u, _, rtl in scope.insn_list(wd, p)} for p in ("jump", "cse"))
    plans = {c["jump"]: c for c in candidates(rows, before, after, order, edges, scope._shape)}
    if len(plans) != 1:
        return
    plan = next(iter(plans.values()))
    if result := verify(scope, src, func, plan):
        source = [scope.source_statement(wd, src, plan[k]) for k in ("jump", "use")]
        return dict(kind="reuse", **plan, source=source, result=result)


def display(plan):
    r = plan["result"]
    print(f"  CSE1 deletes UID {plan['lost']}. UID {plan['use']} changes p{plan['old']}"
          f" to p{plan['new']} from UID {plan['kept']}.")
    for line, statement in plan["source"]:
        print(f"    {line}  {statement}")
    print(f"    Jump {plan['jump']} to label {plan['label']} carries the earlier value."
          f" {r['knob']} is exact for {r['size']} bytes in the -g diagnostic.")
    if singles := r["single_pass"]:
        print(f"    Blocking only CSE1 leaves {singles[1]} differing bytes. Only CSE2 leaves {singles[2]}.")
    print("    Check where the C separates the paths, including early exits before the repeated operation.")

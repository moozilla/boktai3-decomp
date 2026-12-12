"""Find the allocator effect of a call that used to end a basic block.

find_basic_blocks inserts USE (const_int 0) after an ordinary call that
would otherwise finish the block. An inlined conditional may disappear in
CSE, leaving this non-emitting instruction in the middle of a local span.
"""
from collections import Counter
from pathlib import Path
import re


_CALL = re.compile(r'\(call \(mem:SI \(symbol_ref:SI \("([A-Za-z_]\w*)"\)\)')
_USE = "(use (const_int 0))"
_NODE = re.compile(r"^\((insn|call_insn|jump_insn|code_label|barrier)(?:/\w)* (\d+) .*?(?=^\(|\Z)", re.S | re.M)


def unique_calls(rtl):
    calls = [(m[1], uid) for uid, op in rtl.items() if (m := _CALL.search(op))]
    counts = Counter(name for name, _ in calls)
    return {name: uid for name, uid in calls if counts[name] == 1}


def skipped_calls(jump, cse):
    """Locate short forward branches over a single call and its trailing USE.

    Check adjacent *labels* in jump, not just instruction order. The branch
    and label must both disappear by CSE1 and the call and use must survive.
    """
    nodes = [(m[1], int(m[2]), m[0]) for m in _NODE.finditer(jump)]
    after = {int(m[2]): m[0] for m in _NODE.finditer(cse)}
    adjacent = set(zip(after, list(after)[1:]))
    branch = None
    for i, (kind, uid, text) in enumerate(nodes):
        if kind == "insn":
            continue
        if kind == "call_insn" and branch and i + 2 < len(nodes):
            op, use, value = nodes[i + 1]
            next_op, label, _ = nodes[i + 2]
            if (op == "insn" and _USE in value and next_op == "code_label"
                    and label == branch[1] and label not in after and branch[0] not in after
                    and (uid, use) in adjacent and _USE in after[use]):
                yield uid, dict(jump=branch[0], use=use, label=label)
        branch = None
        if kind == "jump_insn" and "(if_then_else " in text:
            target = re.search(r"\(label_ref (\d+)\)\s*\(pc\)\)", text)
            if target:
                branch = uid, int(target[1])


def guarded(scope, snapshot):
    """Capture source evidence while this snapshot's own dumps are active."""
    wd = Path(snapshot.wd)
    calls = unique_calls(snapshot.rtl)
    if not calls or not any(op.startswith(_USE) for op in snapshot.rtl.values()):
        return {}
    paths = [wd / ("u.i." + stage) for stage in ("jump", "cse")]
    if not all(p.is_file() for p in paths):
        return {}
    edges = dict(skipped_calls(*(p.read_text() for p in paths)))
    found = {}
    adjacent = set(zip(snapshot.rtl, list(snapshot.rtl)[1:]))
    for name, uid in calls.items():
        edge = edges.get(uid)
        if edge and (uid, edge["use"]) in adjacent and snapshot.rtl[edge["use"]].startswith(_USE):
            loc, statement = scope.source_statement(snapshot.wd, snapshot.source, edge["jump"])
            found[name] = dict(edge, call=uid, location=loc, statement=statement)
    return found


def predictions(draft, a, b, priority):
    """Only change one local range and require a strict, measured crossing."""
    if (draft.info["shape"] or a.block is None or a.block != b.block
            or set(draft.seen[a.pseudo]) != {b.hard} or set(draft.seen[b.pseudo]) != {a.hard}
            or a.priority >= b.priority):
        return
    if priority(b.refs, b.live + 2) >= a.priority and (
            a.live <= 2 or priority(a.refs, a.live - 2) <= b.priority):
        return
    calls = unique_calls(draft.rtl)
    slots = draft.points[a.block]
    for callee, uid in calls.items():
        start = next((k for k, u in slots.items() if u == uid), None)
        if start is None or start + 2 not in slots:
            continue
        after = slots[start + 2]
        if draft.rtl.get(after, "").startswith(_USE):
            sign, longer, shorter, where = "-", 0, 2, start + 2
        else:
            sign, longer, shorter, where = "+", 2, 0, start + 1
        in_a = a.start < where < a.start + a.live
        in_b = b.start < where < b.start + b.live
        if in_a != bool(shorter) or in_b != bool(longer):
            continue
        left, right = a.live - shorter, b.live + longer
        if left > 0 and priority(a.refs, left) > priority(b.refs, right):
            yield callee, uid, sign, left, right


def confirm(lines, setting, records, prediction):
    """Check that the marker, weighted counters, spans and hard swap all agree."""
    if lines.count(f"CU {setting}") != 1:
        return False
    for p, refs, live, hard in prediction:
        rec = records.get(p)
        if not rec or rec[0] != "L" or (rec[5], rec[4] - rec[3], rec[6]) != (refs, live, hard):
            return False
    return True


def diagnose(scope, draft, func, name, a, b, replay, priority, reference, guards, links):
    for callee, uid, sign, left, right in predictions(draft, a, b, priority):
        expected = [(a.pseudo, a.refs, left, b.hard), (b.pseudo, b.refs, right, a.hard)]
        setting = f"{sign}{name}:{callee}"
        result = replay(scope, draft.source, func, draft.wd, "AGBCC_CALL_USE", setting, boundary=expected)
        loc, statement = scope.source_statement(draft.wd, draft.source, uid)
        trial = dict(kind="call_use", contender=a.pseudo, occupant=b.pseudo, predicted=expected,
                     operation=uid, result=result, location=loc, statement=statement)
        action = "Add" if sign == "+" else "Remove"
        print(f"    {action} a non-emitting USE after {callee} at {uid}  {result['verdict']}")
        if result.get("mismatch") == 0:
            value, live = (b, right) if sign == "+" else (a, left)
            print(f"      p{value.pseudo} span {value.live} to {live}.  {loc}  {statement[:90]}")
            if sign == "+" and callee in guards and all(v.pseudo in links for v in (a, b)):
                edge = guards[callee]
                undo = [(links[v.pseudo], v.refs, v.live, v.hard) for v in (a, b)]
                reverse = replay(scope, reference.source, func, draft.wd, "AGBCC_CALL_USE",
                                 f"-{name}:{callee}", boundary=undo, before=draft.info.get("code"))
                trial.update(reference=edge, reverse=reverse)
                print(f"      Reference jump {edge['jump']} skips call {edge['call']}. CSE1 removes the jump,"
                      f" use {edge['use']} remains.  {edge['location']}  {edge['statement'][:90]}")
                print(f"      Removing the use  {reverse['verdict']}"
                      + ("  (reproduces the draft)" if reverse.get("restores_draft") else ""))
            else:
                print("      Check for an optional call in a shared inline. A signed narrow argument can"
                      " keep its guard until CSE1. Verify both paths have real callers.")
        yield trial

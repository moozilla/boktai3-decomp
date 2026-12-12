"""Diagnose a saved field address that should win over its owning object.

A call in one successor may only need a local copy across that call. This
can reverse global allocation without boosting either value's priority.
Require the split, real local placement, coalescing and both requested
registers from a single replay. This tests a lifetime hypothesis, not a C
rewrite or the uniqueness of the cause.
"""
from pathlib import Path
import re
from typing import NamedTuple


def candidate(draft, address, base):
    """A field stored before the branch and overwritten by a fallback call."""
    p, q = address.pseudo, base.pseudo
    if (draft.info["shape"] or address.block is not None or base.block is not None
            or address.calls != 1 or address.refs != 3 or base.calls < 1
            or set(draft.seen[p]) != {base.hard} or set(draft.seen[q]) != {address.hard}):
        return None
    refs = draft.refs.get(p, ())
    if [(weight, op) for _, weight, op in refs] != [(1, "set"), (1, "use"), (1, "use")]:
        return None
    add, first, last = (uid for uid, _, _ in refs)
    rtl = draft.rtl
    ptr = rf"\(reg(?:/\w)*:SI {p}\)"
    owner = rf"\(reg(?:/\w)*:SI {q}\)"
    field = rf"\(set {ptr} \(plus:SI {owner} \(const_int ([1-9]\d*)\)\)\)"
    store = rf"\(set \(mem(?:/s)?:(QI|HI|SI) {ptr} \d+\) "
    dest = re.fullmatch(field, rtl.get(add, ""))
    one = re.match(store, rtl.get(first, ""))
    two = re.match(store, rtl.get(last, ""))
    if not dest or not one or not two or one[1] != two[1]:
        return None
    for block, pts in draft.points.items():
        slots = [uid for _, uid in sorted(pts.items())]
        if last not in slots or slots.index(last) != 2:
            continue
        call, tmp = slots[:2]
        prior = [uid for _, uid in sorted(draft.points.get(block - 1, {}).items())]
        if (add not in prior or first not in prior or prior.index(add) >= prior.index(first)
                or not rtl.get(prior[-1], "").startswith("(set (pc) (if_then_else ")
                or not rtl.get(call, "").startswith("(set (reg:SI 0 r0) (call ")):
            continue
        move = re.fullmatch(r"\(set \(reg:SI (\d+)\) \(reg:SI 0 r0\)\)", rtl.get(tmp, ""))
        if not move:
            continue
        value = f"(reg:SI {move[1]})"
        if two[1] != "SI":
            value = f"(subreg:{two[1]} {value} 0)"
        if rtl[last][two.end():] == value + ")":
            return dict(offset=int(dest[1]), first=first, call=call, last=last)
    return None


def confirm(scope, folder, name, lines, address, base):
    """Reject a no-op, a copy the allocator failed to place or an accidental swap."""
    p = address.pseudo
    markers = [line.split() for line in lines if line.startswith(f"W {name} {p} ")]
    if len(markers) != 1 or len(markers[0]) != 4 or not markers[0][3].isdigit():
        return None
    copy = int(markers[0][3])
    return placement(scope, folder, name, address, base, copy)


def placement(scope, folder, name, address, base, copy):
    p, q = address.pseudo, base.pseudo
    assigned = scope.alloc_records(folder, name)
    order = scope.alloc_records(folder, name, global_order=True)
    a, b, local = (assigned.get(v) for v in (p, q, copy))
    rec = order.get(copy)
    if (not a or not b or not local or not rec or a[0] != "G" or b[0] != "G"
            or a[3] != address.refs or a[5:] != (0, base.hard)
            or b[3] != base.refs or b[5:] != (base.calls, address.hard)
            or local[0] != "L" or local[5:] != (2, base.hard) or rec[5:] != (1, base.hard)):
        return None
    return dict(copy=copy, block=local[1], slots=local[3:5], hard=local[6],
                address=a[3:6], base=b[3:6])


class Visit(NamedTuple):
    stage: int
    uid: int
    new: int
    old: int
    head: int
    old_last: int
    first: int
    last: int
    start: int
    end: int
    last_uid: int


def visits(lines, name, new, old):
    """Visits to one pair. Reject ambiguous copies, stores and unexpected decisions."""
    rows = []
    for line in lines:
        if not line.startswith(f"inverse canon {name} "):
            continue
        fields = line.split()[3:]
        if len(fields) != 11 or not all(s.isdecimal() for s in fields):
            return []
        row = Visit(*map(int, fields))
        if (row.new, row.old) != (new, old):
            continue
        wins = row.first < row.start or row.last > row.end
        if (row.stage not in (1, 2) or row.start > row.end or row.first > row.last
                or row.old_last >= row.last or row.head != (new if wins else old)):
            return []
        rows.append(row)
    if len({(r.uid, r.last_uid) for r in rows}) != 1:
        return []
    return rows


def plain_copy(lines, name, trace):
    """Map one debug decision to plain RTL by the complete ordered path trace.

    Line notes can change UIDs and whether the path starts at position 0 or 1.
    Require a single consistent origin shift. Do not guess a UID offset.
    """
    if not trace:
        return None
    actual = visits(lines, name, trace[0].new, trace[0].old)
    if not actual or len(trace) != len(actual):
        return None
    shift = actual[0].start - trace[0].start
    if abs(shift) > 1:
        return None
    for original, plain in zip(trace, actual):
        if original._replace(uid=plain.uid, last_uid=plain.last_uid, start=original.start + shift) != plain:
            return None
    return actual[0].uid


def destination(pattern):
    match = re.match(r"\(set \(mem(?:/s)?:\w+ \(reg(?:/\w)*:SI (\d+)\) ", pattern)
    return int(match[1]) if match else None


def first_reversal(lines, name, jump, cse, edge, address):
    """A later path in CSE1 can cover a use outside the earlier path.

    The log's last UID is the last mention anywhere, not necessarily the
    fallback store. Link that endpoint to a real access removed in CSE1.
    Require the winner of the last visit to survive at the fallback store.
    """
    first, call, store = edge["first"], edge["call"], edge["last"]
    before, after = ({u: op for u, _, op in insns} for insns in (jump, cse))
    new, old = destination(before.get(store, "")), address.pseudo
    if (len(before) != len(jump) or len(after) != len(cse) or new is None or new == old
            or destination(before.get(first, "")) != old
            or destination(after.get(first, "")) != old or destination(after.get(store, "")) != old):
        return None
    trace = visits(lines, name, new, old)
    if (not trace or any(r.stage != 1 for r in trace)
            or len({(r.first, r.last, r.old_last) for r in trace}) != 1):
        return None
    wins = [r for r in trace if r.head == new]
    losses = [r for r in trace if r.head == old]
    if (not wins or not losses or trace != wins + losses or any(r.end >= r.last for r in wins)
            or len({r.end for r in losses}) != 1):
        return None
    uid, last = trace[0].uid, trace[0].last_uid
    ordered = (first, uid, call, store, last)
    if (len(set(ordered)) != 5 or tuple(u for u in before if u in ordered) != ordered
            or tuple(u for u in after if u in ordered) != (first, call, store)
            or not re.match(rf"\(set \(reg(?:/\w)*:SI {new}\) ", before[uid])
            or destination(before[last]) != new):
        return None
    return trace


def second_loss(lines, name, cse, loop, cse2, edge, address):
    """A copy can win on the last CSE1 path and disappear only during CSE2."""
    first, call, store = edge["first"], edge["call"], edge["last"]
    rtl = {uid: op for uid, _, op in cse}
    new, old = destination(rtl.get(store, "")), address.pseudo
    if new is None or new == old:
        return None
    trace = visits(lines, name, new, old)
    first_pass = [r for r in trace if r.stage == 1]
    lost = [r for r in trace if r.stage == 2]
    if (not first_pass or first_pass[-1].head != new or not lost
            or any(r.head != old for r in lost) or trace != first_pass + lost
            or len({(r.old_last, r.first, r.last, r.end) for r in lost}) != 1):
        return None
    decision = lost[-1]
    uid = decision.uid
    if decision.last_uid != store:
        return None
    copy = rf"\(set \(reg(?:/\w)*:SI {new}\) \(reg(?:/\w)*:SI {old}\)\)"
    for insns, expected in ((cse, new), (loop, new), (cse2, old)):
        operations = {u: op for u, _, op in insns}
        if (len(operations) != len(insns)
                or [u for u in operations if u in (first, uid, call, store)] != [first, uid, call, store]
                or not re.fullmatch(copy, operations[uid])
                or destination(operations[first]) != old or destination(operations[store]) != expected):
            return None
    return trace


def explain_second(scope, draft, func, name, address, base, edge, trace, replay):
    """Use the existing pre-call copy. Another inserted copy would test a different case."""
    decision = trace[-1]
    new, old = decision.new, decision.old
    lookup = replay(scope, draft.source, func, draft.wd, "AGBCC_CSE_LOCATE",
                    f"{new}:{old}:{name}", locate=(name, trace), before=draft.info["code"])
    if "uid" not in lookup:
        print("    Cannot identify the CSE2 copy in the plain build. Skipping that replay.")
        return dict(kind="field_split", operation=edge, result=lookup)
    uid = lookup["uid"]
    event = dict(uid=uid, new=new, old=old, stage=2, debug_uid=decision.uid,
                 last=decision.last, end=decision.end, paths=[r._asdict() for r in trace])
    loc, statement = scope.source_statement(draft.wd, draft.source, decision.uid)
    print(f"    CSE1 keeps p{new} across call {edge['call']}. CSE2 redirects the store to p{old}."
          f"  {loc}  {statement[:90]}")
    print(f"      Copy at {decision.uid} (plain {uid}). Last mention {decision.last}"
          f" outlives {decision.old_last} but stays inside the path ending at {decision.end}.")
    tests = event["tests"] = {}
    for label, mask in (("second", 2), ("first", 1)):
        outcome = replay(scope, draft.source, func, draft.wd, "AGBCC_CSE_EXTEND",
                         f"{uid}:{new}:{old}:{mask}:{name}", canon=(name, address, base, event, mask))
        tests[label] = outcome
        print(f"        Extend {label}  {outcome['verdict']}")
        if mask == 2 and outcome.get("mismatch") != 0:
            break
    if tests["second"].get("mismatch") == 0:
        alive = {uid for uid, _, op in scope.insn_list(draft.wd, "loop") if new in scope.regs_of(op)}
        dropped = [uid for uid, _, op in scope.insn_list(draft.wd, "jump")
                   if new in scope.regs_of(op) and uid not in alive]
        if dropped:
            event["removed"] = dropped
            first = next(r for r in reversed(trace) if r.stage == 1)
            reason = (f"first mention {first.first} < path start {first.start}"
                      if first.first < first.start else f"last mention {first.last} > path end {first.end}")
            print(f"      CSE1 chose p{new} because {reason}. Removed before CSE2")
            for removed in dict.fromkeys((dropped[0], dropped[-1])):
                place, text = scope.source_statement(draft.wd, draft.source, removed)
                print(f"        {removed}  {place}  {text[:90]}")
        print(f"      Check for a real use or definition of p{new} that survives until CSE2,"
              " then disappears by allocation.")
    return dict(kind="field_split", contender=old, occupant=base.pseudo, operation=edge,
                result=lookup, canonical=event, location=loc, statement=statement)


def diagnose(scope, draft, func, name, address, base, replay):
    if not (edge := candidate(draft, address, base)):
        return None
    passes = [scope.insn_list(draft.wd, stage) for stage in ("cse", "loop", "cse2")]
    with (Path(draft.wd) / "stderr.txt").open() as lines:
        trace = second_loss(lines, name, *passes, edge, address)
    if trace:
        return explain_second(scope, draft, func, name, address, base, edge, trace, replay)
    result = replay(scope, draft.source, func, draft.wd, "AGBCC_TRYFIELD",
                    f"{address.pseudo}:{name}", split=(name, address, base))
    loc, statement = scope.source_statement(draft.wd, draft.source, edge["last"])
    print(f"    Split field +{edge['offset']:#x} before call {edge['call']}  {result['verdict']}")
    if evidence := result.get("split"):
        print(f"      p{address.pseudo} now crosses no calls. Local p{evidence['copy']} alone crosses this one."
              f" Both get r{evidence['hard']}.  {loc}  {statement[:90]}")
    trial = dict(kind="field_split", contender=address.pseudo, occupant=base.pseudo,
                 operation=edge, result=result, location=loc, statement=statement)
    if result.get("mismatch") == 0 and evidence:
        explain_copy(scope, draft, func, name, address, base, replay, trial)
    return trial


def lost_copy(lines, name, jump, edge, address):
    """The destination on entry to CSE must be the one CSE replaced.

    CSE may visit the same store more than once via different paths.
    Require consistent decisions. UID order isn't program order.
    """
    order = {u: i for i, (u, _, _) in enumerate(jump)}
    if len(order) != len(jump):
        return None
    before = {u: op for u, _, op in jump}
    if not {edge["first"], edge["call"], edge["last"]} <= order.keys():
        return None
    store = before[edge["last"]]
    m = re.match(r"\(set \(mem(?:/s)?:\w+ \(reg(?:/\w)*:SI (\d+)\) ", store)
    if not m or int(m[1]) == address.pseudo:
        return None
    new = int(m[1])
    paths = set()
    for line in lines:
        if not line.startswith(f"inverse canon {name} 1 "):
            continue
        fields = line.split()[4:]
        if len(fields) != 10 or not all(x.isdecimal() for x in fields):
            continue
        uid, reg, old, head, old_last, first, last, lo, hi, end_uid = map(int, fields)
        if reg != new or old != address.pseudo:
            continue
        if (head != old or not lo <= first <= last <= hi or last <= old_last
                or end_uid != edge["last"] or uid not in order
                or not order[edge["first"]] < order[uid] < order[end_uid]
                or not re.match(rf"\(set \(reg(?:/\w)*:SI {new}\) ", before[uid])):
            return None
        paths.add((uid, old_last, first, last, hi))
    if len(paths) != 1:
        return None
    uid, old_last, first, last, hi = paths.pop()
    return dict(new=new, old=address.pseudo, uid=uid, old_last=old_last,
                first=first, last=last, end=hi, before_call=order[uid] < order[edge["call"]])


def extended(lines, name, event, mask):
    """Pass 2 may have no copy left. Never label a no-op as a failed repair."""
    values = set()
    for line in lines:
        if not line.startswith(f"CSE_EXTEND {name} "):
            continue
        fields = line.split()[2:]
        if len(fields) != 6 or not all(x.isdecimal() for x in fields):
            return None
        stage, uid, new, old, last, end = map(int, fields)
        if (stage not in (1, 2) or not (stage & mask) or last > end
                or (uid, new, old) != (event["uid"], event["new"], event["old"])
                or stage == event.get("stage", 1) and (last, end) != (event["last"], event["end"])):
            return None
        values.add((stage, last, end))
    return [dict(stage=s, last=l, end=e) for s, l, e in sorted(values)]


def explain_copy(scope, draft, func, name, address, base, replay, trial):
    """Separate a missing pre-call copy from one lost to canonicalization."""
    jump = scope.insn_list(draft.wd, "jump")
    lines = (Path(draft.wd) / "stderr.txt").read_text().splitlines()
    event = lost_copy(lines, name, jump, trial["operation"], address)
    reversal = None
    if not event:
        reversal = first_reversal(lines, name, jump, scope.insn_list(draft.wd, "cse"),
                                  trial["operation"], address)
        if not reversal:
            return
        row = reversal[-1]
        event = dict(new=row.new, old=row.old, uid=row.uid, old_last=row.old_last,
                     first=row.first, last=row.last, end=row.end, before_call=True)
    trial["canonical"] = event
    uid, new, old = event["uid"], event["new"], event["old"]
    if not event["before_call"]:
        print(f"      Fallback p{new} at {uid} forms after the call. Try naming the destination before it.")
        return
    loc, stmt = scope.source_statement(draft.wd, draft.source, uid)
    print(f"      CSE1 at {uid} keeps p{old}. p{new} lasts longer ({event['last']} > {event['old_last']})"
          f" but stays inside the path ending at {event['end']}.  {loc}  {stmt[:90]}")
    if reversal:
        first, last = reversal[0], reversal[-1]
        place, statement = scope.source_statement(draft.wd, draft.source, last.last_uid)
        print(f"        An earlier visit chose p{new}. Path end {first.end} < {last.last}"
              f" ≤ {last.end} on the later visit.")
        print(f"        Last store through p{new}, removed in CSE1  {place}  {statement[:90]}")
        event.update(removed=[last.last_uid], location=place, statement=statement)
    trace = reversal or visits(lines, name, new, old)
    lookup = event["lookup"] = replay(scope, draft.source, func, draft.wd, "AGBCC_CSE_LOCATE",
                                      f"{new}:{old}:{name}", locate=(name, trace),
                                      before=draft.info["code"])
    if "uid" not in lookup:
        print("        Cannot identify the copy in the plain build. Skipping that replay.")
        return
    event.update(paths=[r._asdict() for r in trace], debug_uid=uid, uid=lookup["uid"])
    if uid != event["uid"]:
        uid = event["uid"]
        print(f"        Same copy in plain build at {uid}.")
    tests = event["tests"] = {}
    for label, mask in (("both", 3), ("first", 1), ("second", 2)):
        outcome = replay(scope, draft.source, func, draft.wd, "AGBCC_CSE_EXTEND",
                         f"{uid}:{new}:{old}:{mask}:{name}", canon=(name, address, base, event, mask))
        tests[label] = outcome
        steps = ", ".join(f"CSE{r['stage']} {r['last']} ≤ {r['end']}" for r in outcome.get("passes", []))
        print(f"        Extend {label}  {outcome['verdict']}" + (f"  {steps}" if steps else ""))
        if mask == 3 and outcome.get("mismatch") != 0:
            break
        if mask == 1 and outcome.get("mismatch") == 0:
            break
    if tests["both"].get("mismatch") == 0:
        if reversal:
            print("      Can the last store use its own condition after the arms join?"
                  " Check that it still serves another caller and survives to CSE2.")
        else:
            print(f"      Check for another real use or definition of p{new} beyond that path."
                  " CSE counts the whole name. Flow must still keep the fallback local.")

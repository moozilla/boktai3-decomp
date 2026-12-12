"""Diagnose a saved field address that should win over its owning object.

A call in one successor may only need a local copy across that call. This
can reverse global allocation without boosting either value's priority.
Require the split, real local placement, coalescing and both requested
registers from a single replay. This tests a lifetime hypothesis, not a C
rewrite or the uniqueness of the cause.
"""
from pathlib import Path
import re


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


def diagnose(scope, draft, func, name, address, base, replay):
    if not (edge := candidate(draft, address, base)):
        return None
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
                or stage == 1 and (last, end) != (event["last"], event["end"])):
            return None
        values.add((stage, last, end))
    return [dict(stage=s, last=l, end=e) for s, l, e in sorted(values)]


def explain_copy(scope, draft, func, name, address, base, replay, trial):
    """Separate a missing pre-call copy from one lost to canonicalization."""
    with (Path(draft.wd) / "stderr.txt").open() as lines:
        event = lost_copy(lines, name, scope.insn_list(draft.wd, "jump"), trial["operation"], address)
    if not event:
        return
    trial["canonical"] = event
    uid, new, old = event["uid"], event["new"], event["old"]
    if not event["before_call"]:
        print(f"      Fallback p{new} at {uid} forms after the call. Try naming the destination before it.")
        return
    loc, stmt = scope.source_statement(draft.wd, draft.source, uid)
    print(f"      CSE1 at {uid} keeps p{old}. p{new} lasts longer ({event['last']} > {event['old_last']})"
          f" but stays inside the path ending at {event['end']}.  {loc}  {stmt[:90]}")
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
        print(f"      Check for another real use or definition of p{new} beyond that path."
              " CSE counts the whole name. Flow must still keep the fallback local.")

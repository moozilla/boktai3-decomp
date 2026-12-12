"""Diagnose a saved field address that should win over its owning object.

A call in one successor may only need a local copy across that call. This
can reverse global allocation without boosting either value's priority.
Require the split, real local placement, coalescing and both requested
registers from a single replay. This tests a lifetime hypothesis, not a C
rewrite or the uniqueness of the cause.
"""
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
    p, q = address.pseudo, base.pseudo
    markers = [line.split() for line in lines if line.startswith(f"W {name} {p} ")]
    if len(markers) != 1 or len(markers[0]) != 4 or not markers[0][3].isdigit():
        return None
    copy = int(markers[0][3])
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
    return dict(kind="field_split", contender=address.pseudo, occupant=base.pseudo,
                operation=edge, result=result, location=loc, statement=statement)

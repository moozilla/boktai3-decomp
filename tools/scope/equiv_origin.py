"""A constant can disappear from aligned Thumb uses after going high.

Recover the requested register at its definition. Test the equivalence
only if removing a measured doubling would beat the sole blocking global.
"""
from pathlib import Path
import re
from tempfile import TemporaryDirectory


def load(text, value):
    m = re.fullmatch(r"ldr r([0-7]), =(0x[\da-fA-F]+|\d+)", text or "")
    if m and int(m[2], 0) == value:
        return int(m[1])


def destination(scope, rows, uid, value, hard, seen):
    """A low-to-low aligned literal, or the -/+ of a high-register copy.
    A copy from a transient reload must have the right literal on both sides.
    """
    if hard < 8:
        if len(seen) == 1:
            want = next(iter(seen))
            if any(load(r.get("draft"), value) == hard and load(r.get("rom"), value) == want for r in rows):
                return want
        return
    if hard > 12:
        return
    for prev, row in zip(rows, rows[1:]):
        if row.get("uid") != uid or row.get("rom") or not (row.get("draft") or "").startswith("mov "):
            continue
        regs = scope.reg_nums(row["draft"])
        if len(regs) != 2 or regs[0] != hard or regs[1] >= 8:
            return
        src = regs[1]
        if prev.get("draft"):
            if load(prev["draft"], value) != src:
                return
            want = load(prev.get("rom"), value)
        else:
            move = re.fullmatch(rf"adds r([0-7]), r{src}, #0", prev.get("rom") or "")
            want = int(move[1]) if move else None
        if want is not None and (not seen or set(seen) == {want}):
            return want


def predict(scope, draft, conflicts, priority):
    flow = scope.live_lengths(draft.wd, "flow")
    for p, uid, value, note in scope.equiv_constants(draft.wd):
        a = draft.values.get(p)
        if not a or a.block is not None or a.live != 2 * flow.get(p, 0):
            continue
        h = destination(scope, draft.rows, uid, value, a.hard, draft.seen.get(p, {}))
        if h is None or not 4 <= h <= 7 or h == a.hard or scope.equiv_sets(draft.wd, p) != 1:
            continue
        blocked = h in conflicts.get(p, ((), ()))[1]
        # The conflict can be a local occupant. Global allocation can
        # displace it by *plain* density after running out of registers.
        if blocked:
            # global.c uses the per-register live length after update_equiv_regs,
            # not the quantity's local birth/death interval.
            locals_here = [v for v in draft.values.values() if v.hard == h and v.block is not None]
            lengths = scope.live_lengths(draft.wd, "lreg")
            if len(locals_here) != 1:
                continue
            local = locals_here[0]
            if local.refs * flow[p] >= a.refs * lengths.get(local.pseudo, 0):
                continue
        blockers = [b for b in draft.values.values() if b.hard == h and a.overlaps(b, conflicts)]
        if len(blockers) != 1:
            continue
        b = blockers[0]
        high = priority(a.refs, flow[p])
        if b.rank < a.rank and a.priority <= b.priority < high:
            yield a, b, uid, note, flow[p], high, blocked


def confirmed(record, a, target, span, new_priority):
    """Actual allocation must have the same refs, undoubled life and requested hard register."""
    return bool(record and record[0] == "G" and record[2:] == (new_priority, a.refs, span, a.calls, target))


def typed_table(scope, src, func, wd):
    """Project-specific source check. Do not rewrite separate draws or call sites."""
    if not Path(scope.ROOT, "include/engine/ewram_layout.h").is_file():
        return
    source = Path(scope.ROOT, src).read_text()
    if source.count("gRandomTable") != 1 or not re.search(r"^\s*\w+\s*=\s*gRandomTable\s*;", source, re.M):
        return
    body = source.replace("gRandomTable", "EWRAM_TABLES->randomTable")
    with TemporaryDirectory(dir=wd) as folder:
        path = Path(folder, "layout.c")
        path.write_text('#include "engine/ewram_layout.h"\n' + body)
        result = scope.fast_score(str(path), func, {}, plain=True)
        return result[1] if result is not None else None


def diagnose(scope, draft, func, conflicts, trials, replay, priority):
    options = list(predict(scope, draft, conflicts, priority))
    if len(options) != 1:
        return
    a, b, uid, note, span, high, blocked = options[0]
    result = replay(scope, draft.source, func, draft.wd, "AGBCC_NOEQUIV", str(a.pseudo),
                    equiv=(a, b.hard, span, high, blocked))
    event = dict(kind="equivalence", contender=a.pseudo, occupant=b.pseudo, uid=uid, note=note,
                 span=span, priority=high, result=result)
    trials.append(event)
    print(f"  UID {uid}  {draft.label(a.pseudo)}  REG_EQUIV {note} doubled live length {span} -> {a.live}."
          f" Without doubling, priority {a.priority} -> {high} crosses {draft.label(b.pseudo)}"
          f" at {b.priority} in r{b.hard}.")
    print(f"    AGBCC_NOEQUIV={a.pseudo}  {result['verdict']}")
    if result.get("takeover"):
        (refs, live, own_refs, own_live), victims = result["takeover"]
        print(f"    Displaced {', '.join(f'p{v}' for v in victims)} in r{b.hard}"
              f" by density  {refs}/{live} < {own_refs}/{own_live}.")
    if result.get("mismatch") != 0:
        return
    if note == 'symbol_ref:SI ("gRandomTable")':
        check = typed_table(scope, draft.source, func, draft.wd)
        if check:
            event["source_check"] = check
            print(f"    EWRAM_TABLES->randomTable (engine/ewram_layout.h)  plain check  {check}")
        else:
            print("    Inspect Random_NextSample() and the typed EWRAM table. Check the index update order.")
    return True

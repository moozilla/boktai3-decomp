"""A constant can disappear from aligned Thumb uses after going high or spilling.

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


def reloads(scope, draft, p, value):
    """One literal retained across calls in ROM, reloaded at each address addition in C.

    Demand the same destination on every use. The instruction following
    each load must consume this pseudo in the original RTL, with just the
    temporary changing in the aligned Thumb instruction.
    """
    targets = [h for row in draft.rows if (h := load(row.get("rom"), value)) is not None]
    if len(targets) != 1 or targets[0] < 4:
        return
    target = targets[0]
    witnesses = []
    for i, row in enumerate(draft.rows):
        temp = load(row.get("draft"), value)
        if temp is None:
            continue
        if i + 1 == len(draft.rows) or temp == target:
            return
        use = draft.rows[i + 1]
        uid, code = use.get("uid"), use.get("draft") or ""
        rtl = draft.rtl.get(uid, "")
        if "(plus:SI " not in rtl or scope.register_words(rtl).count((p, 0)) != 1:
            return
        args = re.fullmatch(r"adds (r[0-7]), (r[0-7]), (r[0-7])", code)
        old = f"r{temp}"
        if not args or args.groups().count(old) != 1 or args[1] == old:
            return
        if use.get("rom") != code.replace(old, f"r{target}") or uid in witnesses:
            return
        witnesses.append(uid)
    if len(witnesses) >= 2:
        return target, witnesses


def predict_spills(scope, draft, conflicts, priority):
    """Only one conflicting global may have taken the missing register."""
    flow = scope.live_lengths(draft.wd, "flow")
    for p, uid, value, note in scope.equiv_constants(draft.wd):
        a = draft.unplaced.get(p)
        if not a or not a.calls or a.live != 2 * flow.get(p, 0) or scope.equiv_sets(draft.wd, p) != 1:
            continue
        evidence = reloads(scope, draft, p, value)
        if not evidence:
            continue
        h, witnesses = evidence
        if h in conflicts.get(p, ((), ()))[1]:
            continue
        blockers = [b for b in draft.values.values() if b.hard == h and a.overlaps(b, conflicts)]
        if len(blockers) != 1:
            continue
        b = blockers[0]
        high = priority(a.refs, flow[p])
        if b.rank < a.rank and a.priority <= b.priority < high:
            yield (a, b, uid, note, flow[p], high, False), witnesses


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
    assignment = r"^[ \t]*(?:const[ \t]+u16[ \t]*\*[ \t]*)?\w+[ \t]*=[ \t]*gRandomTable[ \t]*;"
    if source.count("gRandomTable") != 1 or not re.search(assignment, source, re.M):
        return
    body = source.replace("gRandomTable", "EWRAM_TABLES->randomTable")
    with TemporaryDirectory(dir=wd) as folder:
        path = Path(folder, "layout.c")
        path.write_text('#include "engine/ewram_layout.h"\n' + body)
        result = scope.fast_score(str(path), func, {}, plain=True)
        return result[1] if result is not None else None


def predict_retry(scope, draft, conflicts, priority, displaced):
    """An earlier low-register winner gets a different high register when it must retry.

    Require a single low slot at the first allocation, and an actual change in
    the preferred high set at retry. A later conflicting constant might take
    that low slot first if its equivalence were lost. Test that whole chain.
    """
    for b, attempts, want, uids in displaced:
        first, last = attempts[0], attempts[-1]
        if first["retrying"] or first["first"] != b.hard or first["final"] != b.hard:
            continue
        if set(range(8)) - first["used1"] != {b.hard}:
            continue
        got = last["final"]
        if not last["retrying"] or last["first"] != got or last["passno"] != 0 or not 8 <= want <= 12:
            continue
        reusable = last["sofar"] - last["used1"] - last["someone"]
        if not {got, want} <= reusable or first["sofar"] & reusable != {want}:
            continue
        flow = scope.live_lengths(draft.wd, "flow")
        for p, uid, _, note in scope.equiv_constants(draft.wd):
            a = draft.values.get(p)
            if not a or a.rank <= b.rank or not a.overlaps(b, conflicts) or not 8 <= a.hard <= 12:
                continue
            if a.live != 2 * flow.get(p, 0) or scope.equiv_sets(draft.wd, p) != 1:
                continue
            high = priority(a.refs, flow[p])
            if a.priority <= b.priority < high:
                yield (a, b, uid, note, flow[p], high, False), (b, want), got, uids


def confirm_retry(view, records, a, b, want):
    """Check the predicted low-slot swap and both resulting high placements, even if bytes match."""
    winner, other = view.get(a.pseudo), view.get(b.pseudo)
    rec = records.get(b.pseudo)
    return bool(winner and other and rec and records.get(a.pseudo)
                and records[a.pseudo][1] < rec[1]
                and confirmed(rec, b, want, b.live, b.priority)
                and not winner[0]["retrying"] and winner[0]["final"] == b.hard
                and winner[-1]["retrying"] and winner[-1]["final"] == a.hard
                and not any(t["retrying"] for t in other)
                and other[-1]["first"] == want and other[-1]["final"] == want and other[-1]["passno"] == 0)


def diagnose(scope, draft, func, conflicts, trials, replay, priority, displaced=()):
    options = list(predict(scope, draft, conflicts, priority))
    retry = None
    reloaded = None
    if not options:
        spills = list(predict_spills(scope, draft, conflicts, priority))
        if len(spills) > 1:
            return
        if spills:
            option, reloaded = spills[0]
            options.append(option)
    if not options:
        changes = list(predict_retry(scope, draft, conflicts, priority, displaced))
        if len(changes) != 1:
            return
        option, retry, got, witnesses = changes[0]
        options.append(option)
    if len(options) != 1:
        return
    a, b, uid, note, span, high, blocked = options[0]
    result = replay(scope, draft.source, func, draft.wd, "AGBCC_NOEQUIV", str(a.pseudo),
                    equiv=(a, b.hard, span, high, blocked), retry=retry)
    event = dict(kind="equivalence", contender=a.pseudo, occupant=b.pseudo, uid=uid, note=note,
                 span=span, priority=high, result=result)
    trials.append(event)
    if reloaded:
        event.update(reloads=reloaded, target=b.hard, live=a.live, original_priority=a.priority)
        print(f"  {draft.label(a.pseudo)} had no register. The draft reloads the same literal"
              f" {len(reloaded)} times. ROM keeps it in r{b.hard} across calls.")
    if retry:
        want = retry[1]
        event.update(displaced=got, requested=want, witnesses=witnesses)
        print(f"  UID {witnesses[0]}  {draft.label(b.pseudo)} initially won r{b.hard},"
              f" then retried into {scope.rname(got)}. ROM wants {scope.rname(want)}."
              f" Only {scope.rname(want)} was already in use at the initial decision"
              " among the registers reusable at retry.")
    print(f"  UID {uid}  {draft.label(a.pseudo)}  REG_EQUIV {note} doubled live length {span} -> {a.live}."
          f" Without doubling, priority {a.priority} -> {high} crosses {draft.label(b.pseudo)}"
          f" at {b.priority} in r{b.hard}.")
    print(f"    AGBCC_NOEQUIV={a.pseudo}  {result['verdict']}")
    if result.get("retry"):
        print(f"    Confirmed p{a.pseudo} took r{b.hard} then retried into {scope.rname(a.hard)};"
              f" p{b.pseudo} got {scope.rname(want)} before reload.")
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

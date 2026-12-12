"""Invert one priority change that rotates several overlapping global values.

The actual hard registers can be nonmonotone: the last value may evict a
local. Use the observed rank order and a cycle of independent ROM demands,
then confirm the sort and all assigned registers in diagnostic replays.
"""
from collections import defaultdict
from itertools import combinations
from pathlib import Path
import re
from tempfile import TemporaryDirectory


def rotations(values, seen, conflicts):
    """Yield the moving value first, then its competitors in crossing order.

    When A,B,C occupy x,y,z but need z,x,y respectively, A must move behind
    B and C. Walking the rank interval backwards covers the opposite case.
    Decline ambiguous reuse, incomplete cycles and noncliques. A two-value
    swap by itself cannot distinguish a promotion from a demotion.
    """
    changed = {p: next(iter(wants)) for p, wants in seen.items()
               if p in values and values[p].block is None and len(wants) == 1
               and values[p].hard not in wants}
    at, needs = defaultdict(list), defaultdict(list)
    for p, h in changed.items():
        at[values[p].hard].append(values[p])
        needs[h].append(values[p])
    for p, h in changed.items():
        a = values[p]
        paths = []
        for last in at[h]:
            if not a.overlaps(last, conflicts) or last.rank == a.rank:
                continue
            sign = 1 if last.rank > a.rank else -1
            group = [a]
            while group[-1] != last:
                b = group[-1]
                following = [v for v in needs[b.hard]
                             if (v.rank - b.rank) * sign > 0 and (v.rank - last.rank) * sign <= 0
                             and (b.priority - v.priority) * sign >= 0
                             and all(v.overlaps(w, conflicts) for w in group)
                             and (v == last or v.overlaps(last, conflicts))]
                if len(following) != 1:
                    break
                group.append(following[0])
            else:
                if len(group) > 2 and len({v.hard for v in group}) == len(group):
                    paths.append(group)
        if len(paths) == 1:
            yield paths[0]


def crossings(group):
    """Measure both equality and the first strict crossing of each threshold."""
    a, last = group[0], group[-1]
    step = -1 if a.rank < last.rank else 1
    prior = None
    for i, b in enumerate(group[1:], 1):
        if i < len(group) - 1 and group[i + 1].priority == b.priority:
            continue
        delta = b.priority - a.priority
        if delta and delta != prior:
            yield None, delta
        prior = delta + step
        yield i, prior


def order_after(group, records, delta):
    """Reject missing or silently ineffective controls, including a split live range."""
    for v in group:
        r = records.get(v.pseudo)
        expected = v.priority + (delta if v == group[0] else 0)
        if not r or r[0] != "G" or r[2:5] != (expected, v.refs, v.live):
            return
    return [(v.pseudo, records[v.pseudo][6]) for v in
            sorted(group, key=lambda v: records[v.pseudo][1])]


def unweighted(a, last, refs, priority):
    """Project unit weights only when all references were actually counted."""
    if (a.rank >= last.rank or not refs or any(w < 1 for _, w, _ in refs)
            or sum(w for _, w, _ in refs) != a.refs or len(refs) == a.refs
            or priority(a.refs, a.live) != a.priority):
        return
    projected = priority(len(refs), a.live)
    if projected < last.priority:
        return projected


def assignment(expansion, depth):
    """Recognize only nested, unconditional one-shot stores of named values.

    No calls, declaration scopes, multiple statements, conditionals, or
    substitution of library macros with their expanded numeric constants.
    """
    while depth > 1:
        m = re.fullmatch(r"do\s*\{\s*(.+?)\s*\}\s*while\s*\(\s*0\s*\)\s*;", expansion)
        if not m:
            return
        expansion, depth = m[1], depth - 1
    ident = r"[A-Za-z_]\w*"
    lhs = rf"(?:\(({ident})\)|({ident}))\s*->\s*({ident})"
    rhs = rf"(?:\(({ident})\)|({ident}))"
    if m := re.fullmatch(lhs + r"\s*=\s*" + rhs + r"\s*;", expansion):
        return f"{m[1] or m[2]}->{m[3]} = {m[4] or m[5]};"


def replacements(lines, expanded, locations):
    """Require a unique invocation and a unique expansion on every weighted line."""
    edits, cpp_edits = [], []
    for line, weight in sorted(locations.items()):
        if not 1 <= line <= len(lines) or len(expanded.get(line, ())) != 1:
            return
        raw = lines[line - 1].strip()
        if not re.fullmatch(r"[A-Za-z_]\w*\s*\([^(){};]*\)\s*;", raw):
            return
        expr = expanded[line][0]
        if not (new := assignment(expr, weight)):
            return
        edits.append((line, raw, new))
        cpp_edits.append((line, expr, new))
    return edits, cpp_edits


def confirm(scope, draft, func, trial, directory, pre, refs, hard, projected):
    """Trace the actual replacement by distinct source references, never by UID."""
    import inverse
    _, rc, err = scope._diagnostic_product(trial, func, {"AGBCC_INVERSE": "1"}, directory, pre,
                                           scope.source_group(trial, func), reusable=False)
    if rc:
        return
    name = scope.dump_func(directory, func)
    _, _, _, counts = inverse.bindings(err.splitlines(), name)
    records = scope.alloc_records(directory, func, global_order=True)
    locations = scope.uid_sources(directory)
    original = scope.uid_sources(draft.wd)

    def key(sources, own, mentions):
        labels = []
        for uid, _, kind in mentions:
            file, line = sources.get(uid, (None, 0))
            if not file or not line:
                return
            labels.append((file if file != own else "", line, kind))
        return sorted(labels)

    wanted = key(original, draft.source, refs)
    if not wanted:
        return
    peers = [p for p, items in counts.items() if key(locations, trial, items) == wanted]
    if len(peers) != 1:
        return
    p = peers[0]
    r = records.get(p)
    if (r and r[2] == projected and r[3] == len(refs) and r[6] == hard
            and all(weight == 1 for _, weight, _ in counts[p])):
        return dict(pseudo=p, refs=r[3], live=r[4], priority=r[2], hard=r[6])


def repair(scope, draft, func, refs, hard, projected):
    """Test the precise unwrapped stores in a private copy of the user's TU."""
    import field_address

    src = draft.source
    locations = {}
    sources = scope.uid_sources(draft.wd)
    for uid, weight, _ in refs:
        if weight == 1:
            continue
        file, line = sources.get(uid, (None, 0))
        if file != src or not line or locations.setdefault(line, weight) != weight:
            return
    if not locations:
        return
    expanded = defaultdict(list)
    file, line = None, 1
    for text in (Path(draft.wd) / "u.i").read_text().splitlines():
        if m := re.match(r'# (\d+) "([^"]*)"', text):
            line, file = int(m[1]), m[2]
            continue
        if file == src and line in locations:
            expanded[line].append(text.strip())
        line += 1
    body = (Path(scope.ROOT) / src).read_text()
    if not (pair := replacements(body.splitlines(), expanded, locations)):
        return
    edits, cpp_edits = pair
    with TemporaryDirectory(dir=draft.wd) as directory:
        checked = field_address.exact_edit(scope, src, func, directory, edits, body, cpp_edits)
        if checked:
            trial, pre, target = checked
            witness = confirm(scope, draft, func, trial, directory, pre, refs, hard, projected)
            return dict(edits=edits, size=len(target), witness=witness)


def diagnose(scope, draft, func, conflicts, trials, replay, priority):
    """Replay adjacent crossings. Only suppress redundant single-pair
    suggestions after a fully confirmed order, allocation and byte match."""
    solved = set()
    for group in rotations(draft.values, draft.seen, conflicts):
        a, last = group[0], group[-1]
        if any(t.get("kind") == "local" and t["last"] == a.pseudo
               and t["result"].get("mismatch") == 0 for t in trials):
            continue
        wanted = {v.pseudo: next(iter(draft.seen[v.pseudo])) for v in group}
        target = group[1:] + [a]
        if a.rank > last.rank:
            target.reverse()
        ids = [v.pseudo for v in group]
        evidence = None
        print(f"  priority cycle  {draft.label(a.pseudo)} "
              + ("after " if a.rank < last.rank else "before ")
              + " then ".join(f"p{v.pseudo}" for v in group[1:]))
        for i, delta in crossings(group):
            result = replay(scope, draft.source, func, draft.wd, "AGBCC_PRI",
                            f"{a.pseudo}:{delta:+d}", chain=(group, delta))
            actual = result.get("order")
            text = " ".join(f"p{p}={scope.rname(h) if h >= 0 else 'spill'}" for p, h in actual or ())
            trials.append(dict(kind="cycle", group=ids, delta=delta, crossed=i, result=result))
            label = "tie" if i is None else f"cross {i}"
            print(f"    {label}  p{a.pseudo} {delta:+d}  {text}  {result['verdict']}")
            if actual == [(v.pseudo, wanted[v.pseudo]) for v in target] and result.get("mismatch") == 0:
                evidence = trials[-1]
        if not evidence:
            continue
        solved.update(combinations(sorted(ids), 2))
        refs = draft.refs.get(a.pseudo)
        if (projected := unweighted(a, last, refs, priority)) is None:
            continue
        evidence["unit_priority"] = projected
        print(f"    At unit weight  p{a.pseudo} {len(refs)}/{a.live} priority {projected}"
              f" below p{last.pseudo} {last.priority}. Check loop depth at these references.")
        for uid, weight, kind in refs:
            if weight > 1:
                loc, statement = scope.source_statement(draft.wd, draft.source, uid)
                print(f"      {kind} {uid} x{weight}  {loc or '?'}  {statement[:90]}")
        if replacement := repair(scope, draft, func, refs, wanted[a.pseudo], projected):
            evidence["repair"] = replacement
            print(f"    Plain stores match {replacement['size']} bytes in plain and debug modes.")
            if w := replacement["witness"]:
                print(f"      Confirmed p{w['pseudo']} {w['refs']}/{w['live']} priority {w['priority']}"
                      f" in {scope.rname(w['hard'])}")
            for line, _, new in replacement["edits"]:
                print(f"      {line}  {new}")
    return solved

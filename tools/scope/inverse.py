"""Invert one-register allocation decisions using the entire aligned function.

Keep observations (ROM/draft operand pairs), predictions (one allocator
change sufficient under a fixed conflict graph), and replays separate.
A matching replay is a hypothesis about the C, never an acceptance test.
"""
from __future__ import annotations

import csv
from collections import defaultdict
from dataclasses import dataclass, replace
from itertools import combinations
import json
from pathlib import Path
import re
from tempfile import TemporaryDirectory


@dataclass(frozen=True)
class Allocation:
    pseudo: int
    hard: int
    refs: int
    live: int
    priority: int
    # A placed local has a block and half-open slot interval. Global order
    # is the actual order of allocnos, including the compiler's tie-break.
    block: int | None = None
    start: int = 0
    rank: int = 0
    calls: int = 0

    def overlaps(self, other, conflicts):
        if self.block != other.block:
            return False
        if self.block is None:
            return other.pseudo in conflicts.get(self.pseudo, ((), ()))[0]
        return self.start < other.start + other.live and other.start < self.start + self.live


def bindings(lines, function):
    """Map exact tied members, slots and inlined formals. Never guess from adjacent copies."""
    members, points, formals = {}, defaultdict(dict), defaultdict(list)
    references = defaultdict(list)
    for line in lines:
        p = line.rstrip().split(maxsplit=8)
        if len(p) < 3 or p[0] != "inverse" or p[2] != function:
            continue
        if p[1] == "qty":
            block, head, reg, size = map(int, p[3:])
            members[reg] = (head, size)
        elif p[1] == "point":
            block, slot, uid = map(int, p[3:])
            points[block][slot] = uid
        elif p[1] == "ref":
            references[int(p[3])].append((int(p[4]), int(p[5]), p[6]))
        elif p[1] == "arg":
            formals[int(p[3])].append(f"{p[4]}.{p[5]} at {Path(p[8]).name}:{p[7]}")
    return members, points, formals, references


REG = re.compile(r"\b(?:r\d+|sb|sl|fp|ip|sp|lr|pc)\b")


HIGH = re.compile(r"\b(?:r(?:8|9|1[0-2])|sb|sl|fp|ip)\b")


def high_pairs(rows):
    """Pair isolated high-register differences that scope represents as -/+.

    Keep the operation and all low registers fixed. In a repeated run such
    as +add r8,r0, =add sb,r0, -add r8,r0 the aligned middle row is itself
    ambiguous. Neither possible order provides reliable owner evidence.
    """
    def key(row):
        text = row.get("rom") or row.get("draft") or ""
        if HIGH.search(text):
            shape = HIGH.sub("H", text)
            if row.get("draft") and HIGH.sub("H", row["draft"]) != shape:
                return None
            return shape
        return None

    i = 0
    while i < len(rows):
        k, j = key(rows[i]), i + 1
        while k and j < len(rows) and key(rows[j]) == k:
            j += 1
        group = rows[i:j]
        if k and any(not r.get("rom") for r in group) and any(not r.get("draft") for r in group):
            if len(group) == 2:
                rom, draft = sorted(group, key=lambda row: bool(row.get("draft")))
                yield dict(draft, rom=rom["rom"], rom_addr=rom["rom_addr"])
        else:
            yield from group
        i = j


def high_transfers(scope, rtl, greg, hard, owners):
    """Bind reload's high-register moves to an immediately adjacent real operation.

    A move to high must receive the previous low result. A move from high
    must feed the very same operation after replacing its register names.
    Never extrapolate across a run of new reload instructions.
    """
    reg = r"\(reg(?:/\w)*:SI (\d+)(?: r\d+)?\)"
    copy = re.compile(r"\(set " + reg + " " + reg + r"\)")
    dest = re.compile(r"\(set " + reg + " ")
    word = re.compile(r"\(reg(?:/\w)*:(\w+) (\d+)(?: r\d+)?\)")
    found = {}
    for i, (uid, _, op) in enumerate(greg):
        if uid in rtl or not (m := copy.fullmatch(op)):
            continue
        d, x = map(int, m.groups())
        if not min(d, x) < 8 <= max(d, x) <= 12:
            continue
        lo, hi = sorted((d, x))
        j = i - 1 if d == hi else i + 1
        if not 0 <= j < len(greg):
            continue
        other, kind, after = greg[j]
        if other not in rtl or kind != "insn":
            continue
        before = rtl[other]
        if d == hi:
            a, b = dest.match(before), dest.match(after)
            if not a or not b or hard.get(int(a[1])) != hi or int(b[1]) != lo:
                continue
            p = int(a[1])
        else:
            hits = [r for r in scope.regs_of(before) if hard.get(r) == hi]
            if len(hits) != 1:
                continue
            p = hits[0]
            def normalize(text, homes):
                return word.sub(lambda m: f"(reg:{m[1]} {homes.get(int(m[2]), int(m[2]))})", text)
            if normalize(before, {**hard, p: lo}) != normalize(after, {}):
                continue
        if p in owners:
            found[uid] = (hi, owners[p], other)
    return found


def observations(scope, rows, rtl, hard, owners, operands, transfers=None):
    """Return owner -> requested register -> witness insns, retaining contradictions.

    Matched uses must be included. A draft can tie an input to a result
    while the ROM needs two different registers. Voting hides exactly that
    evidence. Skip unproven reload copies, ambiguous bindings and reordered inputs.
    """
    seen = defaultdict(lambda: defaultdict(list))
    transfers = transfers or {}
    for row in high_pairs(rows):
        uid, rom, draft = row.get("uid"), row.get("rom"), row.get("draft")
        if (uid not in rtl and uid not in transfers) or not rom or not draft or REG.sub("_", rom) != REG.sub("_", draft):
            continue
        src, dst = scope.reg_nums(draft), scope.reg_nums(rom)
        if not src or len(src) != len(dst) or scope.commuted_register_operands(rom, draft):
            continue
        candidates = defaultdict(set)
        if uid in transfers:
            h, owner, _ = transfers[uid]
            candidates[h].add(owner)
        for reg, word in scope.register_words(rtl.get(uid, "")):
            if reg < 16:
                candidates[reg].add(None)
            elif reg in hard:
                candidates[hard[reg] + word].add(owners.get(reg))
        # The Thumb multiply has one tied input. Its destination and that
        # input can both change positions when the operands are exchanged.
        ambiguous = (len(src) == 3 and draft.split()[0] in ("adds", "add", "muls", "mul", "ands",
                     "and", "orrs", "orr", "eors", "eor") and src[1] != dst[1] and src[2] != dst[2])
        for i, (got, want) in enumerate(zip(src, dst)):
            if i and ambiguous:
                continue
            choices = candidates[got]
            if len(choices) == 1 and None not in choices:
                p = next(iter(choices))
                operands[row["rom_addr"], i] = p
                witnesses = seen[p][want]
                if uid not in witnesses:
                    witnesses.append(uid)
    return seen


def allocations(scope, wd, func, members, widths, hard):
    """Exclude multiword quantities, displaced locals and shared reload registers."""
    glob = scope.alloc_records(wd, func, global_order=True)
    records = scope.alloc_records(wd, func)
    placed = {p for p, r in records.items() if r[0] == "L"}
    # The L records describe heads. A quantity that failed local allocation
    # is split back into its individual pseudos before global allocation.
    owners, values, unplaced, occupied = {}, {}, {}, set()
    for p, (head, size) in members.items():
        if head not in placed:
            continue
        _, block, pri, birth, death, refs, h = records[head]
        occupied.update(range(h, h + size))
        if size == 1 and hard.get(p) == h:
            owners[p] = head
            values[head] = Allocation(head, h, refs, death - birth, pri, block, birth)
    for p, (_, rank, pri, refs, live, calls, h) in glob.items():
        if p in owners or p in placed or live <= 0 or widths.get(p) != 1:
            continue
        # A temporary used by reload is not a stable home. Keep failed
        # allocations separate so they cannot vote in observations().
        if h == -1:
            unplaced[p] = Allocation(p, h, refs, live, pri, rank=rank, calls=calls)
        elif h >= 0 and hard.get(p) == h:
            owners[p] = p
            values[p] = Allocation(p, h, refs, live, pri, rank=rank, calls=calls)
    return owners, values, occupied, unplaced


def displaced(scope, draft, func):
    """Observe single-word globals moved low to high on retry, separate from stable homes.

    An initial low allocation can be the cause of a *high* register difference.
    Its final hard register must never be treated as the original occupant.
    """
    attempts = scope.find_reg_view(draft.wd, func)
    if not any(t[-1]["retrying"] and 8 <= t[-1]["final"] <= 12 for t in attempts.values()):
        return
    widths = scope.register_widths(scope.insn_list(draft.wd, "lreg"))
    hard = scope.hard_of(draft.wd)
    lost = {}
    for p, (kind, rank, pri, refs, live, calls, h) in scope.alloc_records(draft.wd, func).items():
        if kind != "G" or p in draft.owners or not 0 <= h < 8 or widths.get(p) != 1 or live <= 0:
            continue
        series = attempts.get(p)
        if not series or not series[-1]["retrying"] or not 8 <= series[-1]["final"] <= 12:
            continue
        if series[-1]["final"] == hard.get(p):
            lost[p] = Allocation(p, h, refs, live, pri, rank=rank, calls=calls)
    if not lost:
        return
    owners = {p: p for p in lost}
    moves = high_transfers(scope, draft.rtl, scope.insn_list(draft.wd, "greg"), hard, owners)
    seen = observations(scope, draft.rows, draft.rtl, hard, owners, {}, moves)
    for p, value in lost.items():
        wants = seen.get(p, {})
        if len(wants) == 1 and hard[p] not in wants:
            want = next(iter(wants))
            yield value, attempts[p], want, wants[want]


def decisions(values, seen, conflicts):
    """Competing decisions, not one suggestion per differing operand."""
    changed = {p: next(iter(wants)) for p, wants in seen.items()
               if p in values and len(wants) == 1 and values[p].hard not in wants}
    for p, want in changed.items():
        contender = values[p]
        for q in changed:
            occupant = values[q]
            if occupant.hard != want or not contender.overlaps(occupant, conflicts):
                continue
            if contender.block is None and occupant.rank >= contender.rank:
                continue
            if occupant.priority < contender.priority:
                continue
            yield contender, occupant


def reservations(values, seen, conflicts, occupied):
    """Invert the 'one register late' case of global.c:find_reg.

    Suppose a clique receives r4,r5,r6,r7 but wants r5,r6,r7,r4. Besides
    ranking the last value first, an earlier local can occupy r4 until the
    last value runs out of low registers. Bound this model to a complete
    suffix of the low saved bank and one otherwise unused physical register.
    Global rank uses log2(refs); local eviction compares *plain* density.
    """
    for last, first in decisions(values, seen, conflicts):
        h = first.hard
        if last.block is not None or last.hard != 7 or not 4 <= h < 7 or h in occupied:
            continue
        group = [x for p, x in values.items() if x.block is None and h <= x.hard <= 7
                 and first.rank <= x.rank <= last.rank
                 and set(seen.get(p, ())) == {h if x.hard == 7 else x.hard + 1}]
        group.sort(key=lambda x: x.rank)
        if [x.hard for x in group] != list(range(h, 8)):
            continue
        if not all(a.overlaps(b, conflicts) for a, b in combinations(group, 2)):
            continue
        for v in values.values():
            if (v.block is None and 8 <= v.hard <= 12 and v.rank > last.rank and not v.calls
                    and h not in conflicts.get(v.pseudo, ((), ()))[1]
                    and 0 < v.refs * last.live < last.refs * v.live
                    and all(v.overlaps(x, conflicts) for x in group)):
                yield v, last, h


def priority(refs, span):
    """Integer cast of the global and local single-word double expression."""
    return int(((refs.bit_length() - 1) * refs / span) * 10000)


def minimum(test, maximum=None):
    """Least positive integer satisfying a monotone test, or None within the bound."""
    lo, hi = 0, 1
    while not test(hi):
        if maximum is not None and hi >= maximum:
            return None
        hi *= 2
        if maximum is not None:
            hi = min(hi, maximum)
    while lo + 1 < hi:
        mid = (lo + hi) // 2
        if test(mid):
            hi = mid
        else:
            lo = mid
    return hi


def limits(contender, occupant):
    """Strict integer thresholds for fixed refs and for fixed lifetime.

    Compute the int cast of the same double expression used by agbcc.
    A local instruction occupies two slots. Do not promise that a tie
    will break in our favor (in particular for two or three quantities).
    """
    a, b = contender, occupant
    if any(v.live < 1 or v.refs < 1 or priority(v.refs, v.live) != v.priority for v in (a, b)):
        return {}
    step = 2 if a.block is not None else 1

    return {
        "add_refs": minimum(lambda d: priority(a.refs + d, a.live) > b.priority),
        "shorten": minimum(lambda n: priority(a.refs, a.live - n * step) > b.priority,
                           (a.live - 1) // step) if a.live > step else None,
        "extend_other": minimum(lambda n: priority(b.refs, b.live + n * step) < a.priority)
                        if a.priority else None,
    }


def tie_limits(v, delta):
    """Smallest integer changes reaching or crossing an adjacent priority tie."""
    threshold = v.priority + delta
    if v.refs < 1 or v.live < 1 or priority(v.refs, v.live) != v.priority or threshold <= 0:
        return {}
    if delta > 0:
        refs = minimum(lambda n: priority(v.refs + n, v.live) >= threshold)
        steps = minimum(lambda n: priority(v.refs, v.live - 2 * n) >= threshold,
                        (v.live - 1) // 2) if v.live > 2 else None
        return {"refs": refs, "insns": -steps if steps else None}
    refs = minimum(lambda n: priority(v.refs - n, v.live) <= threshold, v.refs - 1)
    return {"refs": -refs, "insns": minimum(lambda n: priority(v.refs, v.live + 2 * n) <= threshold)}


def three_way(qtys, values, seen):
    """A single entrant wants the same register as two disjoint local quantities."""
    p, q, r = (qtys[i][0] for i in range(3))
    if not all(x in values for x in (p, q, r)):
        return False
    first, second, last = values[p], values[q], values[r]
    return (first.block is not None and first.hard != second.hard == last.hard
            and first.overlaps(second, {}) and first.overlaps(last, {}) and not second.overlaps(last, {})
            and set(seen.get(p, ())) == {second.hard}
            and set(seen.get(q, ())) == set(seen.get(r, ())) == {first.hard})


def local_ties(scope, draft, func, exact, links, trials):
    """Invert the two comparisons in the three-quantity sort together."""
    handled = set()
    for block, qtys in draft.quantities.items():
        ties = scope.small_sort_ties(qtys)
        if not ties or not three_way(qtys, draft.values, draft.seen):
            continue
        heads = [qtys[i][0] for i in range(3)]
        order = " < ".join(f"p{p} {draft.values[p].priority}" for p in heads)
        print(f"  Three local quantities in block {block}  {order}")
        print(f"    Either adjacent tie puts p{heads[0]} first by the hand sort (fact 38).")
        handled.add(block)
        for p, delta in ties:
            result = replay(scope, draft.source, func, draft.wd, "AGBCC_PRI", f"{p}:{delta:+d}")
            limits = tie_limits(draft.values[p], delta)
            changes = " or ".join(f"{n:+d} {key.rstrip('s') if abs(n) == 1 else key}"
                                  for key, n in limits.items() if n)
            trials.append(dict(kind="tie", block=block, heads=heads, pseudo=p, delta=delta,
                               limits=limits, result=result))
            print(f"    p{p} {delta:+d}  {result['verdict']}  {changes}")
        if exact and all(p in links for p in heads):
            mapped = [exact.values[links[p]] for p in heads]
            q = exact.quantities.get(mapped[0].block, {})
            if (sorted(q) == [0, 1, 2] and not any(v[3] for v in q.values())
                    and [q[i][0] for i in range(3)] == [v.pseudo for v in mapped]):
                pri = [v.priority for v in mapped]
                order, _ = scope.small_sort_order(pri)
                print(f"    Exact source priorities {pri} allocate in quantity order {order}.")
                for trial in trials[-len(ties):]:
                    trial["reference"] = {"priorities": pri, "order": order}
                for p, v in zip(heads, mapped):
                    original = draft.values[p]
                    if (original.refs, original.live) != (v.refs, v.live):
                        print(f"      p{p} {original.refs}/{original.live} here, p{v.pseudo} {v.refs}/{v.live} there")
    return handled


def address_pairs(value, ram):
    """Distinct EWRAM symbol starts whose sum is VALUE."""
    return [(a, value - a) for a in sorted(ram)
            if 0x02000000 <= a < value - a < 0x02040000 and value - a in ram]


def cancelled_base(scope, wd, src, reg):
    """Find an explicit (base + index) - base feeding an EWRAM access in flow.

    A vestigial sum of two RAM addresses may have come from heap-capacity
    arithmetic. Require a straight-line dependency and a unique symbolic
    decomposition. This is a clue about source structure, never a proof.
    """
    r = r"\(reg(?:/\w)*:SI (\d+)\)"
    const = re.compile(r"\(set " + r + r" \(const_int (\d+)\)\)")
    op = re.compile(r"\(set " + r + r" \((plus|minus):SI " + r +
                    r" (?:\(const_int (\d+)\)|" + r + r")\)\)")
    definitions = [(uid, int(m[2])) for uid, _, rtl in scope.insn_list(wd, "flow")
                   if (m := const.match(rtl)) and int(m[1]) == reg]
    if len(definitions) != 1:
        return
    origin, value = definitions[0]
    with (Path(scope.ROOT) / "symbols/ram.csv").open() as stream:
        ram = {int(row["addr"], 16): row["name"] for row in csv.DictReader(stream)}
    pairs = address_pairs(value, ram)
    if len(pairs) != 1:
        return
    a, b = pairs[0]
    for _, insns, *_ in scope.flow_blocks(wd):
        index, offset = set(), set()
        for uid, _, rtl in insns:
            m = op.search(rtl)
            if not m:
                if dest := re.search(r"\(set " + r, rtl):
                    index.discard(int(dest[1]))
                    offset.discard(int(dest[1]))
                continue
            dest, kind, left, k, right = m.groups()
            dest, left = int(dest), int(left)
            right = int(right) if right else None
            if kind == "plus" and left in offset and k and int(k) in ram:
                table = int(k)
                return dict(value=f"0x{value:08X}", symbols=[ram[a], ram[b]], table=ram[table],
                            offset=table - b, origin=origin, use=uid,
                            statement=scope.source_statement(wd, src, origin)[1])
            difference = kind == "minus" and right == reg and left in index
            index.discard(dest)
            offset.discard(dest)
            if kind == "plus" and reg in (left, right):
                index.add(dest)
            if difference:
                offset.add(dest)


def witnesses(scope, wd, a, b, points, rtl):
    """Instructions counted on only one side of a race that then disappear.

    A vanished instruction is a possible source lever, not a guaranteed
    removable instruction. Omitting one before both values die would
    shorten both spans. Exclude those shared slots.
    """
    if a.block is not None:
        slots = points[a.block]
        def span(v):
            return {uid for k, uid in slots.items() if v.start < k < v.start + v.live}
        after = {u for u, _, _ in scope.insn_list(wd, "greg")}
    else:
        def span(v):
            return {uid for uid, _ in scope.live_insns(wd, v.pseudo)}
        after = set(rtl)
    left, right = span(a), span(b)
    if a.block is None and (len(left) != a.live or len(right) != b.live):
        return {}
    return {"only_contender": sorted(left - right - after), "only_occupant": sorted(right - left - after)}


def reload_adds(rtl, greg, hard):
    """Find the reload-only copy feeding a Thumb destructive add-immediate.

    Require the same add uid before and after reload, the exact physical
    source and destination, and a unique pseudo/immediate triple. Pass
    pseudos to regmove since -g changes uid numbering on the plain replay.
    """
    reg = r"\(reg(?:/\w)*:SI (\d+)(?: r\d+)?\)"
    add = re.compile(r"\(set " + reg + r" \(plus:SI " + reg + r" \(const_int (-?\d+)\)\)\)")
    copy = re.compile(r"\(set " + reg + " " + reg + r"\)")
    before, counts = {}, defaultdict(int)
    for uid, r in rtl.items():
        if match := add.fullmatch(r):
            triple = tuple(map(int, match.groups()))
            before[uid] = triple
            counts[triple] += 1
    for (new, _, r), (uid, _, op) in zip(greg, greg[1:]):
        if new in rtl or uid not in before or counts[before[uid]] != 1:
            continue
        d, x, k = before[uid]
        h, j = hard.get(d), hard.get(x)
        if (min(d, x) < 16 or not 7 < abs(k) <= 255 or h == j
                or h not in range(8) or j not in range(8)):
            continue
        c, a = copy.fullmatch(r), add.fullmatch(op)
        if c and a and tuple(map(int, c.groups())) == (h, j) and tuple(map(int, a.groups())) == (h, h, k):
            yield uid, new, d, x, k


def constant_args(rtl):
    """Literal final call arguments preceded by the earlier argument copies."""
    assign = re.compile(r"\(set \(reg:SI ([1-3]) r\1\) \(const_int (-?\d+)\)\)")
    move = re.compile(r"\(set \(reg:SI ([0-2]) r\1\) \(reg(?:/\w)*:SI (\d+)\)\)")
    rows = list(rtl.items())
    candidates = defaultdict(list)
    for i, ((uid, op), (_, after)) in enumerate(zip(rows, rows[1:])):
        m = assign.fullmatch(op)
        if not m or "(call " not in after:
            continue
        h, k = map(int, m.groups())
        prior = [move.fullmatch(r) for _, r in rows[max(0, i - h):i]]
        if len(prior) == h and all(x and int(x[1]) == j for j, x in enumerate(prior)):
            candidates[int(prior[-1][2]), h, k].append((uid, rows[i - h][0]))
    for key, locations in candidates.items():
        if len(locations) == 1:
            yield (*locations[0], *key)


def earlier_local(points, a, b, uid):
    """Would one earlier instruction slot before UID strictly invert the order?"""
    if a.block is None or priority(b.refs, b.live + 2) >= a.priority:
        return
    for slot, u in points[b.block].items():
        if (u == uid and b.start < slot <= b.start + b.live
                and not a.start < slot <= a.start + a.live):
            return b.pseudo, b.refs, b.live + 2


def earlier_copy(draft, a, b, uid, dest, source):
    """Predict whether moving a copy before allocation can reverse a race.

    Local instruction slots lengthen every span containing the insertion.
    Global regmove instead updates the counters of the participants. Model
    only the destination's own single, unweighted definition in that case.
    """
    d, x = draft.owners.get(dest), draft.owners.get(source)
    if None in (d, x) or x in (a.pseudo, b.pseudo):
        return
    if a.block is None:
        sets = [(u, w) for u, w, op in draft.refs.get(dest, ()) if op == "set"]
        if dest == d == a.pseudo and sets == [(uid, 1)] and priority(a.refs + 2, a.live + 1) > b.priority:
            return a.pseudo, a.refs + 2, a.live + 1
        return
    if d not in (a.pseudo, b.pseudo):
        return earlier_local(draft.points, a, b, uid)


def repaired_bytes(before, after, target):
    """Strict byte repairs. A length change or a single collateral change vetoes the result."""
    if len(before) != len(after) or len(before) != len(target):
        return []
    fixed = []
    for i, (x, y, z) in enumerate(zip(before, after, target)):
        if x != y:
            if y != z:
                return []
            fixed.append(i)
    return fixed


def observed_swaps(swaps, records):
    """Check that each contender passed its opponent and they exchanged hard registers."""
    result = []
    for a, b, delta in swaps:
        x, y = records.get(a.pseudo), records.get(b.pseudo)
        if not x or not y or (x[2], y[2]) != (a.priority + delta, b.priority) or x[2] <= y[2]:
            return []
        if a.block is None:
            if x[0] != "G" or y[0] != "G" or x[1] >= y[1]:
                return []
        elif x[:2] != ("L", a.block) or y[:2] != ("L", a.block):
            return []
        if (x[-1], y[-1]) != (b.hard, a.hard):
            return []
        result.append(dict(contender=a.pseudo, occupant=b.pseudo, delta=delta,
                           priorities=[x[2], y[2]], hard=[x[-1], y[-1]]))
    return result


def complementary(trials):
    """At most one paired replay, only for disjoint, exhaustive repairs by different owners."""
    if any(t["result"].get("mismatch") == 0 for t in trials if "result" in t):
        return
    partial = [t for t in trials if t["kind"] == "priority" and t["result"].get("fixed")]
    for a, b in combinations(partial, 2):
        x, y = a["result"], b["result"]
        if len({a["contender"], a["occupant"], b["contender"], b["occupant"]}) != 4:
            continue
        if (x["mismatch"] == len(y["fixed"]) and y["mismatch"] == len(x["fixed"])
                and set(x["fixed"]).isdisjoint(y["fixed"])):
            return a, b


def replay(scope, src, func, wd, knob, setting, expected=None, copy=None, chain=None, *,
           swaps=(), before=None, split=None, boundary=None, canon=None, locate=None, equiv=None, retry=None):
    """Recompute real target bytes without -g. Do not overwrite the baseline dumps."""
    with TemporaryDirectory(dir=wd) as folder:
        path = Path(folder) / "names.txt"
        result = scope.fast_compile(src, func, {knob: setting, "AGBCC_DUMPPRI": str(path)}, plain=True)
        if result is None or not path.is_file():
            return {"verdict": "no replay available"}
        data, addr, _ = result
        size = scope.inventory()[2][scope.rom_name(src, func)]
        target = scope.rom_bytes()[scope.off(addr):scope.off(addr) + size]
        mismatch = abs(len(data) - size) + sum(x != y for x, y in zip(data, target))
        evidence = {"verdict": f"{mismatch} bytes differ" if mismatch else f"exact ({size} bytes)",
                    "knob": f"{knob}={setting}", "mismatch": mismatch}
        if swaps:
            observed = observed_swaps(swaps, scope.alloc_records(folder, func))
            if len(swaps) > 1 and not observed:
                return {"verdict": "combined swaps not confirmed", "knob": evidence["knob"]}
            if observed:
                evidence["swaps"] = observed
                if mismatch and before is not None:
                    evidence["fixed"] = repaired_bytes(before, data, target)
        if boundary:
            import call_use
            lines = path.read_text().splitlines()
            if not call_use.confirm(lines, setting, scope.alloc_records(folder, func), boundary):
                return {"verdict": "call use not confirmed", "knob": evidence["knob"]}
            if before is not None:
                evidence["restores_draft"] = data == before
        if split:
            import field_split
            name, address, base = split
            observed = field_split.confirm(scope, folder, name, path.read_text().splitlines(), address, base)
            if not observed:
                return {"verdict": "field split not confirmed", "knob": evidence["knob"]}
            evidence["split"] = observed
        if locate:
            import field_split
            name, trace = locate
            uid = field_split.plain_copy(path.read_text().splitlines(), name, trace)
            if uid is None or data != before:
                return {"verdict": "plain copy not confirmed", "knob": evidence["knob"]}
            evidence["uid"] = uid
            evidence["verdict"] = "same copy in plain build"
        if canon:
            import field_split
            name, address, base, path_event, mask = canon
            records = field_split.extended(path.read_text().splitlines(), name, path_event, mask)
            if not records:
                return {"verdict": "no boundary crossed", "knob": evidence["knob"]}
            evidence["passes"] = records
            placed = field_split.placement(scope, folder, name, address, base, path_event["new"])
            if placed:
                evidence["split"] = placed
            elif not mismatch:
                return {"verdict": "split not confirmed", "knob": evidence["knob"]}
        if chain:
            import priority_chain
            group, delta = chain
            records = scope.alloc_records(folder, func, global_order=True)
            if not (order := priority_chain.order_after(group, records, delta)):
                return {"verdict": "priority control not confirmed", "knob": evidence["knob"]}
            evidence["order"] = order
        if equiv:
            import equiv_origin
            record = scope.alloc_records(folder, func, global_order=True).get(equiv[0].pseudo)
            if not equiv_origin.confirmed(record, *equiv[:-1]):
                return {"verdict": "predicted equivalence change not confirmed", "knob": evidence["knob"]}
            evidence["allocation"] = record
            takeover = scope.local_takeovers(folder, func).get((equiv[0].pseudo, equiv[1]))
            if takeover and takeover[0]:
                evidence["takeover"] = takeover
            elif equiv[-1]:
                return {"verdict": "local displacement not confirmed", "knob": evidence["knob"]}
            if retry:
                view = scope.find_reg_view(folder, func)
                records = scope.alloc_records(folder, func, global_order=True)
                if not equiv_origin.confirm_retry(view, records, equiv[0], *retry):
                    return {"verdict": "changed retry order not confirmed", "knob": evidence["knob"]}
                evidence["retry"] = records[retry[0].pseudo]
        if expected is not None:
            victim, last, h = expected
            name = scope.dump_func(wd, func)
            marker = f"T {name} {victim} {h}"
            comparison, evicted = scope.local_takeovers(folder, name).get((last, h), (None, []))
            if marker not in path.read_text().splitlines() or not comparison or victim not in evicted:
                return {"verdict": "predicted eviction did not occur", "knob": evidence["knob"]}
            evidence["comparison"] = comparison
        if copy:
            marker, (p, refs, live) = copy
            rec = scope.alloc_records(folder, func).get(p)
            actual = (rec[5], rec[4] - rec[3]) if rec and rec[0] == "L" else rec and rec[3:5]
            if marker not in path.read_text().splitlines() or actual != (refs, live):
                return {"verdict": "predicted copy effect did not occur", "knob": evidence["knob"]}
        return evidence


def source_label(scope, wd, src, value, formals, refs, rtl):
    """Label anonymous addresses by the actual defining statement."""
    if value.pseudo in formals:
        return formals[value.pseudo][0]
    defs = [uid for uid, _, op in refs if op == "set"]
    if len(defs) == 1:
        uid = defs[0]
        loc, text = scope.source_statement(wd, src, uid)
        if text:
            kind = "address" if "(plus:SI " in rtl.get(uid, "") and any(
                f"(reg:SI {value.pseudo})" in insn and "(mem" in insn for insn in rtl.values()) else "set"
            return f"{kind} at {loc}  {text[:96]}"
    return "(unnamed)"


@dataclass
class Snapshot:
    source: str
    wd: str
    info: dict
    values: dict
    seen: dict
    operands: dict
    refs: dict
    names: dict
    owners: dict
    occupied: set
    points: dict
    rtl: dict
    evictions: list
    quantities: dict
    transfers: dict
    rows: list
    unplaced: dict

    def label(self, p):
        return f"p{p} {self.names.get(p, '(unnamed)')}"


def capture(scope, src, func, reference=False):
    diff, info = scope.score(src, func, {"AGBCC_INVERSE": "1", "AGBCC_LOOP_TRACE": "1",
                                         "CSE_PATH": "1", "CSE_PATHS": "1"}, full=True, keep_bytes=not reference)
    wd = info["wd"]
    if info.get("g_differs"):
        raise SystemExit(f"{src} has different -g and plain bytes. Cannot map register demands.")
    if reference and diff:
        raise SystemExit(f"{src} must already match the ROM to be a reference.")
    name = scope.dump_func(wd, func)
    with (Path(wd) / "stderr.txt").open() as stream:
        members, points, formals, references = bindings(stream, name)
    if not points:
        raise SystemExit("No inverse trace. Rebuild scope's diagnostic compiler with tools/scope/build_agbcc.sh.")
    insns = scope.insn_list(wd, "lreg")
    rtl = {uid: r for uid, _, r in insns}
    hard = scope.hard_of(wd)
    owners, values, occupied, unplaced = allocations(scope, wd, func, members, scope.register_widths(insns), hard)
    rows = []
    if diff:
        rows = json.loads((Path(wd) / "diff.json").read_text())
    elif reference:
        target = scope.rom_name(src, func)
        _, addresses, sizes = scope.inventory()
        addr = addresses[target]
        data = scope.rom_bytes()[scope.off(addr):scope.off(addr) + sizes[target]]
        ranges = info.get("data")
        if ranges is None:
            ranges = scope.mapping_ranges(str(Path(wd) / "u.o"), info["obj_offset"], len(data))
        lines = scope.decode(data, addr, ranges)
        ann = scope.draft_annotations(wd, info["obj_name"], lines, info["obj_offset"], info.get("lines"), ranges)
        rows = [{"rom_addr": f"{addr+row[0]:08X}", "uid": ann.get(row[0], {}).get("uid"),
                 "rom": row[2], "draft": row[2]} for row in lines]
    operands, refs = {}, defaultdict(list)
    for p, counts in references.items():
        if p in owners:
            refs[owners[p]].extend(counts)
    transfers = high_transfers(scope, rtl, scope.insn_list(wd, "greg"), hard, owners)
    seen = observations(scope, rows, rtl, hard, owners, operands, transfers)
    names = dict(scope.pseudo_names(wd, func))
    for p, args in formals.items():
        if p in owners:
            names.setdefault(owners[p], args[0])
    for p, wants in seen.items():
        if p not in names and (len(wants) > 1 or values[p].hard not in wants):
            names[p] = source_label(scope, wd, src, values[p], formals, refs[p], rtl)
    evictions = [dict(pseudo=p, hard=h, victims=victims, comparison=cmp)
                 for (p, h), (cmp, victims) in scope.local_takeovers(wd, func).items() if cmp]
    return Snapshot(src, wd, info, values, seen, operands, refs, names, owners, occupied, points, rtl, evictions,
                    scope.small_sort_quantities(wd, func), transfers, rows, unplaced)


def correspondence(draft, exact):
    """A one-to-one owner mapping by aligned ROM address *and operand index*.

    Never use pseudo numbers or spellings to transfer evidence between
    compiles. Suppress any owners with a split or merge in the observed uses.
    """
    forward, backward = defaultdict(set), defaultdict(set)
    for key, p in draft.items():
        if key in exact:
            q = exact[key]
            forward[p].add(q)
            backward[q].add(p)
    return {p: q for p, qs in forward.items() if len(qs) == 1 for q in qs if len(backward[q]) == 1}


def explain_change(draft, exact, links, a, b):
    """Which single factor from the exact source would actually invert this pair?"""
    if a.pseudo not in links or b.pseudo not in links:
        return
    x, y = exact.values[links[a.pseudo]], exact.values[links[b.pseudo]]
    if any(v.live <= 0 or v.refs <= 0 or v.priority != priority(v.refs, v.live)
           or (v.block is None) != (a.block is None) for v in (a, b, x, y)):
        return
    factors = []
    for key in ("refs", "live"):
        u, v = replace(a, **{key: getattr(x, key)}), replace(b, **{key: getattr(y, key)})
        if priority(u.refs, u.live) > priority(v.refs, v.live):
            factors.append(key)
    print(f"    Exact source  p{x.pseudo} {x.refs}/{x.live} vs p{y.pseudo} {y.refs}/{y.live}")
    if factors:
        print("    Sufficient to reverse priority  " + " or ".join(factors))
    elif x.priority <= y.priority:
        print("    Exact source also has the lower priority. Check other allocation mechanisms.")
    changes = []
    for u, v in ((a, x), (b, y)):
        left, right = draft.refs.get(u.pseudo, ()), exact.refs.get(v.pseudo, ())
        if u.refs == v.refs or sum(r[1] for r in left) != u.refs or sum(r[1] for r in right) != v.refs:
            continue
        reason = "reference count" if len(left) != len(right) else "reference weights"
        print(f"    p{u.pseudo} {reason}  {len(left)} events ({u.refs} weighted) here,"
              f" {len(right)} ({v.refs} weighted) in exact source")
        changes.append(dict(pseudo=u.pseudo, reason=reason, draft=left, exact=right))
    return dict(contender=vars(x), occupant=vars(y), sufficient=factors, changes=changes)


def run(scope, src, func, env, against=None):
    """Observe the whole function. Replay a distinct decision only once."""
    if scope.resolve_knobs(src, func, env):
        raise SystemExit("inverse needs an unmodified baseline. Remove AGBCC_* and CSE_* trial settings.")
    output = Path(scope.workdir(func)) / "inverse.json"
    output.unlink(missing_ok=True)
    # Capture the reference first. The user's draft keeps all its ordinary
    # why/uses/life dumps intact after the command.
    import call_use
    exact = capture(scope, against, func, reference=True) if against else None
    guards = call_use.guarded(scope, exact) if exact else {}
    draft = capture(scope, src, func)
    wd, info, label = draft.wd, draft.info, draft.label
    name = scope.dump_func(wd, func)
    values, seen = draft.values, draft.seen
    links = correspondence(draft.operands, exact.operands) if exact else {}
    conflicts = scope.conflicts(wd)
    trials = []
    report = dict(function=func, source=src, baseline=info["counts"], shape=info["shape"],
                  values={p: vars(value) for p, value in values.items()}, observations=seen,
                  references=draft.refs, names=draft.names, owners=draft.owners, trials=trials,
                  transfers=draft.transfers, evictions=draft.evictions, against=against, correspondence=links)
    print(f"{func}  {info['counts']}  shape {info['shape']}")
    if info["counts"] != "MATCH":
        import equiv_origin
        import layout_probe
        confirmed = equiv_origin.diagnose(scope, draft, func, conflicts, trials, replay, priority,
                                          displaced(scope, draft, func))
        layout = layout_probe.diagnose(scope, draft, func)
        if layout:
            layout_probe.display(layout)
            trials.append(layout)
        if confirmed or (layout and info["shape"]):
            output.write_text(json.dumps(report, indent=2) + "\n")
            print(f"  Validate the C change with tools/check.py.  {output.relative_to(scope.ROOT)}")
            return 0
    if info["shape"] and info["counts"] != "MATCH":
        import cse_reuse
        import field_address
        import loop_stride
        import pre_shift
        import pre_fold
        for mechanism in (pre_shift, pre_fold, field_address, loop_stride, cse_reuse):
            if evidence := mechanism.diagnose(scope, src, func, wd, draft.rows):
                trials.append(evidence)
                mechanism.display(evidence)
                output.write_text(json.dumps(report, indent=2) + "\n")
                print(f"  Validate the C change with tools/check.py.  {output.relative_to(scope.ROOT)}")
                return 0
    for sample in (draft, exact):
        if not sample:
            continue
        for event in sample.evictions:
            p, h, cmp = event["pseudo"], event["hard"], event["comparison"]
            for v in event["victims"]:
                which = "exact source" if sample is exact else "observed"
                print(f"  {which} eviction  {sample.label(p)} took {scope.rname(h)} from {sample.label(v)}"
                      f"  ({cmp[0]}/{cmp[1]} < {cmp[2]}/{cmp[3]} refs/live)")
    for p, wants in seen.items():
        if p not in values:
            continue
        v = values[p]
        if len(wants) > 1:
            need = ", ".join(f"{scope.rname(h)} at {uids[0]}" for h, uids in wants.items())
            print(f"  inconsistent  {label(p)} needs {need}. Inspect input/result ties or reloads.")
        elif v.hard not in wants:
            how = "global" if v.block is None else f"block {v.block}"
            print(f"  {scope.rname(v.hard)} -> {scope.rname(next(iter(wants)))}  {label(p)}"
                  f"  {how} {v.refs}/{v.live} priority {v.priority}")
    if info["shape"]:
        print("  Instruction shapes differ. Register evidence is provisional. Check instruction order first.")
        if moves := sorted(set(draft.transfers).intersection(
                u for choices in seen.values() for group in choices.values() for u in group)):
            print("  Shape counts high registers. Reload copies bound to adjacent instructions  " +
                  ", ".join(f"{u} to {draft.transfers[u][2]}" for u in moves[:8]))
    for v, last, h in reservations(values, seen, conflicts, draft.occupied):
        result = replay(scope, src, func, wd, "AGBCC_TRYLOCAL", f"{v.pseudo}:{h}:{name}", (v.pseudo, last.pseudo, h))
        clue = cancelled_base(scope, wd, src, v.pseudo)
        trials.append(dict(kind="local", victim=v.pseudo, last=last.pseudo, hard=h, result=result, clue=clue))
        print(f"  local first  {label(v.pseudo)} in {scope.rname(h)}, then p{last.pseudo}"
              f"  {v.refs}/{v.live} < {last.refs}/{last.live}  {result['verdict']}")
        if result.get("mismatch") == 0:
            print("    Try computing this value separately at each use so the earlier value stays local.")
        if clue:
            print(f"    {clue['statement']}  {clue['value']} cancels in flow. One RAM sum fits"
                  f"  {' + '.join(clue['symbols'])}. {clue['table']} is at offset {clue['offset']:+#x}.")
            if clue["table"] == "gRandomTable" and "gHeapHead" in clue["symbols"]:
                print("    Check the EWRAM layout and Random_NextSample() for each draw.")
    locations = scope.uid_locations(wd) if seen else {}
    copies = list(reload_adds(draft.rtl, scope.insn_list(wd, "greg"), scope.hard_of(wd))) if seen else []
    args = list(constant_args(draft.rtl)) if seen else []
    import field_split
    import priority_chain
    solved = priority_chain.diagnose(scope, draft, func, conflicts, trials, replay, priority)
    measured = {(t["group"][0], t["delta"]): t for t in trials if t["kind"] == "cycle"}
    handled = local_ties(scope, draft, func, exact, links, trials)
    for a, b in decisions(values, seen, conflicts):
        if a.block in handled or tuple(sorted((a.pseudo, b.pseudo))) in solved:
            continue
        delta = max(1, b.priority - a.priority + 1)
        entry = measured.get((a.pseudo, delta))
        if entry is None:
            # A reciprocal pair can account for a subset of a larger discrepancy.
            swaps = [(a, b, delta)] if not info["shape"] and set(seen[b.pseudo]) == {a.hard} else []
            result = replay(scope, src, func, wd, "AGBCC_PRI", f"{a.pseudo}:+{delta}",
                            swaps=swaps, before=info.get("code"))
            entry = dict(kind="priority", result=result)
            trials.append(entry)
        thresholds = limits(a, b)
        hidden = witnesses(scope, wd, a, b, draft.points, draft.rtl)
        entry.update(contender=a.pseudo, occupant=b.pseudo, limits=thresholds, hidden=hidden)
        print(f"  priority  p{a.pseudo} before p{b.pseudo}  +{delta}  {entry['result']['verdict']}")
        if exact:
            entry["reference"] = explain_change(draft, exact, links, a, b)
        if thresholds:
            alternatives = [f"p{a.pseudo} +{thresholds['add_refs']} weighted refs"]
            for v, key, sign in ((a, "shorten", "-"), (b, "extend_other", "+")):
                if thresholds[key]:
                    alternatives.append(f"p{v.pseudo} {sign}{thresholds[key]} insns")
            print("    Strict crossing with everything else held fixed  " + " or ".join(alternatives))
        for side, v in (("only_contender", a), ("only_occupant", b)):
            if not hidden.get(side):
                continue
            first = hidden[side][:4]
            lines = [f"{u}@{locations.get(u, (None, '?'))[1]}" for u in first]
            print(f"    Counted only inside p{v.pseudo}, then gone (uid@line)  " + ", ".join(lines))
        reproduced = False
        for trial in call_use.diagnose(scope, draft, func, name, a, b, replay, priority, exact, guards, links):
            trials.append(trial)
            if trial.get("reverse", {}).get("restores_draft"):
                reproduced = True
                break
        if reproduced:
            continue
        if split := field_split.diagnose(scope, draft, func, name, a, b, replay):
            trials.append(split)
        for uid, new, d, x, k in copies:
            predicted = earlier_copy(draft, a, b, uid, d, x)
            if not thresholds or not predicted:
                continue
            marker = f"Q {name} {d} {x} {k}"
            result = replay(scope, src, func, wd, "AGBCC_TRYCOPY", f"{d}:{x}:{k}:{name}",
                            copy=(marker, predicted))
            p, refs, live = predicted
            loc, statement = scope.source_statement(wd, src, uid)
            if not statement.strip("{}") and d in draft.names:
                loc, statement = "formal", draft.names[d]
            trials.append(dict(kind="copy", contender=a.pseudo, occupant=b.pseudo, operation=uid,
                               copy=new, predicted=predicted, result=result, location=loc, statement=statement))
            print(f"    Reload copy {new} before add {uid}  p{d} = p{x} {k:+#x}  {result['verdict']}")
            print(f"      Earlier copy predicts p{p} {refs}/{live} priority {priority(refs, live)}  {loc}  {statement[:90]}")
        for uid, start, prev, h, k in args:
            predicted = earlier_local(draft.points, a, b, start) if thresholds else None
            if not predicted:
                continue
            marker = f"A {name} {prev} {h} {k}"
            result = replay(scope, src, func, wd, "AGBCC_TRYARG", f"{prev}:{h}:{k}:{name}",
                            copy=(marker, predicted))
            loc, statement = scope.source_statement(wd, src, uid)
            trials.append(dict(kind="argument", contender=a.pseudo, occupant=b.pseudo, operation=uid,
                               hard=h, constant=k, predicted=predicted, result=result, location=loc, statement=statement))
            print(f"    Argument r{h} = {k:#x} at {uid} if folded after CSE  {result['verdict']}")
            print(f"      Look for a computed argument whose last copy disappears at reload.  {loc}  {statement[:90]}")
    if pair := complementary(trials):
        swaps = [(values[t["contender"]], values[t["occupant"]], t["result"]["swaps"][0]["delta"])
                 for t in pair]
        setting = ",".join(f"{a.pseudo}:+{delta}" for a, _, delta in swaps)
        fixed = [len(t["result"]["fixed"]) for t in pair]
        result = replay(scope, src, func, wd, "AGBCC_PRI", setting, swaps=swaps)
        trials.append(dict(kind="disjoint", fixed=fixed, result=result))
        print("  Disjoint repairs  " + " + ".join(f"p{t['contender']} before p{t['occupant']} ({n} bytes)"
                                                for t, n in zip(pair, fixed)) + f"  {result['verdict']}")
    if info["counts"] != "MATCH" and not trials:
        print("  No supported one-step reversal. Check ties, reloads or changed instruction shape.")
    output.write_text(json.dumps(report, indent=2) + "\n")
    replays = len(trials) + sum("reverse" in trial for trial in trials)
    replays += sum(len(trial.get("canonical", {}).get("tests", {})) for trial in trials)
    print(f"  {replays} diagnostic replay(s). Validate any C change with tools/check.py.  {output.relative_to(scope.ROOT)}")
    return 0

"""Trace a stack-slot permutation to the cost of a different inline setter.

Use only the physical bijection, every spilled PRE address in the function,
and measured bucket order. A shift has no effect on the RTL identities.
Test the predicted source edit separately and reverse the hash shift there.
"""
from pathlib import Path
from tempfile import TemporaryDirectory


def fields(scope, slots, pair, table):
    """PRE field addresses in ROM slot order. All moved slots must be modeled."""
    if not pair or set(pair) != set(pair.values()) or not table:
        return
    t = table["T"]
    addresses = []
    for rom, offset in sorted(pair.items()):
        pseudo, width, rank, hard = slots.get(offset, (None,) * 4)
        index = table["reaching"].get(pseudo)
        if width == 4 and rank > 0 and hard < 0 and index in table["entries"]:
            bucket, insn = table["entries"][index]
            addr = scope.pre_plus_const(insn)
            if addr and addr[1] >= 0 and scope.pre_raw_hash(*addr) % t == bucket:
                addresses.append((addr[0], addr[1], index, bucket, rom, offset))
                continue
        if rom != offset:
            return
    if len({v[2] for v in addresses}) != len(addresses):
        return
    # Require the draft's own physical order to follow the hash table.
    def key(v):
        return v[3], v[2]

    if (sorted(addresses, key=key) == sorted(addresses, key=lambda v: v[5])
            and sorted(addresses, key=key) != addresses):
        return addresses


def ordered(addresses, t, start, delta):
    prev = (-1, -1)
    for base, _, index, bucket, _, _ in addresses:
        item = (bucket + (delta if base >= start else 0)) % t, index
        if item <= prev:
            return False
        prev = item
    return True


def boundaries(addresses, t, start):
    """Adjacent order can only change at a bucket wrap or a moving/fixed tie.
    Include both sides of each equality since the expression index breaks ties."""
    transitions = set()
    for i, (base, _, _, bucket, _, _) in enumerate(addresses):
        if base < start:
            continue
        transitions.add(-bucket % t)
        for j in (i - 1, i + 1):
            if 0 <= j < len(addresses) and addresses[j][0] < start:
                tie = (addresses[j][3] - bucket) % t
                transitions.update((tie, (tie + 1) % t))
    return sorted(transitions | {0, t})


def intervals(addresses, t, fixed):
    """All order-preserving suffix shifts within one period, as signed intervals."""
    bases = sorted({a[0] for a in addresses})
    for i, start in enumerate(bases):
        if start < 16 or any(base in fixed for base in bases[i:]):
            continue
        minimum = max(16, (bases[i - 1] + 1 if i else 16)) - start
        edges = boundaries(addresses, t, start)
        valid = []
        for lo, end in zip(edges, edges[1:]):
            if ordered(addresses, t, start, lo):
                if valid and valid[-1][1] == lo:
                    valid[-1] = valid[-1][0], end
                else:
                    valid.append((lo, end))
        for lo, end in valid:
            for step in (-t, 0):
                left, right = max(minimum, lo + step), end + step - 1
                if left <= right and not left <= 0 <= right:
                    yield start, left, right


def select(ranges, candidates):
    """Take one cost-supported substitution or the nearest boundary alone.
    Several different calls can produce the same delta. Do not search them."""
    plans = [(start, lo, hi, c) for c in candidates for start, lo, hi in ranges
             if lo <= c["delta"] <= hi]
    if plans:
        # Keep a consistent edit within one caller. Prefer fewer changed lines.
        start, lo, hi, candidate = min(plans, key=lambda x: (len(x[3]["edits"]), abs(x[3]["delta"]), x[0]))
        return start, lo, hi, candidate["delta"], candidate
    start, lo, hi = min(ranges, key=lambda x: min(abs(x[1]), abs(x[2])))
    return start, lo, hi, min((lo, hi), key=abs), None


def shifted(scope, addresses, table, start, delta):
    """Verify the post-edit indices, receivers, offsets and all bucket keys."""
    for base, offset, index, bucket, _, _ in addresses:
        if index not in table["reaching"].values():
            return False
        shift = delta if base >= start else 0
        got, insn = table["entries"][index]
        if got != (bucket + shift) % table["T"] or scope.pre_plus_const(insn) != (base + shift, offset):
            return False
    return True


def replay(scope, directory, src, func, name, start, delta, t):
    """Confirm the compiler actually used the selected prefix boundary."""
    path = Path(directory) / "shift.txt"
    path.unlink(missing_ok=True)
    env = {"AGBCC_GCSE_SHIFT": f"{start}:{delta}:{name}", "AGBCC_DUMPPRI": str(path)}
    result = scope.fast_compile(src, func, env, plain=True)
    if not result or not path.is_file():
        return
    for line in path.read_text().splitlines():
        if line.startswith(f"H {name} {start} {delta} {t} "):
            reg, offset, bucket = map(int, line.split()[5:])
            if reg >= start and scope.pre_raw_hash(reg + delta, offset) % t == bucket:
                return result[0]


def check_edit(scope, directory, src, func, name, candidate, addresses, n, t, ranges, target):
    """The chosen C change must reproduce the hash shift, in both directions."""
    import field_address

    body = (Path(scope.ROOT) / src).read_text()
    checked = field_address.exact_edit(scope, src, func, directory, candidate["edits"], body)
    if not checked:
        return
    trial, pre, code = checked
    if code != target:
        return
    _, rc, _ = scope._diagnostic_product(trial, func, {}, directory, pre,
                                         scope.source_group(trial, func), reusable=False)
    if rc or n != scope.gcse_input_insns(directory, func):
        return
    table = scope.pre_table(directory, func)
    if not table or table["T"] != t:
        return
    delta = candidate["delta"]
    hits = [start for start, lo, hi in ranges
            if lo <= delta <= hi and shifted(scope, addresses, table, start, delta)]
    if len(hits) != 1:
        return
    start = hits[0]
    original = scope.fast_compile(src, func, {}, plain=True)
    reverted = replay(scope, directory, trial, func, name, start + delta, -delta, t)
    if original and original[0] == reverted and reverted != target:
        return dict(**candidate, first=start, rollback=True)


def diagnose(scope, src, func, wd, rows):
    pair = scope.physical_frame_slot_pairs(rows)
    if not pair or all(r == d for r, d in pair.items()):
        return
    table = scope.pre_table(wd, func)
    addresses = fields(scope, scope.frame_slots(wd, func), pair, table)
    if not addresses:
        return
    n, t = scope.gcse_input_insns(wd, func), table["T"]
    if n is None or scope.pre_table_size(n) != t:
        return
    ranges = list(intervals(addresses, t, scope.parameter_pseudos(wd, func)))
    if not ranges:
        return
    import inline_effects

    name = scope.dump_func(wd, func)
    maxima, sites = inline_effects.trace((Path(wd) / "stderr.txt").read_text(), name, src)
    pre = (Path(wd) / "u.i").read_text()
    source = (Path(scope.ROOT) / src).read_text().splitlines()
    candidates = list(inline_effects.candidates(pre, source, maxima, sites))
    start, lo, hi, delta, candidate = select(ranges, candidates)
    entity = scope.rom_name(src, func)
    _, addrs, sizes = scope.inventory()
    begin, size = scope.off(addrs[entity]), sizes[entity]
    target = scope.rom_bytes()[begin:begin + size]
    with TemporaryDirectory(dir=wd) as directory:
        if replay(scope, directory, src, func, name, start, delta, t) != target:
            return
        repair = None
        if candidate:
            repair = check_edit(scope, directory, src, func, name, candidate, addresses, n, t, ranges, target)
    return dict(kind="pre_shift", n=n, table=t, addresses=addresses, ranges=ranges, first=start,
                delta=delta, interval=[lo, hi], matched=size, repair=repair,
                moved=sum(r != d for r, d in pair.items()))


def display(evidence):
    e = evidence
    lo, hi = e["interval"]
    print(f"  {e['moved']} stack slots permuted. {len(e['addresses'])} modeled PRE addresses."
          f"  N {e['n']}, T {e['table']}.")
    interval = f"{lo:+d}" if lo == hi else f"{lo:+d}..{hi:+d}"
    print(f"  A suffix shift of {interval} from p{e['first']} would put the slots in ROM order.")
    print(f"  Only changing the field-address hash inputs by {e['delta']:+d} matches {e['matched']} bytes.")
    if edit := e["repair"]:
        print(f"  {edit['caller']}  {edit['old']} to {edit['new']}."
              f" Saved inline pseudo limits {edit['before']} to {edit['after']}.")
        if edit["copies"] > 1:
            print(f"    {edit['copies']} inline copies in this function.")
        print(f"    Plain and debug C match. Measured shift {edit['delta']:+d} from p{edit['first']}."
              " Undoing only that hash shift reproduces the original draft bytes.")
        for line, _, text in edit["edits"]:
            print(f"    {line}  {text}")

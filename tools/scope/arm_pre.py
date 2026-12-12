"""Recover an ARM PRE register-order dependency from a single failing C draft.

A pair of conflicting, equally ranked global allocnos can trade hard registers
when PRE numbers their reaching pseudos the other way round. Follow real -dp
UIDs back to PRE insertions. Only propose a replay when that exchange explains
every differing ARM word. Recheck each conclusion in gcc_arm, never Thumb.
"""
import re

if __package__:
    from . import armdump, passdump
else:
    import armdump
    import passdump


def table(scope, sections):
    gcse = sections.get("gcse", "")
    if gcse.count("Expression hash table (") != 1:
        raise SystemExit("ARM preorder needs a single PRE expression table.")
    result = scope.parse_pre_table(gcse)
    if not result or not sections.get("addressof") or not sections.get("greg"):
        raise SystemExit("Missing ARM addressof, gcse or greg dump.")
    indices = list(result["reaching"].values())
    if any(i not in result["entries"] for i in indices) or len(set(indices)) != len(indices):
        raise SystemExit("Incomplete ARM expression table or ambiguous reaching register.")
    n = sum(kind.endswith("insn") for kind, *_ in passdump.items(sections.get("addressof", "")))
    if not n or scope.pre_table_size(n) != result["T"]:
        raise SystemExit("Pre-GCSE insn count does not predict the stock table. Refusing a size diagnosis.")
    result["N"] = n
    return result


def allocation(text):
    """Read actual post-local global allocnos. Priority follows gcc_arm/global.c."""
    stats = {}
    for p, refs, live, size in re.findall(
            r"^Register (\d+), refs = (\d+), live_length = (\d+), size = (\d+)", text, re.M):
        refs, live, size = int(refs), int(live), int(size)
        if live and refs:
            stats[int(p)] = (refs, live, int((refs.bit_length() - 1) * refs / live * 10000 * size))
    disposition = text.partition(";; Register dispositions:")[2].partition(";; Hard regs used:")[0]
    hard = {int(p): int(h) for p, h in re.findall(r"(\d+) in (\d+)", disposition)}
    conflicts = {int(p): set(map(int, others.split()))
                 for p, others in re.findall(r"^;; (\d+) conflicts: ([0-9 ]+)", text, re.M)}
    return stats, hard, conflicts


def insertions(gcse):
    return {int(uid): (int(index), int(p)) for uid, index, p in re.findall(
        r"^PRE(?:/HOIST)?: .*?insn (\d+), copying expression (\d+)(?: in insn \d+)? to reg (\d+)",
        gcse, re.M)}


def reverse_pair(changed, copies, alloc, reaching):
    """[(address, UID, draft, ROM)] -> two measured PRE owners or None.
    A candidate must have two distinct inserted defs and agree at every use.
    """
    owners = {copies[uid] for _, uid, _, _ in changed if uid in copies}
    if len(owners) != 2:
        return
    (a, p), (b, q) = sorted(owners)
    stats, hard, conflicts = alloc
    if p not in stats or q not in stats or p not in hard or q not in hard:
        return
    if (p == q or hard[p] == hard[q] or a == b or reaching.get(p) != a or reaching.get(q) != b
            or stats[p][2] != stats[q][2] or q not in conflicts.get(p, ()) or p not in conflicts.get(q, ())):
        return
    pair = {hard[p]: hard[q], hard[q]: hard[p]}
    aliases = {"sb": 9, "sl": 10, "fp": 11, "ip": 12, "sp": 13, "lr": 14, "pc": 15}
    reg = re.compile(r"\b(r\d+|" + "|".join(aliases) + r")\b")

    def rename(text, swaps):
        def sub(m):
            n = aliases[m[1]] if m[1] in aliases else int(m[1][1:])
            return "r" + str(swaps.get(n, n))
        return reg.sub(sub, text)

    for _, uid, draft, rom in changed:
        if (uid is None or draft.startswith(".") or rename(draft, {}) == rename(rom, {})
                or rename(draft, pair) != rename(rom, {})):
            return
    return (a, p), (b, q)


def nearest(scope, n, size, raw, limit=60):
    """Nearest instruction-count interval reversing this pair, without compiling."""
    def first(t):
        return min(raw, key=lambda i: (raw[i] % t, i))

    if len(raw) != 2:
        return
    choices = []
    for distance in range(2, limit + 1, 2):
        for t in (size - distance, size + distance):
            bounds = scope.pre_table_insns(t)
            if bounds and first(t) != first(size):
                lo, hi = bounds
                choices.append((min(abs(lo - n), abs(hi - n)), t, lo, hi))
        if choices:
            return min(choices)[1:]


def changes(scope, image):
    start, data, rom, uids = image
    if len(data) != len(rom) or len(data) % 4:
        return []
    mine = scope.check.disasm(data, start, arm=True)
    target = scope.check.disasm(rom, start, arm=True)
    changed = []
    if len(mine) != len(target) or len(mine) * 4 != len(data):
        return []
    for (addr, draft), (addr2, good) in zip(mine, target):
        if addr != addr2:
            return []
        i = addr - start
        if data[i:i + 4] != rom[i:i + 4]:
            changed.append((addr, uids.get(i), draft, good))
    return changed


def score(image):
    _, data, rom, _ = image
    if len(data) != len(rom):
        return f"{len(data)} draft, {len(rom)} ROM bytes"
    return f"{sum(a != b for a, b in zip(data, rom))} differing bytes in {len(rom)}"


def describe(t, p, alloc):
    stats, hard, _ = alloc
    index = t["reaching"][p]
    bucket, rtl = t["entries"][index]
    row = f"expression {index}  bucket {bucket}  p{p}"
    if p in hard:
        row += f" -> r{hard[p]}"
    if p in stats:
        refs, live, priority = stats[p]
        row += f"  {refs}/{live} refs/live  priority {priority}"
    return row + "  " + rtl


def exchange(t, pair):
    swapped = dict(t["reaching"])
    (a, p), (b, q) = pair
    swapped[p], swapped[q] = b, a
    return swapped


def replay(scope, src, func, pre, stock, t, pair):
    if not armdump.diagnostic_compiler(scope).is_file():
        print("  For pair and size controls, run sh tools/scope/build_agbcc_arm.sh and repeat.")
        return
    bare, assembly = armdump.compile_sections(scope, src, func, pre=pre, probe={})
    if assembly != stock or table(scope, bare) != t:
        raise SystemExit("Diagnostic ARM compiler disagrees with stock. Rebuild it before replaying.")
    raw = {int(i): int(h) for i, h in re.findall(r"^ARM_PRE_HASH (\d+) (\d+) ", bare["gcse"], re.M)}
    a, b = (index for index, _ in pair)
    for i in (a, b):
        if i not in raw or raw[i] % t["T"] != t["entries"][i][0]:
            raise SystemExit("ARM hash does not reproduce the stock bucket. Rebuild the diagnostic compiler.")
    if (pair[0][1] < pair[1][1]) != ((raw[a] % t["T"], a) < (raw[b] % t["T"], b)):
        raise SystemExit("Stock reaching order differs from hash traversal order.")
    raw = {a: raw[a], b: raw[b]}
    plan = nearest(scope, t["N"], t["T"], raw)
    trials = [("PRE_SWAP", f"{a}:{b}")]
    if plan:
        size, lo, hi = plan
        print(f"  Nearest predicted reversal with unchanged expressions  N {lo}..{hi}, T {size}")
        for index, h in raw.items():
            print(f"    expression {index}  hash {h}  bucket {h % t['T']} -> {h % size}")
        trials.append(("GCSE_T", str(size)))
    for key, value in trials:
        sections, asm = armdump.compile_sections(scope, src, func, pre=pre, probe={key: value})
        observed = scope.parse_pre_table(sections["gcse"])
        if not observed:
            raise SystemExit(f"Missing PRE replay table in {key}")
        if key == "PRE_SWAP":
            if observed != {"T": t["T"], "entries": t["entries"], "reaching": exchange(t, pair)}:
                raise SystemExit("PRE pair control changed more than the two reaching pseudos.")
        else:
            index_p = {i: p for p, i in observed["reaching"].items()}
            if (observed["T"] != size or any(observed["entries"].get(i) != (h % size, t["entries"][i][1])
                                             or i not in index_p for i, h in raw.items())
                    or (index_p[a] < index_p[b]) == (pair[0][1] < pair[1][1])):
                raise SystemExit("ARM table replay did not reverse the predicted reaching register order.")
        image = armdump.linked_function(scope, src, func, asm)
        print(f"  diagnostic only  AGBCC_ARM_{key}={value}:{func}  {score(image)}")
        if key == "GCSE_T" and image[1] == image[2] and lo > t["N"]:
            test_width(scope, src, func, pre, lo - t["N"], hi - t["N"])
    print("  Recheck the actual C change with tools/check.py --match-only.")


def test_width(scope, src, func, pre, lo, hi):
    """Test at most one source change, using the stock compiler."""
    if __package__:
        from . import formal_width
    else:
        import formal_width

    candidates = formal_width.candidates(pre, func, lo, hi)
    if len(candidates) != 1:
        return
    local = candidates[0]
    print(f"  Source hypothesis  {local.helper}({local.before} {local.formal} -> {local.after} {local.formal})"
          f" from {local.table}[] at {local.calls} call(s)")
    try:
        sections, asm = armdump.compile_sections(scope, src, func, pre=local.source)
        actual = table(scope, sections)
        image = armdump.linked_function(scope, src, func, asm)
    except SystemExit as exc:
        print(f"  Could not verify source hypothesis  {exc}")
        return
    print(f"  stock ARM in memory  N {actual['N']}, T {actual['T']}, {score(image)}."
          " Inspect all callers and the parameter's contract.")


def run(scope, src, func, env):
    armdump.require_plain(env)
    pre = scope.build.preprocess(src)
    sections, asm = armdump.compile_sections(scope, src, func, pre=pre)
    image = armdump.linked_function(scope, src, func, asm)
    t = table(scope, sections)
    alloc = allocation(sections["greg"])
    copies = insertions(sections["gcse"])
    changed = changes(scope, image)
    print(f"{func}  stock ARM .text  {score(image)}")
    print(f"  {t['N']} insns before GCSE (N), {t['T']} buckets (T), {len(t['entries'])} expressions")
    pair = reverse_pair(changed, copies, alloc, t["reaching"])
    if not pair:
        if image[1] != image[2]:
            print("  No isolated PRE exchange proved.")
        print("  Reaching pseudos in creation order")
        for p in sorted(t["reaching"]):
            print("   ", describe(t, p, alloc))
    else:
        print("  Conflicting, tied global allocnos. A single hard-register exchange explains all differing words.")
        for _, p in pair:
            print("   ", describe(t, p, alloc))
        for addr, uid, draft, good in changed[:12]:
            print(f"    {addr:08X}  UID {uid}  {draft}  ->  {good}")
        replay(scope, src, func, pre, asm, t, pair)
    return int(image[1] != image[2])

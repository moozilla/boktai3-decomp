"""Find a missing or excess shared field address from the actual ROM load.

A pointer to a nested struct gives the same byte two RTL expressions. A
Thumb load can encode one offset inline. The other needs an address addition
that GCSE may move to an earlier block. Look for exactly one such store /
test discrepancy, then test one concrete source change and its PRE reversal.
"""
from collections import Counter
from dataclasses import dataclass
import os
from pathlib import Path
import re
from tempfile import TemporaryDirectory


_LOAD = re.compile(r"(ldrb|ldrh|ldr) (r[0-7]), \[r[0-7](?:, #(0x[0-9a-f]+|[1-9][0-9]*|0))?\]")
_SCALE = {"ldrb": (1, "QI"), "ldrh": (2, "HI"), "ldr": (4, "SI")}
_ALIAS = re.compile(r"(?:const )?(?:struct |union )?\w+ \*(\w+)\s*=\s*&(\w+)->(\w+);")
_REG = r"\(reg(?:/\w)*:SI (\d+)\)"
_SET = re.compile(r"\(set " + _REG + r" (\(plus:SI .+\))\)")
_DEF = re.compile(r"\((?:set|clobber) (?:\(subreg:\w+ )?\(reg(?:/\w)*:\w+ (\d+)\)")
_MEMORY = re.compile(r"\(mem(?:/\w)*:(QI|HI|SI) ")


def load_changes(rows):
    """Pairs in a short unmatched hunk, with identical operation and destination.
    Decline repeated loads, where alignment alone cannot identify the copy."""
    for i, row in enumerate(rows):
        draft = _LOAD.fullmatch(row.get("draft") or "")
        if not draft or row.get("tag") == "=" or not row.get("uid"):
            continue
        lo, hi = i, i + 1
        while lo and hi - lo <= 6 and rows[lo - 1].get("tag") in ("+", "-", "~"):
            lo -= 1
        while hi < len(rows) and hi - lo <= 6 and rows[hi].get("tag") in ("+", "-", "~"):
            hi += 1
        if hi - lo > 6:
            continue

        def related(key):
            return [m for r in rows[lo:hi] if (m := _LOAD.fullmatch(r.get(key) or ""))
                    and m[1] == draft[1] and m[2] == draft[2]]

        arms = related("rom")
        if len(arms) != 1 or len(related("draft")) != 1:
            continue
        rom = arms[0]
        have, want = int(draft[3] or "0", 0), int(rom[3] or "0", 0)
        if bool(have) != bool(want):
            yield row["uid"], draft[1], have, want, draft[0], rom[0]


@dataclass(frozen=True)
class Access:
    line: int
    uid: int
    field: str
    short: bool
    store: bool
    offset: int
    mode: str
    add: int | None


def access(scope, rtl, uid, line, text, alias, plus):
    base, sub, outer, member, inner, delta = alias
    spelling = re.findall(r"(?<![\w.>])(" + re.escape(outer + "->" + member + ".") + "|"
                          + re.escape(inner + "->") + r")(\w+)\b", text)
    if len(spelling) != 1:
        return
    form, field = spelling[0]
    short = form == inner + "->"
    memory = list(_MEMORY.finditer(rtl))
    if len(memory) != 1:
        return
    m = memory[0]
    addr = rtl[m.end():scope._sexp_end(rtl, m.end())]
    add = None
    if reg := re.fullmatch(_REG, addr):
        # The standalone computation must really feed this access.
        earlier = plus.get(int(reg[1]))
        if earlier is None or earlier[2] != line:
            return
        parent, offset, _, add = earlier
    elif pair := scope.pre_plus_const(addr):
        parent, offset = pair
    else:
        return
    if parent != (sub if short else base):
        return
    return Access(line, uid, field, short, rtl.startswith("(set (mem"),
                  offset if short else offset - delta, m[1], add)


def proposals(scope, expanded, lines, source, rows):
    """Expand retains the accesses that CSE later replaces, including repeated
    comparisons of a field in the branches of a read-modify-write sequence."""
    changes = list(load_changes(rows))
    if not changes:
        return
    # Only uniquely defined pseudos can supply an alias or a materialized address.
    counts = Counter(int(p) for _, _, t in expanded for p in _DEF.findall(t))
    plus, aliases = {}, []
    for uid, _, rtl in expanded:
        m = _SET.fullmatch(rtl)
        if not m or uid not in lines or not (pair := scope.pre_plus_const(m[2])):
            continue
        p = int(m[1])
        base, delta = pair
        if counts[p] != 1 or min(p, base) < 22:
            continue
        line = lines[uid]
        plus[p] = base, delta, line, uid
        alias = _ALIAS.fullmatch(source[line - 1].strip())
        if alias and counts[base] <= 1 and delta > 0:
            inner, outer, member = alias.groups()
            aliases.append((base, p, outer, member, inner, delta))
    for alias in aliases:
        base, sub, outer, member, inner, delta = alias
        uses = [u for uid, _, rtl in expanded if uid in lines
                and (u := access(scope, rtl, uid, lines[uid], source[lines[uid] - 1], alias, plus))]
        for uid, opcode, have, want, draft, rom in changes:
            scale, mode = _SCALE[opcode]
            off = have or want
            if off % scale or off > 31 * scale or off + delta <= 31 * scale:
                continue
            reads = [u for u in uses if u.line == lines.get(uid) and not u.store and u.mode == mode
                     and u.offset == off]
            # An insertion into a narrow field can generate multiple reads.
            # They must all identify the same source expression.
            if not reads or len({(u.field, u.short) for u in reads}) != 1:
                continue
            test = reads[0]
            peers = [u for u in uses if u.field == test.field and u.offset == off and u.mode == mode]
            writes = {u.line for u in peers if u.store}
            earlier = [u for u in peers if u.line < test.line]
            if not earlier:
                continue
            full = outer + "->" + member + "." + test.field
            local = inner + "->" + test.field
            if want:
                if test.short or test.add is None:
                    continue
                edits = [(test.line, full, local)]
            elif test.line in writes:
                # A comparison followed by an update and a possible clamp.
                # Treat the reads after the last assignment and the writes
                # through the next separate read as one update.
                start = max((n for n in writes if n < test.line), default=plus[sub][2])
                end = min((u.line for u in peers if u.line > test.line and u.line not in writes),
                          default=len(source) + 1)
                targets = {u.line for u in peers if u.short and start < u.line < end}
                if test.line not in targets or not any(n < test.line for n in targets):
                    continue
                edits = [(line, local, full) for line in sorted(targets)]
            else:
                write = earlier[-1]
                if not write.store or not (write.short or test.short):
                    continue
                edits = [(u.line, local, full) for u in (write, test) if u.short]
            yield dict(base=base, sub=sub, delta=delta, decl=plus[sub][2], field=test.field,
                       read=test.line, draft=draft, rom=rom, offset=off, scale=scale, edits=edits,
                       materialize=not want, earlier=earlier[-1].line)


def replace_lines(source, edits, markers=None):
    """Replace each expression once on its own line, respecting cpp file boundaries."""
    out = source.splitlines(keepends=True)
    wanted = {line: (old, new) for line, old, new in edits}
    file, line, seen = None, 1, set()
    for i, text in enumerate(out):
        if markers is not None and (m := re.match(r'# (\d+) "([^"]*)"', text)):
            line, file = int(m[1]), m[2]
            continue
        if file == markers and line in wanted:
            old, new = wanted[line]
            if line in seen or text.count(old) != 1:
                return None
            out[i] = text.replace(old, new)
            seen.add(line)
        line += 1
    return "".join(out) if seen == set(wanted) else None


def expression(scope, wd, func, src, plan):
    """Identify the PRE event by its actual defining base and replaced access.
    Pseudo and UID numbers need not agree between versions."""
    loc = scope.uid_locations(wd)
    cse = {uid: t for uid, _, t in scope.insn_list(wd, "cse")}
    hits = []
    for rec in scope.pre_records(wd, func):
        uid = rec["redundant"]
        pair = scope.pre_plus_const(rec["rtl"])
        if not pair or pair[1] != plan["offset"] + plan["delta"]:
            continue
        if loc.get(uid) != (src, plan["read"]):
            continue
        bases = [u for u, t in cse.items() if loc.get(u) == (src, plan["decl"])
                 and (m := _SET.fullmatch(t)) and scope.pre_plus_const(m[2]) == (pair[0], plan["delta"])]
        if len(bases) == 1:
            hits.append(dict(index=rec["k"], expr=rec["expr"], base=pair[0], uid=uid,
                             reaching=rec["reaching"], inserted=rec["inserted"]))
    return hits[0] if len(hits) == 1 else None


def shared_base(scope, wd, src, plan):
    """A group may already have a common address after CSE, before PRE."""
    loc = scope.uid_locations(wd)
    lines = {line for line, _, _ in plan["edits"]}
    pairs = {}
    for stage in ("rtl", "cse"):
        pairs[stage] = {u: (int(m[1]), scope.pre_plus_const(m[2]))
                        for u, _, t in scope.insn_list(wd, stage)
                        if loc.get(u, (None,))[0] == src and (m := _SET.fullmatch(t))}
    decl = [pair[0] for uid, (_, pair) in pairs["cse"].items()
            if pair and loc[uid][1] == plan["decl"] and pair[1] == plan["delta"]]
    if len(decl) != 1:
        return
    target = decl[0], plan["delta"] + plan["offset"]
    adds = {stage: [(u, p) for u, (p, pair) in values.items()
                    if loc[u][1] in lines and pair == target] for stage, values in pairs.items()}
    if len(adds["rtl"]) <= 1 or len(adds["cse"]) != 1:
        return
    uid, reg = adds["cse"][0]
    mem = re.compile(r"\(mem(?:/\w)*:\w+ \(reg(?:/\w)*:SI " + str(reg) + r"\)")
    uses = [u for u, _, rtl in scope.insn_list(wd, "cse")
            if loc.get(u, (None,))[0] == src and loc[u][1] in lines and mem.search(rtl)]
    if len({loc[u][1] for u in uses}) > 1:
        return dict(uid=uid, pseudo=reg, uses=uses, expanded=len(adds["rtl"]))


def exact_edit(scope, src, func, directory, edits, body, expanded_edits=None):
    """Verify just the requested preprocessed tokens changed, and both
    compile modes match the complete ROM function in the isolated trial."""
    changed = replace_lines(body, edits)
    expected = replace_lines(scope.preprocess(src, {}, func), expanded_edits or edits, src)
    if not changed or not expected:
        return
    path = Path(directory) / Path(src).name
    path.write_text(changed)
    trial = os.path.relpath(path, scope.ROOT)
    try:
        pre = scope.preprocess(trial, {}, func)
    except SystemExit as exc:
        # A source-relative include may be unavailable in the private TU.
        # Do not discard a usable diagnostic on the original file.
        if str(exc).startswith("PREPROCESS FAILED:"):
            return
        raise
    actual = re.sub(r'^(# \d+ )"' + re.escape(trial) + '"',
                    lambda m: m[1] + '"' + src + '"', pre, flags=re.M)
    if actual != expected:
        return
    plain = scope.fast_compile(trial, func, {}, plain=True)
    if plain is None:
        return
    code, addr, _ = plain
    size = scope.inventory()[2][scope.rom_name(src, func)]
    target = scope.rom_bytes()[scope.off(addr):scope.off(addr) + size]
    if code != target:
        return
    debug = scope.fast_compile(trial, func, {}, plain=False)
    if debug and debug[0] == target:
        return trial, pre, target


def verify(scope, src, func, wd, plan, body):
    """Use a private translation unit and preserve the user's original dumps."""
    with TemporaryDirectory(dir=wd) as directory:
        checked = exact_edit(scope, src, func, directory, plan["edits"], body)
        if not checked:
            return
        trial, pre, target = checked
        size = len(target)
        outcome = dict(size=size, verdict=f"exact ({size} bytes)")
        if plan["materialize"]:
            _, rc, err = scope._diagnostic_product(trial, func, {}, directory, pre,
                                                   scope.source_group(trial, func), reusable=False)
            if rc or "error" in err:
                return
            rec = expression(scope, directory, scope.dump_func(directory, func), trial, plan)
            if not rec and (shared := shared_base(scope, directory, trial, plan)):
                outcome["cse"] = shared
            baseline = scope.fast_compile(src, func, {}, plain=True)
            if not baseline or baseline[0] == target:
                return
            source, expected = trial, baseline[0]
        else:
            rec = expression(scope, wd, scope.dump_func(wd, func), src, plan)
            source, expected = src, target
        if rec:
            replay = scope.fast_compile(source, func, {"AGBCC_NOPRE": str(rec["index"])}, plain=True)
            rec["reproduces"] = replay is not None and replay[0] == expected
            rec["expected_size"] = len(expected)
            outcome["pre"] = rec
        return outcome


def diagnose(scope, src, func, wd, rows):
    if not next(load_changes(rows), None):
        return
    body = (Path(scope.ROOT) / src).read_text()
    source = body.splitlines()
    lines = {uid: line for uid, (file, line) in scope.uid_locations(wd).items()
             if file == src and 0 < line <= len(source)}
    plans = list(proposals(scope, scope.insn_list(wd, "rtl"), lines, source, rows))
    if len(plans) != 1:
        return
    plan = plans[0]
    try:
        result = verify(scope, src, func, wd, plan, body)
    except (SystemExit, OSError):
        return  # isolated draft could not be preprocessed or compiled
    if result:
        return dict(kind="field", **plan, result=result)


def display(plan):
    result = plan["result"]
    delta, off = plan["delta"], plan["offset"]
    print(f"  Field address at line {plan['read']}  ROM `{plan['rom']}`  draft `{plan['draft']}`")
    print(f"    Line {plan['decl']} gives p{plan['sub']} = p{plan['base']} + {delta}."
          f" Offset {off} fits the load, {delta + off} needs an address addition.")
    lines = ", ".join(str(line) for line, _, _ in plan["edits"])
    _, old, new = plan["edits"][0]
    print(f"    Change `{old}` to `{new}` only at {lines}.")
    print(f"    The edited C matches all {result['size']} bytes with and without -g.")
    if cse := result.get("cse"):
        uses = ", ".join(map(str, cse["uses"]))
        print(f"    Expansion made {cse['expanded']} additions. After CSE, UID {cse['uid']}"
              f" defines p{cse['pseudo']} for memory accesses {uses}.")
    if pre := result.get("pre"):
        source, other = ("edited source", "draft") if plan["materialize"] else ("draft", "ROM")
        inserted = ", ".join(map(str, pre["inserted"]))
        detail = f" (inserted at {inserted})" if inserted else ""
        print(f"    In the {source}, GCSE replaces UID {pre['uid']} with p{pre['reaching']}"
              f" for expression {pre['expr']}{detail}.")
        knob = f"AGBCC_NOPRE={pre['index']}"
        if pre["reproduces"]:
            print(f"    {knob} on the {source} reproduces all {pre['expected_size']} bytes of the {other}.")
        else:
            print(f"    {knob} alone did not reproduce the {other}.")

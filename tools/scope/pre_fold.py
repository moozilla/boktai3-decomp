"""Find a missing PRE join caused by the inliner's constant substitution.

A large offset normally starts as a register. integrate.c can put the
integer itself in the add, making equal addresses visible at the first
PRE pass. Require a missing physical copy, one candidate address, all
predicted substitutions and a measured PRE owner in the required register.
"""
from collections import defaultdict
from dataclasses import dataclass
import os
from pathlib import Path
import re
from tempfile import TemporaryDirectory


_REG = r"\(reg(?:/\w)*:SI (\d+)\)"
_INTEGER = r"\(const_int (\d+)\)"
_CONST = re.compile(r"\(set " + _REG + " " + _INTEGER + r"\)")
_ADD = re.compile(r"\(set " + _REG + r" \(plus:SI " + _REG + " (?:" + _INTEGER + "|" + _REG + r")\)\)")
_HIGH = r"(r8|sb|sl|fp|r9|r10|r11)"
_SAVE = re.compile(r"mov " + _HIGH + r", r[0-7]")
_USE = re.compile(r"mov (r[0-7]), " + _HIGH)


@dataclass(frozen=True)
class Address:
    uid: int
    dest: int
    temporary: int | None


def addresses(rtl):
    """Group both spellings. A register counts only after its own definition."""
    groups = defaultdict(list)
    value = None
    for uid, _, op in rtl:
        if m := _ADD.fullmatch(op):
            d, b, k, t = m.groups()
            if t and value and value[1] == t:
                k = value[2]
            if k and int(k) > 255:
                groups[int(b), int(k)].append(Address(uid, int(d), int(t) if t else None))
        value = _CONST.fullmatch(op)
    return {key: group for key, group in groups.items()
            if len(group) >= 2 and any(a.temporary for a in group)}


def joins(rows):
    """A missing high-register read after an earlier save, or a pair of
    branch saves ending in a read for memory. Ignore epilogue restores."""
    saves, missing, reads = defaultdict(int), defaultdict(list), {}
    insns = [row for row in rows if row.get("rom")]
    for i, row in enumerate(insns):
        if m := _SAVE.fullmatch(row["rom"]):
            saves[m[1]] += 1
            if row["tag"] == "-":
                missing[m[1]].append(row["rom_addr"])
        if m := _USE.fullmatch(row["rom"]):
            high = m[2]
            address = (i + 1 < len(insns) and
                       re.match(r"(?:ldr|str)\w* \w+, \[" + m[1] + r"(?:,|\])", insns[i + 1]["rom"]))
            if row["tag"] == "-" and saves[high]:
                missing[high].append(row["rom_addr"])
            if missing[high] and ((row["tag"] == "-" and saves[high]) or (saves[high] >= 2 and address)):
                reads[high] = missing[high].copy()
    return reads


def owners(scope, wd, func, physical):
    table = scope.pre_table(wd, func)
    if not table or not table["reaching"]:
        return {}
    hard = scope.hard_of(wd)
    return {addr: (pseudo, index, scope.rname(hard[pseudo])) for pseudo, index in table["reaching"].items()
            if index in table["entries"] and pseudo in hard and scope.rname(hard[pseudo]) in physical
            and (addr := scope.pre_plus_const(table["entries"][index][1]))}


def choose(groups, rows, existing):
    """Use the largest unique count of extra address calculations.
    Without extra adds require a unique existing PRE owner in one of
    the affected high registers, as in a partially shared expression."""
    added = {row["uid"] for row in rows if row["tag"] == "+" and row.get("uid")}
    rebuilt = {key: sum(a.uid in added for a in group) for key, group in groups.items()}
    most = max(rebuilt.values(), default=0)
    options = [key for key, n in rebuilt.items() if n == most and (most or key in existing)]
    if len(options) == 1:
        return options[0], groups[options[0]]


def extract(body, func, sites):
    """Factor only repeated runs of simple field stores on a single struct
    parameter. Output is a scratch experiment and a line range, never a patch."""
    lines = body.splitlines()
    ids = [line - 1 for line in sites]
    if len(set(ids)) < 2 or len(ids) != len(set(ids)) or min(ids) < 0 or max(ids) >= len(lines):
        return
    if not (m := re.match(r"(\s+)(\w+)->", lines[ids[0]])):
        return
    indent, arg = m.groups()
    signature = re.compile(r"^(?:static )?\w+\s+" + re.escape(func) + r"\(([^(){};]*)\)\s*\{", re.M)
    headers = list(signature.finditer(body))
    if len(headers) != 1 or re.search(r"\bScopeSharedStores\b", body):
        return
    start = headers[0].start()
    stop = body.find("\n}", start)
    if (stop < 0 or min(ids) <= body.count("\n", 0, start) or max(ids) >= body.count("\n", 0, stop)
            or "#" in body[start:stop]):
        return
    params = [p.strip() for p in headers[0][1].split(",")
              if re.fullmatch(r"struct\s+\w+\s*\*\s*" + arg, p.strip())]
    if len(params) != 1:
        return
    member = arg + r"->\w+(?:\.\w+)*"
    store = re.compile(member + r"\s*=\s*(?:" + member + r"|0);")

    def same(delta):
        if not (0 <= min(ids) + delta and max(ids) + delta < len(lines)):
            return False
        statements = {lines[i + delta] for i in ids}
        text = lines[ids[0] + delta]
        return len(statements) == 1 and text.startswith(indent) and store.fullmatch(text[len(indent):])

    if not same(0):
        return
    lo, hi = 0, 0
    while same(lo - 1):
        lo -= 1
    while same(hi + 1):
        hi += 1
    ranges = sorted((i + lo, i + hi + 1) for i in ids)
    if any(b > c for (_, b), (c, _) in zip(ranges, ranges[1:])):
        return
    for first, end in ranges:
        previous = next((s.strip() for s in reversed(lines[:first]) if s.strip()), "")
        if end - first > 1 and not previous.endswith(("{", ";", "}")):
            return
    first, end = ranges[0]
    helper = [f"static inline void ScopeSharedStores({params[0]})", "{"]
    helper += ["    " + s.strip() for s in lines[first:end]]
    helper += ["}", ""]
    for i, j in reversed(ranges):
        lines[i:j] = [f"{indent}ScopeSharedStores({arg});"]
    first_line = body.count("\n", 0, start)
    lines[first_line:first_line] = helper
    return "\n".join(lines) + "\n", [(i + 1, j) for i, j in ranges], params[0]


def caller_sites(dump, src):
    """Actual parameters sometimes inherit the callee's opening brace.
    Non-inlined instructions still belong to the last ordinary source note."""
    line, seen = None, {}
    notes = r'^\(note \d+ \d+ \d+ \("([^"]+)"\) (\d+)\)|^\(insn (\d+) '
    for m in re.finditer(notes, dump, re.M):
        if m[3]:
            if line:
                seen[int(m[3])] = int(line)
        else:
            line = m[2] if m[1] == src else None
    return seen


def source_sites(scope, wd, src, group, body):
    text = body.splitlines()
    locations = caller_sites((Path(wd) / "u.i.rtl").read_text(), src)
    for a in group:
        loc, statement = scope.source_statement(wd, src, a.uid)
        line = locations.get(a.uid)
        if line and 0 < line <= len(text) and statement == "{":
            loc, statement = str(line), text[line - 1].strip()
        yield dict(uid=a.uid, temporary=a.temporary, location=loc, statement=statement)


# Compare leaf operations on a field pointer and a typed object. Reject
# other statements, mismatched types, complex arguments and ambiguous APIs.
_LEAF = re.compile(r"\bstatic\s+inline\s+(void|u8|u16|u32)\s+(\w+)\s*\(([^();{}]+)\)\s*\{([^{}]+)\}")
_CALL = re.compile(r"\b(\w+)\(\s*([^();,]+)\s*,\s*([^();,]+)\s*\)")


def operations(pre, member):
    for result, name, parameters, body in _LEAF.findall(pre):
        args = [a.strip() for a in parameters.split(",")]
        if len(args) != 2:
            continue
        for i in (0, 1):
            ptr = re.fullmatch(r"(u8|u16|u32|struct \w+)\s*\*\s*(\w+)", args[i])
            mask = re.fullmatch(r"(u8|u16|u32)\s+(\w+)", args[1 - i])
            if not ptr or not mask:
                continue
            operand = ptr[2] + "->" + member if ptr[1].startswith("struct ") else "*" + ptr[2]
            text = re.sub(r"\b" + mask[2] + r"\b", "$", body)
            text = re.sub(r"\s+", "", text).replace(operand, "@")
            if text in ("if(@&$)return1;return0;", "return@&$;", "@|=$;", "@&=~$;"):
                yield name, i, ptr[1], (result, mask[1], text)


def typed_calls(pre, func, lines, ids):
    import inline_effects

    edits, names = [], set()
    for line in ids:
        if not 0 < line <= len(lines):
            return
        calls = [m for m in _CALL.finditer(lines[line - 1]) if "->" in m[0] and "&" in m[0]]
        if len(calls) != 1:
            return
        call = calls[0]
        args = [call[2].strip(), call[3].strip()]
        i = 0 if args[0].startswith("&") else 1
        ptr = re.fullmatch(r"&(\w+)->(\w+)", args[i])
        if not ptr or not re.fullmatch(r"0[xX][\da-fA-F]+|\d+", args[1 - i]):
            return
        owner, member = ptr.groups()
        methods = list(operations(pre, member))
        old = [(width, op) for label, j, width, op in methods if label == call[1] and i == j]
        if len(old) != 1:
            return
        width, op = old[0]
        candidates = [(label, j) for label, j, typ, method in methods if method == op
                      and typ.startswith("struct ") and inline_effects.typed_receiver(pre, func, typ, owner)
                      and re.search(r"\b" + typ + r"\s*\{[^{}]*\b" + width + r"\s+" + member + r"\s*;", pre)]
        if len(candidates) != 1:
            return
        label, j = candidates[0]
        names.add((call[1], label))
        actuals = [args[1 - i]]
        actuals.insert(j, owner)
        edits.append((line, call[0], f"{label}({', '.join(actuals)})"))
    if len(names) == 1 and len(set(ids)) == len(ids):
        return edits


def exact(scope, src, func, env, target):
    for plain in (True, False):
        result = scope.fast_compile(src, func, env, plain=plain)
        if not result or result[0] != target:
            return False
    return True


def check_source(scope, src, func, directory, pre, name, body, ids, target):
    if edits := typed_calls(pre, name, body.splitlines(), ids):
        import field_address
        if field_address.exact_edit(scope, src, func, directory, edits, body):
            return dict(edits=edits)
        return
    if example := extract(body, name, ids):
        code, ranges, param = example
        path = Path(directory) / Path(src).name
        path.write_text(code)
        trial = os.path.relpath(path, scope.ROOT)
        try:
            if exact(scope, trial, func, {}, target):
                return dict(ranges=ranges, parameter=param)
        except SystemExit as err:
            if not str(err).startswith("PREPROCESS FAILED:"):
                raise


def diagnose(scope, src, func, wd, rows):
    physical = joins(rows)
    if not physical:
        return
    groups = addresses(scope.insn_list(wd, "rtl"))
    plan = choose(groups, rows, owners(scope, wd, func, physical)) if groups else None
    if not plan:
        return
    key, group = plan
    base, offset = key
    name = scope.dump_func(wd, func)
    entity = scope.rom_name(src, func)
    _, addrs, sizes = scope.inventory()
    start, size = scope.off(addrs[entity]), sizes[entity]
    target = scope.rom_bytes()[start:start + size]
    env = {"AGBCC_FOLD_ADD": f"{base}:{offset}:{name}"}
    if not exact(scope, src, func, env, target):
        return
    changed = [a for a in group if a.temporary is not None]
    with TemporaryDirectory(dir=wd) as directory:
        pre = scope.preprocess(src, {}, func)
        _, rc, _ = scope._diagnostic_product(src, func, env, directory, pre, scope.source_group(src, func),
                                             reusable=False)
        if rc:
            return
        reach = owners(scope, directory, func, physical).get(key)
        record = f"FOLD_ADD {name} {base} {offset} "
        actual = [s for s in (Path(directory) / "names.txt").read_text().splitlines() if s.startswith(record)]
        if not reach or actual != [record + str(a.dest) for a in changed]:
            return
        body = (Path(scope.ROOT) / src).read_text()
        sites = list(source_sites(scope, wd, src, group, body))
        lines = [(s["location"] or "") for s in sites if s["temporary"]]
        repair = None
        if all(line.isdecimal() for line in lines):
            repair = check_source(scope, src, func, directory, pre, name, body, list(map(int, lines)), target)
    high = reach[2]
    return dict(kind="pre_fold", high=high, moves=physical[high], base=base, offset=offset,
                sites=sites, pseudo=reach[0], expression=reach[1], matched=size, repair=repair)


def display(e):
    print(f"  Missing shared address in {e['high']}. ROM transfers at {', '.join(e['moves'])}.")
    for site in e["sites"]:
        part = f"p{site['temporary']}" if site["temporary"] else str(e["offset"])
        print(f"    {site['location']}  uid {site['uid']}  p{e['base']} + {part}  {site['statement']}")
    print(f"  Substituting {e['offset']} before jump1 gives PRE expression {e['expression']}"
          f" in p{e['pseudo']} -> {e['high']}. Diagnostic matches {e['matched']} bytes.")
    repair = e["repair"]
    if repair and "edits" in repair:
        print("  An existing typed helper matches in plain and debug C.")
        for line, _, new in repair["edits"]:
            print(f"    {line}  {new}")
    elif repair:
        ranges = " and ".join(f"{a}-{b}" for a, b in repair["ranges"])
        print(f"  One shared inline helper taking {repair['parameter']} for lines {ranges}"
              " matches in plain and debug C.")
    else:
        print("  Try a shared inline operation on the owner. The inliner can fold"
              " the offset before PRE compares the addresses.")

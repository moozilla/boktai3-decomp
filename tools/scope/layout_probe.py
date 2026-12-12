"""Check one known EWRAM array view independently of allocator replays.

A symbol, a fixed address and a member reached from the end of the heap
can refer to the same object. They need not become constants in the same
pass. The address and element stride are checked with the target compiler.
Only the layout form is proposed, and only after a complete function match.
"""
from pathlib import Path
import re
from tempfile import TemporaryDirectory


HEADER = '#include "engine/ewram_layout.h"\n'
# No expected function names, addresses or pseudo numbers. These are
# same-element array aliases supported by the recovered memory map.
VIEWS = {
    "gRandomTable": ("u16", "EWRAM_TABLES->randomTable"),
    "gResourceRegistryEntries": ("struct ResourceRegistryEntry", "EWRAM_TABLES->resources"),
    "gGameStateStorage": ("u8", "EWRAM_TABLES->gameStateStorage"),
    "gObjTileUploadRequests": ("struct ObjTileUploadRequest", "EWRAM_WORK->tileUploads"),
}


def assignment(source, symbols, lines=None):
    """A bare initialization or assignment. Reject casts, offsets and field writes.

    For a name used more than once in the unit we need a unique definition
    witnessed in the main file. A hoisted instruction can point to a loop
    header rather than its original declaration. Do not infer a nearby line.
    """
    matches = []
    for symbol in sorted(symbols & VIEWS.keys()):
        repeated = len(re.findall(rf"\b{symbol}\b", source)) > 1
        element, member = VIEWS[symbol]
        declaration = rf"(?:(?:const[ \t]+)?{element}[ \t]*\*[ \t]*)?"
        pattern = rf"^[ \t]*{declaration}[a-zA-Z_]\w*[ \t]*=[ \t]*({symbol})[ \t]*;"
        for site in re.finditer(pattern, source, re.M):
            line = source.count("\n", 0, site.start()) + 1
            if repeated and (not lines or line not in lines.get(symbol, ())):
                continue
            matches.append((symbol, element, member, site.span(1)))
    if len(matches) == 1:
        return matches[0]


def witness(compile_code, func, symbol, member, address):
    """Compare the actual address-returning functions and their literal pools."""
    if not 0x02000000 <= address < 0x02040000:
        return False
    head = ('#include "engine/ram.h"\n' + HEADER +
            f"typedef char CheckStride[sizeof(*{symbol}) == sizeof(*{member}) ? 1 : -1];\n"
            f"unsigned long {func}(void) {{ return (unsigned long)")
    left = compile_code(head + symbol + "; }\n")
    right = compile_code(head + member + "; }\n")
    if not left or not right or left[:2] != right[:2]:
        return False

    # Reject the same unresolved placeholder or an incidental integer
    # in the instruction stream. A simple direct accessor has one word.
    def words(info):
        return [info[0][a:b] for a, b in (info[2] or ())]

    expected = [address.to_bytes(4, "little")]
    return words(left) == words(right) == expected


def diagnose(scope, draft, func):
    """Different register effects can outlive a change of address expression.

    The register carrying the address must itself exhibit the doubling,
    even when simply removing its equivalence cannot explain every change.
    """
    source = Path(scope.ROOT, draft.source).read_text()
    candidates = {key for key in VIEWS if key in source}
    if not candidates or not Path(scope.ROOT, "include/engine/ewram_layout.h").is_file():
        return
    notes = list(scope.equiv_constants(draft.wd))
    # Advancing a pointer can erase REG_EQUIV even though its effect on
    # the allocator survives. Inspect the prior pass for this symbol too.
    late = {(p, u) for p, u, _, _ in notes}
    notes.extend(r for r in scope.equiv_constants(draft.wd, early=True) if r[:2] not in late)
    observed = {}
    lines = {}
    for p, uid, addr, note in notes:
        m = re.fullmatch(r'symbol_ref:SI \("(\w+)"\)', note)
        if not m or m[1] not in candidates:
            continue
        key = m[1]
        observed.setdefault(key, []).append((p, uid, addr))
        if source.count(key) > 1:
            loc, _ = scope.source_statement(draft.wd, draft.source, uid)
            if loc and loc.isdecimal():
                lines.setdefault(key, set()).add(int(loc))
    site = assignment(source, set(observed), lines)
    if not site:
        return
    symbol, element, member, (start, end) = site
    address = scope.elf_syms()[symbol][0]
    before = scope.live_lengths(draft.wd, "flow")
    after = scope.live_lengths(draft.wd, "lreg")
    measures = [(p, uid, before[p], after[p]) for p, uid, value in observed[symbol]
                if value == address and before.get(p, 0) > 0 and after.get(p) == 2 * before[p]]
    if not measures:
        return
    with TemporaryDirectory(dir=draft.wd) as folder:
        path = Path(folder, "layout.c")

        def compile_code(text):
            path.write_text(text)
            return scope.fast_compile(str(path), func, {}, plain=True)

        if not witness(compile_code, func, symbol, member, address):
            return
        original = scope.fast_compile(draft.source, func, {}, plain=True)
        control = compile_code(HEADER + source)
        if not original or not control or original[:2] != control[:2]:
            return
        _, _, sizes = scope.inventory()
        offset = scope.off(original[1])
        size = sizes[scope.rom_name(draft.source, func)]
        target = scope.rom_bytes()[offset:offset + size]
        if len(target) != size or original[0] == target:
            return

        def edit(expr):
            return compile_code(HEADER + source[:start] + expr + source[end:])

        changed = edit(member)
        if not changed or changed[1] != original[1] or changed[0] != target:
            return
        literal = edit(f"(({element} *)0x{address:08X})")
        if not literal or literal[1] != original[1]:
            return
    return dict(kind="layout", line=source.count("\n", 0, start) + 1, symbol=symbol,
                member=member, address=address, lengths=measures, literal_exact=literal[0] == target,
                early_only=[p for p, uid, _, _ in measures if (p, uid) not in late],
                bytes=size, source_check="MATCH")


def display(plan):
    print(f"  EWRAM  {plan['symbol']} and {plan['member']} return 0x{plan['address']:08X}"
          " with the same element size.")
    p, uid, first, last = plan["lengths"][0]
    if p in plan["early_only"]:
        print(f"  UID {uid}  REG_EQUAL is visible before local allocation."
              " The equivalence is gone by the end of that pass.")
    control = "also matches" if plan["literal_exact"] else "still differs"
    print(f"  UID {uid}  p{p} live length {first} -> {last} in the linked draft."
          f" The direct address {control}.")
    print(f"  Line {plan['line']}  use {plan['member']} (engine/ewram_layout.h)."
          f" Plain check  MATCH ({plan['bytes']} bytes).")

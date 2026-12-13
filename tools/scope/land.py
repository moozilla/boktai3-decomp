"""File operations behind `scope.py new`, `land` and `rename`: where a function's C lives, how a draft
goes into the source tree, and how a name change reaches every place that spells it.

A function with no C is in one of two states (scope.py todo counts them):
  in a unit   an INCLUDE_ASM line inside a C unit: its C replaces that line in that file
  plain       an inventory function with no C anywhere: a new single-function file
"""
import glob
import os
import re
import subprocess
import sys
import tempfile

IDENT = re.compile(r"[A-Za-z_]\w*\Z")
INCLUDE_ASM = re.compile(r'^[ \t]*INCLUDE_ASM\(\s*"[^"]*"\s*,\s*(\w+)\s*\);[ \t]*\n?', re.M)
MARKER = "// MATCHING_CONCESSION: register-pinning"


def sources(root):
    pats = ("src/**/*.c", "src/**/*.h", "include/**/*.h")
    return sorted({p for pat in pats for p in glob.glob(os.path.join(root, pat), recursive=True)})


def include_asm_index(root, drafts=False):
    """{asm name: unit path} for every INCLUDE_ASM outside a NONMATCHING #else, in one pass over src/.
    DRAFTS: the ones inside a NONMATCHING #else too (a drafted function's unit)."""
    out = {}
    for path in sorted(glob.glob(os.path.join(root, "src", "**", "*.c"), recursive=True)):
        text = open(path).read()
        if "INCLUDE_ASM" not in text:
            continue
        plain = text if drafts else re.sub(r"#ifdef NONMATCHING\n.*?#endif", "", text, flags=re.S)
        for m in INCLUDE_ASM.finditer(plain):
            out.setdefault(m.group(1), os.path.relpath(path, root))
    return out


def include_asm_file(root, names, index=None):
    """(path, name) of the unit whose INCLUDE_ASM names one of NAMES, or None."""
    index = include_asm_index(root) if index is None else index
    return next(((index[n], n) for n in names if n in index), None)


def where(root, name, addr, index=None):
    """('unit', path, asm_name) | ('plain', path, None): where FUNC's C goes."""
    names = [name, f"sub_{addr:08X}"]
    # a drafted function's INCLUDE_ASM sits in its NONMATCHING #else: that unit is still its home
    hit = include_asm_file(root, names, index) or include_asm_file(root, names, include_asm_index(root, True))
    if hit:
        return "unit", hit[0], hit[1]
    # a function that matches already (phase 3: a depinned rewrite) lands back in the unit defining it
    defined = defining_unit(root, names)
    if defined:
        return "unit", defined, None
    tools = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if tools not in sys.path:
        sys.path.insert(0, tools)
    from source_layout import new_source
    path = new_source(addr, name, root)
    return "plain", path, None


def defining_unit(root, names):
    """The src/ C file that defines one of NAMES outside a NONMATCHING draft, or None."""
    for path in sorted(glob.glob(os.path.join(root, "src", "**", "*.c"), recursive=True)):
        text = open(path).read()
        if not any(n in text for n in names):
            continue
        plain = without_drafts(text)
        if any(definition_span(plain, n) for n in names):
            return os.path.relpath(path, root)
    return None


def without_definition(text, name):
    """TEXT with NAME's definition (and the comment lines directly above it) cut out."""
    sp = definition_span(text, name)
    return text[:sp[0]] + text[sp[1]:] if sp else text


def csv_rows(root):
    path = os.path.join(root, "symbols", "functions.csv")
    lines = open(path).read().splitlines()
    return path, lines


def csv_name(root, addr):
    _, lines = csv_rows(root)
    for ln in lines[1:]:
        if ln.split(",")[0].upper() == f"{addr:08X}":
            return ln.split(",")[1]
    return None


def name_in_use(root, name):
    """Files that spell NAME (as a whole word), and whether functions.csv has it."""
    _, lines = csv_rows(root)
    in_csv = any(ln.split(",")[1:2] == [name] for ln in lines[1:])
    pat = re.compile(r"\b%s\b" % re.escape(name))
    code = lambda t: re.sub(r"/\*.*?\*/|//[^\n]*", "", t, flags=re.S)  # a name in a comment is not a use
    return in_csv, [os.path.relpath(p, root) for p in sources(root) if pat.search(code(open(p).read()))]


def rename(root, addr, old, new, mode="thumb", note=None, confidence="low", dry=False):
    """Name the function at ADDR NEW: its functions.csv row (added if it has none), and every spelling
    of OLD or sub_ADDR in src/ and include/ (definitions, calls, declarations, INCLUDE_ASM lines).
    `#define X sub_ADDR` aliases are dropped (the csv name replaces them) and X renamed too.
    Returns [(file, replacements)]."""
    if not IDENT.match(new):
        raise ValueError(f"{new}: not a C identifier")
    label = f"sub_{addr:08X}"
    in_csv, users = name_in_use(root, new)
    # a file that already aliases NEW to this function (`#define NEW sub_ADDR`) is not a collision
    alias = re.compile(r"^#define[ \t]+%s[ \t]+%s\b" % (re.escape(new), label), re.M)
    users = [u for u in users if not alias.search(open(os.path.join(root, u)).read())]
    if in_csv and csv_name(root, addr) == new:  # already this function's name: only the spellings change
        in_csv = False
    if in_csv or (users and new != old):
        raise ValueError(f"{new} is already used: " + ", ".join((["functions.csv"] if in_csv else []) + users[:5]))
    olds = {old, label}
    changed = []
    for p in sources(root):
        text = open(p).read()
        if not any(o in text for o in olds):
            continue
        for alias in re.findall(r"^#define[ \t]+(\w+)[ \t]+%s[ \t]*(?://[^\n]*)?$" % label, text, re.M):
            olds.add(alias)
    pat = re.compile(r"\b(%s)\b" % "|".join(re.escape(o) for o in sorted(olds, key=len, reverse=True)))
    for p in sources(root):
        text = open(p).read()
        if not pat.search(text):
            continue
        out = re.sub(r"^#define[ \t]+\w+[ \t]+%s[ \t]*(?://[^\n]*)?\n" % label, "", text, flags=re.M)
        out, n = pat.subn(new, out)
        if out != text:
            changed.append((os.path.relpath(p, root), n))
            if not dry:
                open(p, "w").write(out)
    path, lines = csv_rows(root)
    key = f"{addr:08X}"
    i = next((i for i, ln in enumerate(lines[1:], 1) if ln.split(",")[0].upper() == key), None)
    if i is not None:
        cols = lines[i].split(",", 5)
        cols[1] = new
        if note is not None:
            cols[5:] = [note.replace(",", ";")]
        lines[i] = ",".join(cols)
    else:
        row = f"{key},{new},{mode},{confidence},src-alias,{(note or '').replace(',', ';')}"
        j = next((j for j, ln in enumerate(lines[1:], 1) if ln.split(",")[0].upper() > key), len(lines))
        lines.insert(j, row)
    if not dry:
        open(path, "w").write("\n".join(lines) + "\n")
    changed.append(("symbols/functions.csv", 1))
    return changed


def single_use_macros(text, path=None):
    """Statement macros TEXT uses at their only site in the tree (tools/statement_macros.py).
    PATH is the file TEXT replaces, so its copy on disk is not counted as a second use."""
    tools = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    if tools not in sys.path:
        sys.path.insert(0, tools)
    from statement_macros import single_use_in
    return single_use_in(text, exclude=path)


def concessions(text, path=None):
    """(TEXT with its MATCHING_CONCESSION marker brought up to date, pins, other concessions):
    the kinds in tools/concessions.py, less the ones a concession-ok comment excuses. A statement
    macro used at only one site in the tree counts as one; PATH is the file TEXT replaces."""
    tools = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if tools not in sys.path:
        sys.path.insert(0, tools)
    import concessions as kinds
    rel = os.path.relpath(path, os.path.dirname(tools)) if path else None
    found = kinds.counted(kinds.sites(text, rel, single_use=frozenset(single_use_macros(text, path)),
                                      kinds=kinds.SCORED))
    flags = kinds.cflags(text, rel)
    found += kinds.counted([flags] if flags else [])
    pins = sum(s.kind == "pin" for s in found)
    bars = len(found) - pins + sum(not ok for ok in kinds.aliases(text, rel).values())
    if (pins or bars) and MARKER not in text:
        text = MARKER + "\n" + text
    if not (pins or bars) and MARKER in text:
        text = re.sub(r"^// MATCHING_CONCESSION: register-pinning\n", "", text, flags=re.M)
    if pins or bars:
        text = refresh_function_markers(text, rel)
    return text, pins, bars


def refresh_function_markers(text, rel=None):
    """TEXT without the per-function MATCHING_CONCESSION markers (tools/merge_unit.py puts one
    above each pinned function of a merged unit) whose function holds no concession any more,
    directly or through a helper (tools/progress.py unit_scores decides)."""
    # comments, blank lines and macro definitions may stand between the marker and its function
    between = r"(?:[ \t]*(?://[^\n]*|/\*.*?\*/[ \t]*|#[ \t]*define(?:[^\n]*\\\n)*[^\n]*)?\n)*?"
    marker = re.compile(r"^%s\n(?=%s[A-Za-z_][^\n;=(#]*?\b(\w+)\s*\([^;{]*\)\s*\{)" % (re.escape(MARKER), between),
                        re.M | re.S)
    found = [(m.start(), m.end(), m.group(1)) for m in marker.finditer(text)]
    if not found:
        return text
    tools = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if tools not in sys.path:
        sys.path.insert(0, tools)
    from progress import header_helpers, unit_scores
    scores = unit_scores(without_drafts(text), [n for _, _, n in found], rel, header_helpers())
    for start, end, name in reversed(found):
        if name not in scores:
            text = text[:start] + text[end:]
    # a unit-level concession (a single-use macro, a CFLAGS override) is not in unit_scores: the unit
    # keeps one marker while concessions() counts any
    return text if MARKER in text else MARKER + "\n" + text


def without_drafts(text):
    """TEXT without the #ifdef NONMATCHING branches, which the default build never compiles."""
    out, depth = [], 0  # depth > 0: inside a NONMATCHING branch, counting nested #if lines
    for line in text.splitlines(keepends=True):
        word = line.strip().split(None, 1)[0] if line.strip() else ""
        if depth:
            if word in ("#if", "#ifdef", "#ifndef"):
                depth += 1
            elif word == "#endif" or word == "#else" and depth == 1:
                depth -= 1
                if word == "#endif" and depth == 0:
                    out.append(line)
            continue
        if re.match(r"\s*#\s*ifdef\s+NONMATCHING\b", line):
            depth = 1
            continue
        out.append(line)
    return "".join(out)


def added_concessions(before, after, path=None):
    """(pins, barriers) that the compiled code of AFTER has beyond BEFORE (drafts don't count).
    PATH is the unit both versions belong to."""
    _, p0, b0 = concessions(without_drafts(before), path)
    _, p1, b1 = concessions(without_drafts(after), path)
    return max(p1 - p0, 0), max(b1 - b0, 0)


def added_warnings(before, after, path=None):
    """Return added warning counts and any source that prevented compiler comparison."""
    tools = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if tools not in sys.path:
        sys.path.insert(0, tools)
    import concessions as kinds
    rel = os.path.relpath(path, os.path.dirname(tools)) if path else None

    def count(text):
        out = {}
        text = without_drafts(text)
        found = kinds.sites(text, rel, kinds=kinds.WARN)
        if rel:  # literal-param reads its calls from the tree, with this text in the file's place
            found += kinds.literal_argument_sites(rel, text)
            found += kinds.helper_sites(rel, text)
        for s in kinds.warnings(found):
            out[s.kind] = out.get(s.kind, 0) + s.weight
        return out
    old, new = count(before), count(after)
    compiler_failure = None
    import deadcode
    if rel and rel.endswith(".c") and deadcode.available():  # the two kinds only a compile finds
        os.makedirs(deadcode.CACHE, exist_ok=True)
        compiler_counts = []
        for version, text in (("previous", without_drafts(before)), ("candidate", without_drafts(after))):
            if not text.strip():
                compiler_counts.append({})
                continue
            tmp = os.path.join(deadcode.CACHE, f"_land_{os.getpid()}.c")
            with open(tmp, "w") as stream:
                stream.write(text)
            try:
                counts = {}
                for kind, _ in {(s[0], s[2]) for s in deadcode.compile_unit(os.path.relpath(tmp, deadcode.ROOT))}:
                    counts[kind] = counts.get(kind, 0) + 1
                compiler_counts.append(counts)
            except RuntimeError:
                compiler_failure = version
                break
            finally:
                os.remove(tmp)
        if compiler_failure is None:
            old.update(compiler_counts[0])
            new.update(compiler_counts[1])
    added = {k: n - old.get(k, 0) for k, n in new.items() if n > old.get(k, 0)}
    moved = new.get("literal-param", 0) - old.get("literal-param", 0)
    parked = sum(new.get(k, 0) - old.get(k, 0) for k in ("literal-local", "const-local"))
    if moved * parked < 0:
        added["possible local/argument transfers"] = min(abs(moved), abs(parked))
    return added, compiler_failure


def warning_note(func, added):
    what = ", ".join(f"{n} {k}" for k, n in added.items())
    return (f"{func}: this match adds linter warnings: {what}.\n"
            "A warning is C a person plausibly would not have written (python3 tools/concessions.py FILE lists them).\n"
            "Rewrite it the way the original would have been written. Only when you can argue the original authors\n"
            "wrote it this way, add `// concession-ok(kind): reason`; a reason about the compiler is rejected.")


def pin_refusal(func, pins, bars, unit):
    what = " and ".join(x for x in (f"{pins} register pin{'s' * (pins != 1)}" if pins else "",
                                    f"{bars} other concession{'s' * (bars != 1)} (asm barriers, empty "
                                    "bodies, volatile locals, ...; tools/concessions.py)" if bars else "") if x)
    return (f"{func}: not landed: this match adds {what}.\n"
            "Pins are a last resort: the project is removing them (phase 3), so each one is work to undo later,\n"
            "and the C that gives the same allocation has usually turned out easier to find than it looked.\n"
            f"  scope.py {unit} pins       what removing each one costs, and the free ones\n"
            "  docs/WORKER.md \"Stay on a function until it matches\"   the approaches to try first\n"
            "If you have tried those and the function still needs them, land it anyway with --allow-pins:\n"
            "the unit gets the MATCHING_CONCESSION marker and counts under With concessions. Say why in its note.")


def context_key(text):
    """Whitespace-insensitive unit context, preserving string/character literal contents."""
    text = re.sub(r"^// scope: (?:write|put) .*\n", "", text, flags=re.M)
    tokens = re.findall(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\s+|.', text, re.S)
    return "".join(t for t in tokens if not t.isspace())


def only_additions(now, draft):
    """The number of non-blank lines DRAFT adds to NOW when every other line of NOW is kept in order
    (whitespace ignored), else None: a draft that only adds a helper or declaration outside FUNC."""
    import difflib
    a = [ln.strip() for ln in now.splitlines() if ln.strip()]
    b = [ln.strip() for ln in draft.splitlines() if ln.strip()]
    added = 0
    for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if op == "insert":
            added += j2 - j1
        elif op != "equal":
            return None
    return added


def merge(current, base, draft):
    """Three-way merge of a unit: the draft was made from BASE; CURRENT is the file now. None on conflict."""
    if current == base:
        return draft
    with tempfile.TemporaryDirectory() as tmp:
        a, b, c = (os.path.join(tmp, n) for n in ("cur", "base", "new"))
        open(a, "w").write(current)
        open(b, "w").write(base)
        open(c, "w").write(draft)
        if subprocess.run(["git", "merge-file", a, b, c]).returncode:
            return None
        return open(a).read()


TYPE_WORDS = {"void", "char", "short", "int", "long", "unsigned", "signed", "float", "double", "const",
              "volatile", "u8", "u16", "u32", "u64", "s8", "s16", "s32", "s64", "vu8", "vu16", "vu32", "bool8",
              "bool16", "bool32", "uintptr_t", "size_t"}


def prototype(texts, name):
    """The definition head `RET NAME(PARAMS)` from the first declaration of NAME in TEXTS, with names
    given to unnamed parameters (arg0, arg1, ...); None when nothing declares it."""
    pat = re.compile(r"^[ \t]*((?:extern\s+)?[A-Za-z_][\w \t*]*?)\b%s\s*\(([^;{}]*)\)\s*;" % re.escape(name), re.M)
    for text in texts:
        m = pat.search(re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S))
        if not m:
            continue
        ret = re.sub(r"\bextern\s+", "", m.group(1)).strip()
        params = [p.strip() for p in re.split(r",(?![^()]*\))", m.group(2))] if m.group(2).strip() else ["void"]
        out = []
        for i, p in enumerate(params):
            words = re.findall(r"[A-Za-z_]\w*", p)
            named = (p != "void" and "(" not in p and words and words[-1] not in TYPE_WORDS
                     and not p.rstrip().endswith("*") and not re.search(r"\b(?:struct|union|enum)\s+\w+\s*$", p))
            out.append(p if p == "void" or named or "(" in p else f"{p} arg{i}".replace("* arg", "*arg"))
        return f"{ret}{'' if ret.endswith('*') else ' '}{name}({', '.join(out)})"
    return None


def stub_unit(text, asm_name, func, headers=()):
    """TEXT (a unit) with FUNC's INCLUDE_ASM line replaced by an empty definition to write the C in
    (with the signature a declaration in the unit or its headers gives, else void(void))."""
    head = prototype([text, *headers], func) or prototype([text, *headers], asm_name) or f"void {func}(void)"
    head = head.replace(asm_name, func) if asm_name != func else head
    stub = (f"// scope: write {func} here (`scope.py rom {func}` for the ROM listing)\n"
            f"{head}\n{{\n}}\n")
    for m in INCLUDE_ASM.finditer(text):
        if m.group(1) == asm_name:
            return text[:m.start()] + stub + text[m.end():]
    return None


def definition_names(text, name):
    """Spellings of NAME accepted in TEXT, including legacy ROM-label aliases."""
    names = [name]
    if re.fullmatch(r"sub_[0-9A-Fa-f]{8}", name):
        # Matching units may still spell the definition with a file-local ROM label alias.
        names.extend(re.findall(r"^[ \t]*#define[ \t]+(\w+)[ \t]+%s[ \t]*(?://[^\n]*)?$"
                                % re.escape(name), text, re.M))
    return names


def definition_match(text, name):
    """Match NAME's definition header using the same aliases as definition_span."""
    spellings = "|".join(map(re.escape, definition_names(text, name)))
    # clang-format can put a pointer return type on the preceding line. Only
    # declaration words and pointer stars may cross a line boundary here.
    head = r"^[A-Za-z_](?:[^\n;=()]*|[\w \t*]*\n[\w \t*\n]*)"
    return re.search(head + r"\b(?P<name>%s)\s*\([^;{]*\)\s*\{" % spellings, text, re.M)


def changed_line_ranges(old, new):
    """1-based inclusive (first, last) line ranges of NEW that differ from OLD, for `clang-format
    --lines`: land formats only what it changed, so the unit's other hand-formatted functions keep
    their layout (formatting the whole file rewrapped all of demo_manager.c). None: format it all
    (a new file). []: nothing changed."""
    if old is None:
        return None
    import difflib
    a, b = old.splitlines(), new.splitlines()
    ranges = []
    for tag, _, _, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag in ("replace", "insert") and j2 > j1:
            ranges.append((j1 + 1, j2))
    return ranges


def format_command(fmt, path, ranges):
    """The clang-format command line for PATH limited to RANGES (changed_line_ranges), or None when
    there is nothing to format."""
    if ranges == []:
        return None
    cmd = [fmt, "-i"]
    for first, last in ranges or ():
        cmd.append(f"--lines={first}:{last}")
    return cmd + [path]


def definition_span(text, name):
    """(start, end) of NAME's definition in TEXT, comment lines directly above included, or None."""
    m = definition_match(text, name)
    if not m:
        return None
    depth, i = 0, text.index("{", m.start())
    while i < len(text):
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        i += 1
        if depth == 0:
            break
    end = i + 1 if text[i:i + 1] == "\n" else i
    start = m.start()
    while start:
        prev = text.rfind("\n", 0, start - 1) + 1
        if not text[prev:start].lstrip().startswith("//"):
            break
        start = prev
    return start, end


def seed_from_twin(text, twin, func, others):
    """A one-function draft from the twin's file: TWIN renamed to FUNC, OTHERS (the file's other
    non-static functions and INCLUDE_ASM lines) removed; the structs, declarations and helpers stay."""
    for o in others:
        # a function the file defines under a `#define ALIAS sub_ADDR` alias is spelled ALIAS there
        aliases = re.findall(r"^#define[ \t]+(\w+)[ \t]+%s\b.*$" % re.escape(o), text, re.M)
        for name in [o] + aliases:
            sp = definition_span(text, name)
            if sp:
                text = text[:sp[0]] + text[sp[1]:]
        text = re.sub(r"^#define[ \t]+\w+[ \t]+%s\b.*\n" % re.escape(o), "", text, flags=re.M)
    text = INCLUDE_ASM.sub("", text)
    text = re.sub(r"#ifdef NONMATCHING\n.*?#endif\n?", "", text, flags=re.S)
    return re.sub(r"\b%s\b" % re.escape(twin), func, text)


def unwrap(text, func, addr):
    """The matching C without its #ifdef NONMATCHING / #else INCLUDE_ASM / #endif wrapper and fuzzy notes."""
    for m in re.finditer(r"#ifdef NONMATCHING\n(.*?)#else\n(.*?)#endif\n?", text, re.S):
        names = re.findall(r'INCLUDE_ASM\(\s*"[^"]*"\s*,\s*(\w+)\s*\)', m.group(2))
        if func in names or "sub_" + addr in names:
            body = "".join(ln for ln in m.group(1).splitlines(True)
                           if not re.match(r"\s*// (fuzzy:|Remaining differences)", ln))
            # a block can hold several functions (one file-wide #ifdef): the others stay nonmatching,
            # each in its own #ifdef NONMATCHING / #else INCLUDE_ASM / #endif
            for other in names:
                if other in (func, "sub_" + addr):
                    continue
                d = re.search(r"^[A-Za-z_][^\n;=]*\b" + other + r"\s*\([^;{]*\)\s*\{.*?^\}\n", body, re.S | re.M)
                if not d:
                    return None
                start = d.start()
                while True:  # take the comment lines directly above the definition along
                    prev = body.rfind("\n", 0, start - 1) + 1
                    if start == 0 or not body[prev:start].lstrip().startswith("//"):
                        break
                    start = prev
                inc = re.search(r'INCLUDE_ASM\(\s*"[^"]*"\s*,\s*' + other + r"\s*\);", m.group(2)).group(0)
                body = (body[:start] + "#ifdef NONMATCHING\n" + body[start:d.end()] + "#else\n" + inc
                        + "\n#endif\n" + body[d.end():])
            return text[:m.start()] + body + text[m.end():]
    return None


def wrap_nonmatching(text, func, asm_name, fuzzy, shape=None):
    """TEXT with FUNC's definition inside `#ifdef NONMATCHING` (its fuzzy score first, as check.py
    --record writes it) and `INCLUDE_ASM` in the `#else`, so the default build keeps the ROM's bytes."""
    sp = definition_span(text, func)
    if not sp:
        return None
    # A non-inline static helper only FUNC uses would still be emitted by the default build and
    # shift every later address, so it moves into the block with FUNC.
    spans = {func: sp}
    for name in re.findall(r"^static\s+(?![^\n(]*\binline\b)[^\n;=(]*?\b(\w+)\s*\([^;{]*\)\s*\{", text, re.M):
        if name != func and definition_span(text, name):
            spans[name] = definition_span(text, name)
    private = set(spans) - {func}
    while True:
        inside = [spans[n] for n in private | {func}]
        leaked = {n for n in private
                  if any(not any(a <= m.start() < b for a, b in inside)
                         for m in re.finditer(r"\b%s\b" % re.escape(n), text))}
        if not leaked:
            break
        private -= leaked
    moved = sorted([spans[n] for n in private], key=lambda s: s[0])
    body = "".join(text[a:b].rstrip("\n") + "\n\n" for a, b in moved) + text[sp[0]:sp[1]].rstrip("\n") + "\n"
    note = f"// fuzzy: {fuzzy:.1f}%\n" + (f"// scope shape {shape} (differences once low registers are set aside)\n"
                                           if shape else "")
    block = (f"#ifdef NONMATCHING\n{note}{body}#else\n"
             f'INCLUDE_ASM("asm/nonmatching", {asm_name});\n#endif\n')
    out, at = "", 0
    for a, b in sorted(moved + [sp]):
        out += text[at:a] + (block if (a, b) == sp else "")
        at = b
    return out + text[at:]

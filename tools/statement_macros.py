"""Statement macros without a family: a `do { ... } while (0)` macro the tree does not share.

A statement macro is ordinary C when the original plausibly had it. The evidence is a family:
the same macro used by several independent functions in more than one file. A
`do { } while (0)` steers agbcc (flow weights the references inside it by loop depth, its loop
notes stop regmove's and cse's scans; scope README fact 26), so a macro written for one function
is a priority knob in disguise and counts as a barrier, like an empty `do { } while (0)`.
tools/progress.py, tools/scope/land.py and the matchsearch evaluator count it as one.

The family rule (FAMILY_USERS, FAMILY_FILES): a statement macro is legitimate only when at
least FAMILY_USERS distinct users call it, spread over at least FAMILY_FILES files. A user is a
top-level function body (calling the macro three times in the one function that needs the loop
is still one user), or a #define that expands it (each counts on its own). A use inside a
header's static inline counts once, for the header, however many units include it. Fewer users
or files is an error at every use: no comment can excuse it, only more real users.

Limit: counting cannot tell an original macro from a knob reused at many sites.
PARTICLE_RANDOM_READ_SAMPLE passes the count, yet its loop is needed at 15 of its 17 sites and
breaks 43% of the plain reads of the same body elsewhere (notes/do-while-macros_2026-12-06.md).
"""
from __future__ import annotations

import functools
import hashlib
import json
import os
import re
import stat
from contextlib import suppress
from pathlib import Path
from tempfile import NamedTemporaryFile

from source_layout import is_upstream

ROOT = Path(__file__).resolve().parents[1]
ROOTS = ("src", "include")
# library and SDK sources are the original authors' code: their macros are never knobs


_COMMENTS = re.compile(r'"(?:\\.|[^"\\\n])*"|/\*.*?\*/|//[^\n]*', re.S)
_DEFINE = re.compile(r'^[ \t]*#[ \t]*define[ \t]+(\w+)\(((?:[^\n]*\\\n)*[^\n]*)', re.M)
_DO_WHILE = re.compile(r'\bdo\b.*\bwhile\s*\(\s*0\s*\)', re.S)


def _strip(text: str) -> str:
    return _COMMENTS.sub(lambda m: m.group(0) if m.group(0).startswith('"') else " ", text)


_DIRECTIVE = re.compile(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', re.M)
_QUOTED = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'')


def _users(text: str):
    """pos -> the user a call at pos belongs to: the top-level { } block (function body) around
    it, or the position itself outside one (a use inside a #define counts on its own)."""
    blank = lambda m: " " * len(m.group(0))  # noqa: E731
    code = _QUOTED.sub(blank, text)
    directives = [(m.start(), m.end()) for m in _DIRECTIVE.finditer(code)]
    code = _DIRECTIVE.sub(blank, code)
    blocks, depth, start = [], 0, 0
    for i, ch in enumerate(code):
        if ch == "{":
            if depth == 0:
                start = i
            depth += 1
        elif ch == "}" and depth:
            depth -= 1
            if depth == 0:
                blocks.append((start, i))

    def user(pos):
        if not any(a <= pos < b for a, b in directives):
            for a, b in blocks:
                if a < pos < b:
                    return a
        return ("site", pos)
    return user


# keys in a file's use counts besides plain macro names (never valid C identifiers)
FUNCTIONS = "fn:"  # FUNCTIONS + name: distinct functions (or #define sites) that call name
SIMPLE = "one:"  # SIMPLE + name: name is a single-statement wrapper defined in this file
FILES = "file:"  # FILES + name: 1 per file that calls name (summed: files calling it)

# the family rule: a statement macro needs this many users in this many files
FAMILY_USERS = 3
FAMILY_FILES = 2
_CONTROL = re.compile(r'\b(?:if|else|for|while|do|switch|goto|return|break|continue)\b')


def _simple_body(body: str) -> bool:
    """True when a statement macro's do { } while (0) wraps one plain statement."""
    m = re.search(r'\bdo\b\s*\{(.*)\}\s*while\s*\(\s*0\s*\)', body.replace("\\\n", " "), re.S)
    if not m:
        return False
    inner = _QUOTED.sub('""', m.group(1)).strip()
    return (inner.count(";") == 1 and inner.endswith(";") and "{" not in inner
            and not _CONTROL.search(inner))


def scan(text: str) -> tuple[set[str], dict[str, int]]:
    """(statement macros TEXT defines, {name: uses}) for one file; a definition is not a use.
    The counts also hold FUNCTIONS + name (functions using it) and SIMPLE + name (defined
    here as a single-statement wrapper)."""
    text = _strip(text)
    defines = [m for m in _DEFINE.finditer(text) if _DO_WHILE.search(m.group(2))]
    defs = {m.group(1) for m in defines}
    uses: dict[str, int] = {SIMPLE + m.group(1): 1 for m in defines if _simple_body(m.group(2))}
    users: dict[str, set] = {}
    heads = {m.start(1) for m in _DEFINE.finditer(text)}
    user = _users(text)
    for m in re.finditer(r'\b([A-Za-z_]\w*)\s*\(', text):
        if m.start(1) not in heads:
            uses[m.group(1)] = uses.get(m.group(1), 0) + 1
            users.setdefault(m.group(1), set()).add(user(m.start(1)))
    for name, found in users.items():
        uses[FUNCTIONS + name] = len(found)
        uses[FILES + name] = 1
    return defs, uses


def family(name, uses) -> tuple[int, int]:
    """(users, files) of statement macro NAME in the summed counts USES."""
    return uses.get(FUNCTIONS + name, 0), uses.get(FILES + name, 0)


def has_family(name, uses) -> bool:
    users, files = family(name, uses)
    return users >= FAMILY_USERS and files >= FAMILY_FILES


@functools.lru_cache(maxsize=16384)
def _scan_file(path: str, inode: int, mtime_ns: int, ctime_ns: int, size: int):
    defs, uses = scan(Path(path).read_text(errors="replace"))
    return frozenset(defs), tuple(uses.items())


def _sources(root: Path, skip: str | None = None):
    """File identities for the live tree. A long-running search can see additions and edits."""
    root = root.resolve()
    for sub in ROOTS:
        for directory, _, files in os.walk(root / sub):
            folder = os.path.realpath(directory)
            for name in sorted(files):
                if not name.endswith((".c", ".h")):
                    continue
                path = os.path.join(folder, name)
                if path == skip:
                    continue
                info = os.lstat(path)
                target = path
                if stat.S_ISLNK(info.st_mode):
                    target = os.path.realpath(path)
                    if target == skip:
                        continue
                    info = os.stat(path)
                identity = path, info.st_ino, info.st_mtime_ns, info.st_ctime_ns, info.st_size
                yield identity, target, not is_upstream(path)


def _sum_counts(sources, scan_file):
    defs: dict[str, int] = {}
    uses: dict[str, int] = {}
    for identity, _, count_defs in sources:
        defined, calls = scan_file(*identity)
        if count_defs:
            for name in defined:
                defs[name] = defs.get(name, 0) + 1
        for name, count in calls:
            uses[name] = uses.get(name, 0) + count
    return defs, uses


@functools.lru_cache(maxsize=2)
def _counts(sources):
    return _sum_counts(sources, _scan_file)


def _write_cache(cache, document):
    temporary = None
    try:
        with NamedTemporaryFile("w", dir=cache.parent, delete=False) as stream:
            temporary = Path(stream.name)
            json.dump(document, stream, separators=(",", ":"))
        temporary.replace(cache)
        temporary = None
    except OSError:
        pass
    finally:
        if temporary is not None:
            with suppress(OSError):
                temporary.unlink()


def _file_counts(cache, sources, version):
    """Reuse scans for unchanged files when the aggregate census misses."""
    previous = {}
    try:
        saved = json.loads(cache.read_text())
        if saved["version"] == version and isinstance(saved["files"], dict):
            previous = saved["files"]
    except (OSError, ValueError, KeyError, TypeError):
        pass
    files = {}

    def scan_file(path, *identity):
        record = previous.get(path)
        if (isinstance(record, dict) and record.get("identity") == list(identity)
                and isinstance(record.get("defined"), list)
                and all(isinstance(name, str) for name in record["defined"])
                and _valid_counts(record.get("calls"))):
            files[path] = record
            return record["defined"], record["calls"].items()
        defined, calls = _scan_file(path, *identity)
        files[path] = {"identity": identity, "defined": sorted(defined), "calls": dict(calls)}
        return defined, calls

    counts = _sum_counts(sources, scan_file)
    _write_cache(cache, {"version": version, "files": files})
    return counts


def _valid_counts(counts):
    return isinstance(counts, dict) and all(type(n) is int and n > 0 for n in counts.values())


def _census(root, sources):
    cache = root / "build" / "statement-macros.json"
    if not cache.parent.is_dir():
        return _counts(sources)
    fingerprint = hashlib.sha256(Path(__file__).read_bytes())
    version = fingerprint.hexdigest()
    for source in sources:
        fingerprint.update(repr(source).encode())
    key = fingerprint.hexdigest()
    try:
        saved = json.loads(cache.read_text())
        defs, uses = saved["definitions"], saved["uses"]
        if saved["fingerprint"] == key and _valid_counts(defs) and _valid_counts(uses):
            return defs, uses
    except (OSError, ValueError, KeyError, TypeError):
        pass

    defs, uses = _file_counts(cache.with_name("statement-macros-files.json"), sources, version)
    _write_cache(cache, {"fingerprint": key, "definitions": defs, "uses": uses})
    return defs, uses


def corpus(root: Path = ROOT, exclude: Path | None = None) -> tuple[set[str], dict[str, int]]:
    """Statement macros defined and all call-like uses across ROOT's src/ and include/."""
    root = Path(root)
    skip = os.fspath(Path(exclude).resolve()) if exclude else None
    try:
        sources = tuple(_sources(root))
        defs, uses = _census(root, sources)
        if skip is not None:
            defs, uses = _except_source(defs, uses, sources, skip)
            return set(defs), uses
    except (OSError, KeyError):
        if skip is None:
            raise
        # A missing edit target or a file changed after inventorying the tree.
        defs, uses = _counts(tuple(_sources(root, skip)))
    return set(defs), uses.copy()


def _except_source(defs, uses, sources, skip):
    """Subtract the live contributions of the file the candidate replaces."""
    defs, uses = defs.copy(), uses.copy()
    for identity, target, count_defs in sources:
        if target != skip:
            continue
        defined, calls = _scan_file(*identity)
        if count_defs:
            for name in defined:
                defs[name] -= 1
                if not defs[name]:
                    del defs[name]
        for name, count in calls:
            uses[name] -= count
            if not uses[name]:
                del uses[name]
    return defs, uses


def single_use_names(root: Path = ROOT) -> frozenset[str]:
    """Statement macros used somewhere in the current tree that do not meet the family rule
    (FAMILY_USERS users in FAMILY_FILES files). The name is historical: the first rule flagged
    only a macro with one user."""
    defs, uses = corpus(root)
    return frozenset(name for name in defs
                     if uses.get(FUNCTIONS + name, 0) and not has_family(name, uses))


def single_use_in(text: str, exclude: Path | None = None, root: Path = ROOT) -> list[str]:
    """Statement macros TEXT uses that do not meet the family rule once TEXT is in the tree.
    EXCLUDE is the file TEXT will replace, so its old copy on disk is not counted."""
    defs, uses = corpus(root, exclude)
    tdefs, tuses = scan(text)
    found = []
    for name in sorted(defs | tdefs):
        if not tuses.get(FUNCTIONS + name, 0):
            continue
        total = {k: uses.get(k, 0) + tuses.get(k, 0) for k in (FUNCTIONS + name, FILES + name)}
        if not has_family(name, total):
            found.append(name)
    return found

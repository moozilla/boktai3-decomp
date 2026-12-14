#!/usr/bin/env python3
"""Readability census: how hard each C function under src/ is for a person to read.

  python3 tools/readability.py                 totals, then a table per top-level directory
                                               and per unit (source directory)
  python3 tools/readability.py --units N       the N worst units only (default: all)
  python3 tools/readability.py --list [DIR]    the worklist in ROM order, reasons per function
                                               (--class hard|minor|all, default hard and minor)
  python3 tools/readability.py --json          everything, for other tools
  python3 tools/readability.py FILE.c | FUNC   one file or one function, every finding with
                                               its line
  --no-lint     use the cached linter results even if sources changed (no compiles)

The definition of done this measures (the owner's words, closely): any function can be opened
and it has variable names, does not look like reward-hacked garbage, and a small model pointed at
a boss understands it. docs/READABILITY.md says what each reason means and where the census is
blind.

Every ROM function (symbols/functions.csv, placed by tools/source_layout.py) gets a class:

  clean  no finding
  minor  findings that slow a reader down but do not hide what the code does
  hard   a reader cannot tell what some of the data is (placeholder names, raw byte offsets,
         address-named symbols) or the C is steered (linter errors and the strong warnings)

Findings come from a real parse (pycparser, with the project's typedef names seeded) of each
function as written, so spacing, parentheses, line breaks and local renames that keep the
same shape change nothing. Two rules keep the census from being gamed by moving text around:

* A static inline helper's or a macro's findings count again in every function that calls it
  ("via Helper"), so hiding an offset or a steering constant in a helper does not clean the
  caller. The worklist names the helper once.
* Steering is what tools/concessions.py reports (its output is read, its logic is not copied);
  the compiler-derived kinds there cannot be respelled away.

Length and nesting are reported as context only. A missing comment is not a finding.

Cache: build/readability/ holds one JSON per source file keyed by its content hash, and the
linter's lines per file keyed by the file's hash and a fingerprint of include/. A warm run over
the whole tree takes a few seconds; a cold one is bounded by the linter (about 90 s on 3 jobs).
"""
from __future__ import annotations

import argparse
import ast as pyast
import csv
import hashlib
import json
import os
import re
import subprocess
import sys
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools"
sys.path.insert(0, str(TOOLS))

try:
    from pycparser import c_ast
    from pycparser.c_parser import CParser
    from pycparser.c_parser import ParseError
except ImportError:  # the project venv has it
    _VENV = ROOT / "build" / "venv" / "bin" / "python"
    if _VENV.exists() and not os.environ.get("READABILITY_REEXEC"):
        os.environ["READABILITY_REEXEC"] = "1"
        os.execv(str(_VENV), [str(_VENV), *sys.argv])
    sys.exit("readability.py needs pycparser (build/venv: sh tools/setup.sh)")

VERSION = 14 # bump when pass-1 facts change: invalidates the per-file cache
CACHE = ROOT / "build" / "readability"

# --------------------------------------------------------------------------------------------
# Reasons. Each has a class weight; a function's class is decided by `classify`.

REASONS = {
    # hard: the data has no name, or the C is steered
    "placeholder-name": "a local, parameter or struct type with a placeholder name (arg0, sp10, "
                        "var_4, temp, unk, struct A, a single letter that is not a loop counter, "
                        "a coordinate or a pointer named p)",
    "placeholder-field": "a struct member named by its offset (unk1C, field_0x20, pad, unknown3C, w13c)",
    "raw-offset": "a byte offset reached through a pointer cast ((u8 *)p + 0x1C, ((u8 *)p)[8]) or "
                  "through a cast to a view struct that pads its way to a member",
    "address-name": "a called function or global still named by its address (sub_08..., gUnknown_...)",
    "steering": "a linter error or strong warning in the function (tools/concessions.py)",
    # minor: slows a reader, does not hide the meaning
    "parked-constant": "a literal parked in a local (the linter's literal-local warning)",
    "partial-type": "a struct type that opens with unknown bytes (u8 unk00[0x18]), so part of "
                    "the object has no members",
    "offset-field": "a member whose name carries its offset (counter2AC, flags6D4)",
    "view-cast": "a cast to another struct view, a struct passed as bytes, or a pointer passed as "
                 "an integer, to reach a member or satisfy a prototype",
    "magic-number": "a literal where a named constant for that value is used in the same role "
                    "elsewhere and is visible from this file",
    "numbered-name": "the function itself is named by an index (UpdateState26Command, KindFiveEntryFour)",
    "numbered-callee": "a called function or global named by an index",
    "goto": "a goto",
    "case-value": "inside `case K:` of `switch (v)`, v is copied where K is meant (`p->stateFrame = "
                  "state;` in `case 0:`): the value is a known constant, written as a variable",
    "unparsed": "the parser could not read the function; findings are from tokens only",
    # context: reported, no weight
    "constant-argument": "a constant argument to a small bit helper (the linter's literal-param); "
                         "the call reads as ordinary C, so it does not change the class",
}
HARD = ("placeholder-name", "placeholder-field", "raw-offset", "address-name", "steering")
MINOR = ("parked-constant", "offset-field", "partial-type", "view-cast", "magic-number", "numbered-name",
         "numbered-callee", "goto", "unparsed", "case-value")
CONTEXT = ("constant-argument",)
# Points per site, and the most points one reason gives a function.
WEIGHT = {"placeholder-name": (2, 6), "placeholder-field": (2, 6), "raw-offset": (3, 6),
          "address-name": (3, 6), "steering": (3, 6), "parked-constant": (2, 4),
          "offset-field": (1, 2), "partial-type": (1, 1), "view-cast": (1, 2), "magic-number": (1, 2),
          "numbered-name": (2, 2), "numbered-callee": (1, 1), "goto": (1, 3), "unparsed": (1, 1), "case-value": (1, 2),
          "constant-argument": (0, 0)}
HARD_AT = 4  # points at which a function is hard
# The linter's kinds that are parked constants rather than steering a reader must decode.
LINT_REASON = {"literal-local": "parked-constant", "literal-param": "constant-argument"}
# What a helper or macro passes on to every caller: what it hides, not how it names things
# (a static helper's own names are reported on the helper itself).
VIA = {"raw-offset", "steering", "parked-constant", "constant-argument", "address-name"}

PLACEHOLDER = re.compile(
    r"(?:var(?:_?[0-9A-Fa-f]+)?|sp[0-9A-Fa-f]*[0-9][0-9A-Fa-f]*|v\d+|te?mp\d*|arg_?\d+|"
    r"unk(?:nown)?_?(?:0x)?[0-9A-Fa-f]*|dummy\w*|new_var\w*|fake\w*|field_?(?:0x)?[0-9A-Fa-f]+|"
    r"r\d{1,2}|local_?\d+|param_?\d+|in_\w+|[A-Za-z]|"
    r"(?:value|val|data|ptr|tmp|temp|var|arg|param|res|ret|obj|reg|word|half|byte)_?\d+)\Z")
# Single letters a person uses for a loop counter, a coordinate or the object being worked on.
LETTERS_OK = set("ijknxyzp")
# A struct tag that names nothing: struct A, struct Unk1C, struct Struct_0203.
PLACEHOLDER_TYPE = re.compile(r"(?:struct|union) (?:[A-Za-z]|Unk\w*|Unknown\w*|Struct_?\w*|Anon\w*|Dummy\w*)\Z")
FIELD_PLACEHOLDER = re.compile(
    r"(?:unk(?:nown)?|field|pad|filler|byte|word|dword|half|hword|data|b|h|w|x|f|u|s|gap)"
    r"_?(?:0x)?[0-9A-Fa-f]*[0-9][0-9A-Fa-f]*\Z|(?:unk(?:nown)?|pad|padding|filler)\Z")
# A role word followed by a hex offset of two or more digits: counter2AC, flags6D4.
FIELD_OFFSET = re.compile(r"[a-z][A-Za-z]*?[a-z](?:_?(?:0x)?)([0-9A-F]{2,4})\Z")
ADDRESS_NAME = re.compile(
    r"(?:sub|func|fun|loc|unk|data|D|gUnk|gUnknown|sUnk|sUnknown|byte|word|dword|off|LAB|DAT)"
    r"_[0-9A-Fa-f]{6,8}\Z|\w*_?0[2389][0-9A-F]{6}\Z|g?Unk(?:nown)?_\w+\Z")
# A name made of an index: State26Command, Loop48B, KindFiveEntryFour, SevenSixFive.
_SPELLED = (r"(?:Zero|One|Two|Three|Four|Five|Six|Seven|Eight|Nine|Ten|Eleven|Twelve|Thirteen|"
            r"Fourteen|Fifteen|Sixteen|Seventeen|Eighteen|Nineteen|Twenty|Thirty|Forty)")
_INDEX_WORD = (r"(?:State|Variant|Mode|Kind|Type|Animations?|Anim|Motion|Action|Entry|Case|Phase|"
               r"Step|Slot|Frame|Command|Sequence|Part|Field|Counter|Loop|Handler|Table|Callback|"
               r"Behavior|Stage|Tag|Pose|Flags?|Value|Index|Id|Cue|Event|Song|Item|Option|Proc|"
               r"Thunk|Func)")
NUMBERED = re.compile(_INDEX_WORD + r"_?(?:[0-9A-F]*[0-9][0-9A-F]*|(?:%s)+(?!Shot|Direction|Phase|Way))"
                      r"(?=[A-Z_]|\Z)|%s%s(?=[A-Z_]|\Z)" % (_SPELLED, _SPELLED, _SPELLED))
BYTE_TYPES = {"u8", "s8", "char", "vu8", "vs8", "unsigned char", "signed char", "uint8_t"}
INT_TYPES = BYTE_TYPES | {"u16", "s16", "u32", "s32", "vu16", "vs16", "vu32", "vs32", "int",
                          "unsigned int", "short", "unsigned short", "unsigned", "long",
                          "unsigned long", "uint16_t", "uint32_t", "int16_t", "int32_t"}
NOT_NAMED = {"TRUE", "FALSE", "NULL", "true", "false", "FRUE"}

# --------------------------------------------------------------------------------------------
# Text: comments and strings blanked, preprocessor conditionals resolved as the matching
# build sees them (UBFIX and NONMATCHING undefined), other directives blanked. Line numbers hold.

_NONCODE = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|/\*.*?\*/|//(?:\\\n|[^\n])*', re.S)


def blank_comments(text: str) -> str:
    def repl(m):
        s = m.group(0)
        if s[0] == '"':
            return '"' + " " * (len(s) - 2) + '"'
        if s[0] == "'":
            return s
        return re.sub(r"[^\n]", " ", s)
    return _NONCODE.sub(repl, text)


_DIRECTIVE = re.compile(r"^[ \t]*#[ \t]*(\w+)(.*)$")


def resolve_conditionals(code: str) -> str:
    """Blank directives and the lines of inactive branches. `#ifdef X` is taken only for X
    defined earlier in the file; `#if 0` is inactive; any other `#if` takes its first branch."""
    out, stack = [], []  # stack of [active, taken]
    defined: set[str] = set()
    lines = code.split("\n")
    i = 0
    while i < len(lines):
        line = lines[i]
        group = [line]
        while group[-1].rstrip().endswith("\\") and i + 1 < len(lines):
            i += 1
            group.append(lines[i])
        i += 1
        m = _DIRECTIVE.match(line)
        active = all(a for a, _ in stack)
        if not m:
            out.extend(group if active else [""] * len(group))
            continue
        word, rest = m.group(1), m.group(2).strip()
        if word in ("if", "ifdef", "ifndef"):
            if word == "ifdef":
                cond = rest.split()[0] in defined if rest else False
            elif word == "ifndef":
                cond = rest.split()[0] not in defined if rest else True
            else:
                cond = not re.fullmatch(r"0|\(0\)|defined\s*\(?\s*(UBFIX|NONMATCHING)\s*\)?", rest)
            stack.append([cond, cond])
        elif word == "elif" and stack:
            stack[-1][0] = not stack[-1][1] and not re.fullmatch(r"0|\(0\)", rest)
            stack[-1][1] = stack[-1][1] or stack[-1][0]
        elif word == "else" and stack:
            stack[-1][0] = not stack[-1][1]
            stack[-1][1] = True
        elif word == "endif" and stack:
            stack.pop()
        elif word == "define" and active:
            name = re.match(r"(\w+)", rest)
            if name:
                defined.add(name.group(1))
        out.extend([""] * len(group))
    return "\n".join(out)


# --------------------------------------------------------------------------------------------
# Top-level items of a file: function definitions (with their line span), macro-defined
# functions, macros, enum constants and numeric defines.

def _match(code: str, pos: int, open_: str, close: str) -> int:
    depth = 0
    for i in range(pos, len(code)):
        c = code[i]
        if c == open_:
            depth += 1
        elif c == close:
            depth -= 1
            if not depth:
                return i
    return len(code) - 1


def _match_back(code: str, pos: int) -> int:
    """Offset of the `(` that matches the `)` at POS."""
    depth = 0
    for i in range(pos, -1, -1):
        c = code[i]
        if c == ")":
            depth += 1
        elif c == "(":
            depth -= 1
            if not depth:
                return i
    return 0


def _line(code: str, pos: int) -> int:
    return code.count("\n", 0, pos) + 1


def definitions(code: str):
    """[(name, start, body_open, end)] for each function definition in CODE (directives
    already blanked). START is the start of its declaration."""
    out = []
    depth = 0
    item_start = 0
    i, n = 0, len(code)
    while i < n:
        c = code[i]
        if c == "{" and depth == 0:
            j = i - 1
            while j >= 0 and code[j] in " \t\n":
                j -= 1
            end = _match(code, i, "{", "}")
            if j >= 0 and code[j] == ")":
                # step back over parameter lists to the declarator's name
                k = _match_back(code, j)
                while True:
                    m = re.search(r"(\w+)\s*$", code[item_start:k])
                    if m or k <= item_start:
                        break
                    jj = k - 1
                    while jj >= item_start and code[jj] in " \t\n":
                        jj -= 1
                    if jj < item_start or code[jj] != ")":
                        break
                    k = _match_back(code, jj)
                if m and m.group(1) not in ("if", "while", "for", "switch", "sizeof", "return"):
                    out.append((m.group(1), item_start, i, end))
            i = end + 1
            # an initializer or a struct body continues to its `;`
            k = i
            while k < n and code[k] in " \t\n":
                k += 1
            if j >= 0 and code[j] == ")":
                item_start = i
            continue
        if c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
        elif c == ";" and depth == 0:
            item_start = i + 1
        elif c == "\n" and depth == 0:
            # a top-level macro invocation line with no `;` (STATE_COMMAND_WAIT(Name, 0x4a))
            seg = code[item_start:i]
            if re.fullmatch(r"\s*[A-Z][A-Z0-9_]*\s*\(.*\)\s*", seg, re.S):
                item_start = i + 1
        i += 1
    return out


_MACRO_FN = re.compile(r"^[ \t]*([A-Z][A-Z0-9_]+)[ \t]*\([ \t]*(\w+)[^\n;{]*\)[ \t]*$", re.M)
_DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+)(\([^)]*\))?[ \t]*((?:[^\n\\]|\\\n|\\)*)", re.M)
_ENUM = re.compile(r"\benum\b\s*\w*\s*\{([^{}]*)\}", re.S)
_TYPEDEF = re.compile(r"\btypedef\b([^;{}]*(?:\{[^{}]*(?:\{[^{}]*\}[^{}]*)*\}[^;{}]*)?);", re.S)


def typedef_names(code: str) -> set[str]:
    names = set()
    for m in _TYPEDEF.finditer(code):
        body = re.sub(r"\{.*\}", " ", m.group(1), flags=re.S)
        fp = re.search(r"\(\s*\*\s*(\w+)\s*\)", body)
        if fp:
            names.add(fp.group(1))
            continue
        body = re.sub(r"\[[^\]]*\]", "", body)
        for part in body.split(","):
            w = re.findall(r"\w+", part)
            if w:
                names.add(w[-1])
    return names


def constants(code: str, raw: str):
    """[(name, expression)]: enum constants and object-like numeric defines."""
    out = []
    for m in _ENUM.finditer(code):
        prev, count = None, 0
        for entry in m.group(1).split(","):
            entry = entry.strip()
            if not entry:
                continue
            em = re.match(r"(\w+)\s*(?:=\s*(.+))?$", entry, re.S)
            if not em:
                continue
            if em.group(2) is not None:
                expr, prev, count = em.group(2).strip(), em.group(2).strip(), 0
            elif prev is None:
                expr = str(count)
            else:
                expr = f"({prev}) + {count}"
            count += 1
            out.append((em.group(1), expr))
    for m in _DEFINE.finditer(raw):
        if m.group(2):
            continue
        expr = re.sub(r"//.*|/\*.*?\*/", "", m.group(3).replace("\\\n", " ")).strip()
        if expr and re.fullmatch(r"[\w\s()+\-*/<>|&~^]+", expr) and re.search(r"\d", expr):
            out.append((m.group(1), expr))
    return out


_RECORD = re.compile(r"\b(struct|union)\s+(\w+)\s*\{")
_PAD_MEMBER = re.compile(r"\b(?:u8|s8|char|u16|s16|u32|s32|int)\s+(?:unk|unknown|pad|padding|filler|field|gap|"
                         r"reserved|skip|offset|before|bytes)\w*\s*\[")


def padded_structs(code: str) -> list[str]:
    """Struct tags whose body pads its way to a member with an anonymous byte array
    (struct ShopSaleView { u8 unknown0[0x1AF0]; struct SceneInputPair pair; }): a view that
    reaches one member at a byte offset, which is a raw offset with a struct around it."""
    out = []
    for m in _RECORD.finditer(code):
        end = _match(code, m.end() - 1, "{", "}")
        members = [x.strip() for x in re.sub(r"\{[^{}]*\}", "", code[m.end():end]).split(";") if x.strip()]
        # a gap between named members is an unknown span, not a view: only a struct that
        # opens with padding is one
        if len(members) > 1 and _PAD_MEMBER.match(members[0]):
            out.append(f"{m.group(1)} {m.group(2)}")
    return out


def macros(raw: str):
    """{name: (params or None, body)} for every #define in RAW."""
    out = {}
    for m in _DEFINE.finditer(raw):
        body = re.sub(r"/\*.*?\*/|//[^\n]*", "", m.group(3).replace("\\\n", " "))
        params = None
        if m.group(2):
            params = [p.strip() for p in m.group(2)[1:-1].split(",") if p.strip()]
        out[m.group(1)] = (params, body.strip())
    return out


# --------------------------------------------------------------------------------------------
# The parse

class _Parser(CParser):
    def __init__(self, typedefs):
        super().__init__()
        self._typedefs = typedefs

    def parse(self, text, filename="", debug=False):
        from pycparser.c_parser import _TokenStream
        self._scope_stack = [dict.fromkeys(self._typedefs, True)]
        self.clex.input(text, filename)
        self._tokens = _TokenStream(self.clex)
        node = self._parse_translation_unit_or_empty()
        if self._peek() is not None:
            raise ParseError("trailing tokens")
        return node


def _strip_balanced(text: str, word: str) -> str:
    while True:
        m = re.search(r"\b%s\b\s*\(" % word, text)
        if not m:
            return text
        end = _match(text, m.end() - 1, "(", ")")
        text = text[:m.start()] + " " * (end + 1 - m.start()) + text[end + 1:]


def sanitize(text: str) -> str:
    """Spell GNU extensions the way pycparser reads them, keeping offsets."""
    text = _strip_balanced(text, "__attribute__")
    text = re.sub(r"\b(__inline__|__inline|UNUSED|__extension__)\b", lambda m: " " * len(m.group(0)), text)
    text = re.sub(r"(\bcase\b[^:;]*?)\s\.\.\.\s[^:;]*:", lambda m: m.group(1) + " " * (len(m.group(0)) - len(m.group(1)) - 1) + ":", text)
    text = re.sub(r"\b(asm|__asm__)\b(\s+volatile)?\s*\(", lambda m: "ASM_STMT(", text)
    return text


def int_value(text: str):
    t = text.rstrip("uUlL")
    try:
        if re.fullmatch(r"0[xX][0-9A-Fa-f]+", t):
            return int(t, 16)
        if re.fullmatch(r"0[0-7]*", t):
            return int(t, 8)
        if re.fullmatch(r"[1-9]\d*", t):
            return int(t)
        if re.fullmatch(r"0[bB][01]+", t):
            return int(t[2:], 2)
    except ValueError:
        pass
    return None


def type_str(node) -> str:
    """'struct Foo *', 'u8 *', 'void *', 's32' ... for a declaration's or cast's type."""
    stars = ""
    while True:
        if isinstance(node, c_ast.Typename):
            node = node.type
        elif isinstance(node, c_ast.PtrDecl):
            stars += "*"
            node = node.type
        elif isinstance(node, c_ast.ArrayDecl):
            stars += "[]"
            node = node.type
        elif isinstance(node, c_ast.FuncDecl):
            return "fn" + stars
        elif isinstance(node, c_ast.TypeDecl):
            node = node.type
        elif isinstance(node, (c_ast.Struct, c_ast.Union)):
            kind = "struct" if isinstance(node, c_ast.Struct) else "union"
            return f"{kind} {node.name}" + (" " + stars if stars else "")
        elif isinstance(node, c_ast.Enum):
            return f"enum {node.name}" + (" " + stars if stars else "")
        elif isinstance(node, c_ast.IdentifierType):
            return " ".join(node.names) + (" " + stars if stars else "")
        else:
            return "?" + stars


def _base_and_stars(t: str):
    stars = len(t) - len(t.rstrip("*[] "))
    return t.rstrip("*[] ").strip(), t[len(t.rstrip("*[] ")):].count("*") + t.count("[]")


class Facts(c_ast.NodeVisitor):
    """Walks one FuncDef and records what the census needs."""

    def __init__(self, line0: int, globals_types: dict | None = None):
        self.line0 = line0  # line offset of the parsed text in the file
        self.decls = {}  # name -> type string (params and locals)
        self.params = []
        self.locals = []  # (name, line)
        self.loop_vars = set()
        self.members = []  # (name, line)
        self.casts = []  # (kind, line, text)
        self.calls = []  # (callee, line)
        self.ids = []  # (name, line) identifiers that are not declared here
        self.literals = []  # (role, value, line)
        self.named = []  # (role, identifier)
        self.gotos = 0
        self.depth = 0
        self.max_depth = 0
        self.unused_used = []
        self.types = []  # (struct tag, line) of declarations and casts
        self.byte_views = set()  # byte-pointer locals initialized from a member (u8 *d = a->drawable)

    def ln(self, node):
        return (node.coord.line if node is not None and node.coord else 0) + self.line0

    # roles ------------------------------------------------------------------------------
    def role(self, node):
        """A key for what an expression is, stable across functions: ('m', root type, path)
        for a member chain, ('g', name) for a global, None when unknown."""
        path = []
        while True:
            if isinstance(node, c_ast.StructRef):
                path.append(node.field.name)
                node = node.name
            elif isinstance(node, c_ast.ArrayRef):
                node = node.name
            elif isinstance(node, c_ast.Cast):
                return None
            elif isinstance(node, c_ast.UnaryOp) and node.op == "*":
                node = node.expr
            else:
                break
        if not isinstance(node, c_ast.ID):
            return None
        name = node.name
        if name in self.decls:
            base, _ = _base_and_stars(self.decls[name])
            if not base.startswith(("struct ", "union ")) or not path:
                return None
            return ("m", base, ".".join(reversed(path)))
        return ("g", name, ".".join(reversed(path)))

    def note_const(self, role, node, line):
        if role is None:
            return
        neg = False
        if isinstance(node, c_ast.UnaryOp) and node.op in ("-", "~"):
            neg = node.op
            node = node.expr
        if isinstance(node, c_ast.Constant) and node.type in ("int", "unsigned int", "long int",
                                                              "unsigned long int", "long long int"):
            v = int_value(node.value)
            if v is None:
                return
            if neg == "-":
                v = -v
            elif neg == "~":
                v = ("~", v)
            self.literals.append((role, v, line))
        elif isinstance(node, c_ast.ID) and node.name not in self.decls:
            self.named.append((role, ("~" if neg == "~" else "") + node.name))

    # visitors ---------------------------------------------------------------------------
    def visit_FuncDef(self, node):
        args = node.decl.type.args
        for p in (args.params if args else []):
            if isinstance(p, c_ast.Decl) and p.name:
                self.decls[p.name] = type_str(p.type)
                self.params.append((p.name, self.ln(p)))
                self.types.append((_base_and_stars(self.decls[p.name])[0], self.ln(p)))
        self.visit(node.body)
        self.casts += _parked_reassigned(node.body, self.decls, self.loop_vars, self.ln)

    def visit_Decl(self, node):
        if node.name and not isinstance(node.type, c_ast.FuncDecl) and "extern" not in (node.storage or []):
            self.decls[node.name] = type_str(node.type)
            self.locals.append((node.name, self.ln(node)))
            self.types.append((_base_and_stars(self.decls[node.name])[0], self.ln(node)))
            base, stars = _base_and_stars(self.decls[node.name])
            init = node.init
            while isinstance(init, c_ast.Cast):
                init = init.expr
            if base in BYTE_TYPES and stars == 1 and isinstance(init, c_ast.StructRef):
                self.byte_views.add(node.name)
        if node.init is not None:
            self.visit(node.init)
        if isinstance(node.type, (c_ast.Struct, c_ast.Union)):
            return
        self.generic_visit(node.type) if isinstance(node.type, c_ast.ArrayDecl) else None

    def _block(self, node):
        self.depth += 1
        self.max_depth = max(self.max_depth, self.depth)
        self.generic_visit(node)
        self.depth -= 1

    def visit_For(self, node):
        for part in (node.init, node.next):
            for n in _walk(part):
                if isinstance(n, c_ast.Decl) and n.name:
                    self.loop_vars.add(n.name)
                if isinstance(n, c_ast.Assignment) and isinstance(n.lvalue, c_ast.ID):
                    self.loop_vars.add(n.lvalue.name)
                if isinstance(n, c_ast.UnaryOp) and n.op in ("p++", "++", "p--", "--") \
                        and isinstance(n.expr, c_ast.ID):
                    self.loop_vars.add(n.expr.name)
        self._block(node)

    def visit_While(self, node):
        self._block(node)

    def visit_DoWhile(self, node):
        self._block(node)

    def visit_If(self, node):
        self._block(node)

    def visit_Switch(self, node):
        role = self.role(node.cond)
        cond = _unparen(node.cond)
        if isinstance(cond, c_ast.ID) and cond.name in self.decls and isinstance(node.stmt, c_ast.Compound):
            for case in node.stmt.block_items or []:
                if not isinstance(case, c_ast.Case) or not isinstance(case.expr, c_ast.Constant):
                    continue
                for n in _walk_ordered(c_ast.Compound(case.stmts or [])):
                    if isinstance(n, c_ast.Assignment) and isinstance(n.lvalue, c_ast.ID) \
                            and n.lvalue.name == cond.name:
                        break  # the variable changes: later copies are not the case value
                    if isinstance(n, c_ast.Assignment) and n.op == "=" \
                            and isinstance(_unparen(n.rvalue), c_ast.ID) and n.rvalue.name == cond.name:
                        self.casts.append(("case-value", self.ln(n),
                                           f"{cond.name} copied in case {case.expr.value}"))
        for n in _walk(node.stmt):
            if isinstance(n, c_ast.Case):
                self.note_const(role, n.expr, self.ln(n))
            if isinstance(n, c_ast.Switch) and n is not node.stmt:
                break
        self._block(node)

    def visit_Goto(self, node):
        self.gotos += 1

    def visit_StructRef(self, node):
        self.members.append((node.field.name, self.ln(node)))
        self.visit(node.name)

    def visit_ID(self, node):
        if node.name not in self.decls:
            self.ids.append((node.name, self.ln(node)))

    def visit_FuncCall(self, node):
        callee = node.name.name if isinstance(node.name, c_ast.ID) else None
        if callee:
            self.calls.append((callee, self.ln(node)))
        else:
            self.visit(node.name)
        if node.args:
            for i, a in enumerate(node.args.exprs):
                if callee and callee != "ASM_STMT":
                    self.note_const(("c", callee, i), a, self.ln(a))
                if isinstance(a, c_ast.Cast):
                    t = type_str(a.to_type)
                    base, stars = _base_and_stars(t)
                    if base in BYTE_TYPES and stars == 1 and self._is_struct_view(a.expr):
                        self.casts.append(("view-cast", self.ln(a), f"({t}) argument"))
                self.visit(a)

    def visit_BinaryOp(self, node):
        if node.op in ("==", "!=", "<", "<=", ">", ">=", "&", "|", "^"):
            for x, y in ((node.left, node.right), (node.right, node.left)):
                r = self.role(x)
                if r:
                    self.note_const(r + (node.op if node.op in "&|^" else "cmp",), y, self.ln(node))
        if node.op in ("+", "-"):
            for x, y in ((node.left, node.right), (node.right, node.left)):
                c = _unparen(x)
                if isinstance(c, c_ast.Cast) and isinstance(y, c_ast.Constant):
                    base, stars = _base_and_stars(type_str(c.to_type))
                    v = int_value(y.value) if y.type != "char" else None
                    if base in INT_TYPES and stars == 1 and v and not isinstance(c.expr, c_ast.Constant):
                        self.casts.append(("raw-offset", self.ln(node), f"({base} *)... + {y.value}"))
                # u8 *drawable = actor->drawable; ... drawable + 0x20: the same offset, cast at the declaration
                if isinstance(c, c_ast.ID) and c.name in self.byte_views and isinstance(y, c_ast.Constant) \
                        and y.type != "char" and (int_value(y.value) or 0) > 1:
                    self.casts.append(("raw-offset", self.ln(node), f"{c.name} (a member as bytes) + {y.value}"))
        self.generic_visit(node)

    def visit_ArrayRef(self, node):
        c = _unparen(node.name)
        if isinstance(c, c_ast.Cast) and isinstance(node.subscript, c_ast.Constant):
            base, stars = _base_and_stars(type_str(c.to_type))
            v = int_value(node.subscript.value)
            if base in INT_TYPES and stars == 1 and not isinstance(c.expr, c_ast.Constant):
                kind = "raw-offset" if v else "view-cast"
                self.casts.append((kind, self.ln(node), f"(({base} *)...)[{node.subscript.value}]"))
        self.generic_visit(node)

    def visit_Assignment(self, node):
        r = self.role(node.lvalue)
        if r:
            op = "cmp" if node.op == "=" else node.op.rstrip("=")
            self.note_const(r + (op,), node.rvalue, self.ln(node))
        self.generic_visit(node)

    def _is_struct_view(self, expr):
        """True when EXPR plausibly has a struct type of its own (not void *, not a call)."""
        e = _unparen(expr)
        if isinstance(e, c_ast.UnaryOp) and e.op == "&":
            return isinstance(_unparen(e.expr), (c_ast.StructRef, c_ast.ID, c_ast.ArrayRef))
        if isinstance(e, c_ast.ID):
            t = self.decls.get(e.name)
            if t is None:
                return e.name[:1] in "gs" and e.name[1:2].isupper()
            return t.startswith(("struct ", "union "))
        if isinstance(e, (c_ast.StructRef, c_ast.ArrayRef)):
            return True
        return False

    def visit_Cast(self, node):
        t = type_str(node.to_type)
        base, stars = _base_and_stars(t)
        e = _unparen(node.expr)
        if stars >= 1 and isinstance(e, c_ast.Constant):
            v = int_value(e.value)
            if v is not None and 0x02000000 <= v < 0x0E000000:
                # a hard-coded address: pass 2 asks whether a named one is visible
                self.literals.append((["addr"], v, self.ln(node)))
        if base.startswith(("struct ", "union ")) and stars == 1:
            src = None
            if isinstance(e, c_ast.ID):
                src = self.decls.get(e.name, "global")
            elif isinstance(e, (c_ast.StructRef, c_ast.ArrayRef)):
                src = "member"
            elif isinstance(e, c_ast.UnaryOp) and e.op == "&":
                src = "address"
            if src and not src.startswith(("void", "u8 *", "?")) and _base_and_stars(src)[0] != base:
                self.casts.append(("view-cast", self.ln(node), f"({t})"))
            self.types.append((base, self.ln(node), "cast"))
        elif base in INT_TYPES and stars == 0:
            # a pointer passed or stored as an integer: (int)&actor->resource, (u32)Callback
            if isinstance(e, c_ast.UnaryOp) and e.op == "&" or \
                    isinstance(e, c_ast.ID) and e.name not in self.decls and "_" in e.name \
                    and e.name[:1].isupper() and not e.name.isupper():
                self.casts.append(("view-cast", self.ln(node), f"({t}) pointer"))
        self.generic_visit(node)


def _constant_expr(node) -> bool:
    """An integer literal or an expression of literals only (`0x80 << 3`, `~8`, `-1`)."""
    node = _unparen(node)
    if isinstance(node, c_ast.Constant):
        return node.type != "string"
    if isinstance(node, c_ast.UnaryOp) and node.op in ("-", "~"):
        return _constant_expr(node.expr)
    if isinstance(node, c_ast.BinaryOp):
        return _constant_expr(node.left) and _constant_expr(node.right)
    if isinstance(node, c_ast.Cast):
        return _constant_expr(node.expr)
    return False


_OPERAND_OPS = {"&", "|", "^", "&=", "|=", "^="}


def _parked_reassigned(body, decls, loop_vars, ln):
    """[('parked-constant', line, detail)] for a scalar local assigned two or more times, always a
    literal or a literal expression (`mask = 0x100; ... mask = 0x2000000;`), read only as a
    bit operand or a call argument and at least once per assignment: a constant parked in a local, which the linter's
    literal-local (one assignment) does not see. A flag like `found = 1` read by a condition is
    not one."""
    parents = {}
    stack = [body]
    while stack:
        n = stack.pop()
        for _, child in n.children():
            parents[id(child)] = n
            stack.append(child)
    values, bad, reads, first = {}, set(), {}, {}
    declared, assigned = set(), set()
    for n in _walk(body):
        if isinstance(n, c_ast.Decl) and n.name in decls and n.init is not None:
            values.setdefault(n.name, []).append(n.init)
            declared.add(n.name)
            first[n.name] = min(first.get(n.name, 1 << 30), ln(n))
        elif isinstance(n, c_ast.Assignment) and isinstance(n.lvalue, c_ast.ID):
            if n.op == "=":
                values.setdefault(n.lvalue.name, []).append(n.rvalue)
                assigned.add(n.lvalue.name)
                first[n.lvalue.name] = min(first.get(n.lvalue.name, 1 << 30), ln(n))
            else:
                bad.add(n.lvalue.name)
        elif isinstance(n, c_ast.UnaryOp) and isinstance(_unparen(n.expr), c_ast.ID) \
                and n.op in ("p++", "++", "p--", "--", "&"):
            bad.add(_unparen(n.expr).name)
        elif isinstance(n, c_ast.ID):
            parent = parents.get(id(n))
            if isinstance(parent, c_ast.Assignment) and parent.lvalue is n:
                continue
            ok = isinstance(parent, c_ast.BinaryOp) and parent.op in _OPERAND_OPS \
                or isinstance(parent, c_ast.Assignment) and parent.op in _OPERAND_OPS and parent.rvalue is n \
                or isinstance(parent, c_ast.ExprList) and isinstance(parents.get(id(parent)), c_ast.FuncCall)
            reads.setdefault(n.name, []).append(ok)
    out = []
    for name, vals in values.items():
        t = decls.get(name, "")
        # only initializers (`{ u32 clear = ~2; ... }` per block) are the linter's literal-local
        if name in bad or name in loop_vars or len(vals) < 2 or t not in INT_TYPES or name not in assigned:
            continue
        # a value chosen by branches (`case A: anim = 3; break; ...` then one call) has more
        # assignments than reads: that is a selection, not a parked constant
        if all(_constant_expr(v) for v in vals) and len(reads.get(name, ())) >= len(vals) and all(reads[name]):
            out.append(("parked-constant", first[name], f"{name} holds only literals ({len(vals)} assignments)"))
    return out


def _unparen(node):
    return node


def _walk_ordered(node):
    """Preorder in source order (_walk is faster and unordered)."""
    yield node
    for _, c in node.children():
        yield from _walk_ordered(c)


def _walk(node):
    if node is None:
        return
    stack = [node]
    while stack:
        n = stack.pop()
        yield n
        stack.extend(c for _, c in n.children())


# --------------------------------------------------------------------------------------------
# Token fallback for a function pycparser cannot read.

_TOKEN_DECL = re.compile(r"(?:^|[;{(,])\s*(?:const\s+|register\s+|static\s+)*"
                         r"(?:(?:struct|union|enum)\s+\w+|[A-Za-z_]\w*)\s*\**\s*([A-Za-z_]\w*)\s*(?=[=;,\[)])")
_TOKEN_MEMBER = re.compile(r"(?:->|\.)\s*([A-Za-z_]\w*)")
_TOKEN_CALL = re.compile(r"\b([A-Za-z_]\w*)\s*\(")
_TOKEN_RAW = re.compile(r"\(\s*(?:u8|s8|char|u16|s16|u32|s32)\s*\*\s*\)\s*\(?\s*[\w>.\-]+\s*\)?\s*\+\s*(?:0x[0-9A-Fa-f]+|[1-9]\d*)\b"
                        r"|\(\s*\(\s*(?:u8|s8|char|u16|s16|u32|s32)\s*\*\s*\)\s*[\w>.\-]+\s*\)\s*\[\s*(?:0x[0-9A-Fa-f]+|[1-9]\d*)\s*\]")


def token_facts(text: str, line0: int) -> dict:
    lines = text.split("\n")
    def ln(pos):
        return text.count("\n", 0, pos) + 1 + line0
    head, _, body = text.partition("{")
    keywords = {"return", "if", "while", "for", "switch", "case", "else", "do", "goto", "sizeof"}
    params = [(m.group(1), ln(m.start(1))) for m in _TOKEN_DECL.finditer(head[head.find("("):])
              if m.group(1) not in keywords]
    off = len(head) + 1
    locals_ = [(m.group(1), ln(off + m.start(1))) for m in _TOKEN_DECL.finditer(body)
               if m.group(1) not in keywords]
    members = [(m.group(1), ln(off + m.start(1))) for m in _TOKEN_MEMBER.finditer(body)]
    calls = [(m.group(1), ln(off + m.start(1))) for m in _TOKEN_CALL.finditer(body)
             if m.group(1) not in keywords]
    ids = [(m.group(0), ln(off + m.start())) for m in re.finditer(r"\b[gs][A-Z]\w*", body)]
    casts = [("raw-offset", ln(off + m.start()), m.group(0)) for m in _TOKEN_RAW.finditer(body)]
    loops = set(re.findall(r"\bfor\s*\(\s*(?:\w+\s+)?(\w+)\s*=", body))
    return {"params": params, "locals": locals_, "members": members, "calls": calls, "ids": ids,
            "casts": casts, "loop_vars": sorted(loops), "literals": [], "named": [],
            "gotos": len(re.findall(r"\bgoto\b", body)), "depth": 0,
            "types": [(m.group(1), ln(m.start())) for m in re.finditer(r"\b((?:struct|union) \w+)", text)],
            "lines": len(lines), "parsed": False, "unused_used": []}


# --------------------------------------------------------------------------------------------
# Pass 1: one file

def file_facts(rel: str, raw: str, typedefs: frozenset, rom_names: set) -> dict:
    code0 = blank_comments(raw)
    code = resolve_conditionals(code0)
    local_typedefs = typedef_names(code)
    parser = _Parser(set(typedefs) | local_typedefs)
    functions = []
    for name, start, body_open, end in definitions(code):
        head = code[start:body_open]
        static = bool(re.search(r"\bstatic\b", head))
        line0 = _line(code, start) - 1
        text = code[start:end + 1]
        # the header may hold earlier non-code text (directives already blanked)
        try:
            tree = parser.parse(sanitize(text))
            fd = next((n for n in tree.ext if isinstance(n, c_ast.FuncDef)), None)
            if fd is None:
                raise ParseError("no definition")
            f = Facts(line0)
            f.visit(fd)
            facts = {"params": f.params, "locals": f.locals, "members": f.members,
                     "casts": f.casts, "calls": f.calls, "ids": f.ids,
                     "loop_vars": sorted(f.loop_vars), "literals": f.literals, "named": f.named,
                     "gotos": f.gotos, "depth": f.max_depth, "parsed": True, "types": f.types,
                     "unused_used": [p for p, _ in f.params if re.match(r"unused|dummy", p)
                                     and any(i == p for i, _ in f.ids)]}
        except Exception:  # noqa: BLE001  ParseError or a pycparser assertion
            facts = token_facts(text, line0)
        first = _line(code, start + len(head) - len(head.lstrip()))
        facts.update({"name": name, "static": static, "start": first, "open": _line(code, body_open),
                      "end": _line(code, end), "lines": _line(code, end) - first + 1})
        functions.append(facts)
    # macro-defined ROM functions: STATE_COMMAND_WAIT(Name, 0x4a)
    defined = {f["name"] for f in functions}
    macro_fns = []
    for m in _MACRO_FN.finditer(code):
        line = _line(code, m.start())
        names = [w for w in re.findall(r"\w+", m.group(0)) if w in rom_names and w not in defined]
        for w in names:
            macro_fns.append({"name": w, "macro": m.group(1), "start": line, "end": line,
                              "open": line, "lines": 1, "parsed": False, "static": False,
                              "params": [], "locals": [], "members": [], "casts": [],
                              "calls": [(m.group(1), line)], "ids": [], "loop_vars": [],
                              "literals": [], "named": [], "gotos": 0, "depth": 0,
                              "unused_used": [], "types": []})
    return {"functions": functions + macro_fns, "typedefs": sorted(local_typedefs),
            "padded": padded_structs(code),
            "constants": constants(code, raw),
            "includes": re.findall(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', raw, re.M),
            "macros": {k: v for k, v in macros(raw).items()}}


def _file_job(args):
    rel, typedefs, rom_names = args
    raw = (ROOT / rel).read_text(errors="replace")
    # through JSON, so fresh and cached facts have the same shapes (lists, not tuples)
    return rel, json.loads(json.dumps(file_facts(rel, raw, typedefs, rom_names)))


# --------------------------------------------------------------------------------------------
# Linter results, cached per file

LINT_LINE = re.compile(r"^(\S+?):(\d+): (warning|error) \[([\w-]+)\] ?(.*)$")


def lint_results(files: dict[str, str], include_fp: str, refresh: bool, jobs: int) -> dict:
    """{rel: [(line, level, kind, text)]} from tools/concessions.py, rerun for changed files."""
    path = CACHE / "lint.json"
    try:
        saved = json.loads(path.read_text())
    except (OSError, ValueError):
        saved = {}
    if saved.get("include") != include_fp:
        stale_all = True
    else:
        stale_all = False
    per = saved.get("files", {}) if not stale_all else {}
    todo = [rel for rel, h in files.items() if per.get(rel, {}).get("hash") != h]
    if todo and refresh:
        python = ROOT / "build" / "venv" / "bin" / "python"
        exe = str(python) if python.exists() else sys.executable
        cmd = [exe, str(TOOLS / "concessions.py"), "-j", str(jobs)]
        import deadcode
        if not deadcode.available():
            cmd.append("--no-compiler")
        # whole tree when most files changed (cheaper than a long argument list)
        if len(todo) > len(files) // 2:
            r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
        else:
            r = subprocess.run(cmd + todo, cwd=ROOT, capture_output=True, text=True)
        found = defaultdict(list)
        for line in r.stdout.splitlines():
            m = LINT_LINE.match(line)
            if m:
                found[m.group(1)].append((int(m.group(2)), m.group(3), m.group(4), m.group(5)[:120]))
        redo = set(files) if len(todo) > len(files) // 2 else set(todo)
        for rel in redo:
            if rel in files:
                per[rel] = {"hash": files[rel], "sites": found.get(rel, [])}
        CACHE.mkdir(parents=True, exist_ok=True)
        tmp = path.with_suffix(".tmp")
        tmp.write_text(json.dumps({"include": include_fp, "files": per}))
        tmp.replace(path)
    return {rel: v["sites"] for rel, v in per.items()}


# --------------------------------------------------------------------------------------------
# Pass 2: the census

def rom_order():
    """{name: address} and {name: (file)} for ROM functions placed in src/."""
    from source_layout import manifest
    m = manifest()
    return {defn: (addr, path) for addr, (path, defn) in m.files.items()}


def evaluate_constants(pairs):
    exprs = dict(pairs)
    values: dict[str, int] = {}

    def ev(expr, seen):
        e = re.sub(r"\b(0[xX][0-9A-Fa-f]+|\d+)[uUlL]+\b", r"\1", expr)
        tree = pyast.parse(e.replace("/", "//"), mode="eval")

        def walk(n):
            if isinstance(n, pyast.Expression):
                return walk(n.body)
            if isinstance(n, pyast.Constant) and isinstance(n.value, int):
                return n.value
            if isinstance(n, pyast.Name):
                if n.id in values:
                    return values[n.id]
                if n.id in exprs and n.id not in seen:
                    v = ev(exprs[n.id], seen | {n.id})
                    values[n.id] = v
                    return v
                raise ValueError(n.id)
            if isinstance(n, pyast.UnaryOp):
                v = walk(n.operand)
                return {pyast.USub: -v, pyast.UAdd: v, pyast.Invert: ~v}[type(n.op)]
            if isinstance(n, pyast.BinOp):
                a, b = walk(n.left), walk(n.right)
                ops = {pyast.Add: lambda: a + b, pyast.Sub: lambda: a - b, pyast.Mult: lambda: a * b,
                       pyast.FloorDiv: lambda: a // b, pyast.LShift: lambda: a << b,
                       pyast.RShift: lambda: a >> b, pyast.BitOr: lambda: a | b,
                       pyast.BitAnd: lambda: a & b, pyast.BitXor: lambda: a ^ b}
                return ops[type(n.op)]()
            raise ValueError("unsupported")
        return walk(tree)

    for name, expr in pairs:
        if name in values:
            continue
        try:
            values[name] = ev(expr, {name})
        except Exception:  # noqa: BLE001
            pass
    return values


def _key(role):
    return json.dumps(role)


def census(facts_by_file: dict, lint: dict, rom: dict):
    """[(record)] for every ROM function, and the helper index."""
    # tree-wide indexes
    const_pairs, all_macros = [], {}
    for rel, ff in sorted(facts_by_file.items()):
        const_pairs += ff["constants"]
        for k, v in ff["macros"].items():
            all_macros.setdefault(k, (rel, v))
    values = {k: v for k, v in evaluate_constants(const_pairs).items() if k not in NOT_NAMED}
    # role -> {value: constant name} from every function's named uses
    # where each constant is defined, and what each file can see through its includes
    defined_in: dict[str, set] = defaultdict(set)
    for rel, ff in facts_by_file.items():
        for name, _ in ff["constants"]:
            defined_in[name].add(rel)
    closure_memo: dict[str, frozenset] = {}

    def resolve_include(rel, inc):
        for cand in (f"include/{inc}", str(Path(rel).parent / inc), f"src/{inc}", inc):
            cand = os.path.normpath(cand)
            if cand in facts_by_file:
                return cand
        return None

    def closure(rel, stack=()):
        if rel in closure_memo:
            return closure_memo[rel]
        if rel in stack:
            return frozenset([rel])
        seen = {rel}
        for inc in facts_by_file[rel].get("includes", []):
            target = resolve_include(rel, inc)
            if target:
                seen |= closure(target, stack + (rel,))
        closure_memo[rel] = frozenset(seen)
        return closure_memo[rel]

    # named addresses (REG_ADDR_IE, RANDOM_TABLE_ADDR): any constant whose value is one
    address_names: dict[int, set] = defaultdict(set)
    for name, v in values.items():
        if isinstance(v, int) and 0x02000000 <= v < 0x0E000000:
            address_names[v].add(name)
    named_roles: dict[str, dict] = defaultdict(dict)
    for ff in facts_by_file.values():
        for f in ff["functions"]:
            for role, name in f["named"]:
                inv = name.startswith("~")
                name = name.lstrip("~")
                if name in values:
                    v = ("~", values[name]) if inv else values[name]
                    named_roles[_key(role)].setdefault(json.dumps(v), set()).add(name)

    # helpers: static functions (in .c and headers) and function-like macros, by name
    helpers: dict[str, tuple] = {}
    for rel, ff in facts_by_file.items():
        upstream = _upstream(rel)
        for f in ff["functions"]:
            if f["static"] or rel.startswith("include/"):
                helpers.setdefault(f["name"], (rel, f, upstream))

    # padded view structs, by the file that defines them: a tag means different things in
    # different units (private copies), so only a definition the file can see counts
    padded_memo: dict[str, set] = {}

    def padded_visible(rel):
        if rel not in padded_memo:
            padded_memo[rel] = {t for r in closure(rel) for t in facts_by_file[r].get("padded", [])}
        return padded_memo[rel]

    def own_findings(rel, f, lint_sites):
        out = []  # (reason, line, detail)
        if _upstream(rel):
            return out
        counters = set(f["loop_vars"])
        seen_locals = set()
        for name, line in f["params"] + f["locals"]:
            if name in seen_locals:  # one finding per name, however many blocks declare it
                continue
            if PLACEHOLDER.match(name) and not (len(name) == 1 and (name in counters or name in LETTERS_OK)):
                seen_locals.add(name)
                out.append(("placeholder-name", line, name))
        for name in f.get("unused_used", []):
            out.append(("placeholder-name", f["start"], f"{name} (used)"))
        seen_types = set()
        for tag, line, *_ in f.get("types", []):
            if tag in seen_types:
                continue
            if PLACEHOLDER_TYPE.match(tag):
                seen_types.add(tag)
                out.append(("placeholder-name", line, tag))
            elif tag in padded_visible(rel):
                seen_types.add(tag)
                if any(t[0] == tag and len(t) > 2 for t in f["types"]):
                    out.append(("raw-offset", line, f"({tag} *) pads its way to the member it reads"))
                else:
                    out.append(("partial-type", line, f"{tag} opens with unknown bytes"))
        seen_fields = set()
        for name, line in f["members"]:
            if name in seen_fields:
                continue
            if FIELD_PLACEHOLDER.match(name):
                seen_fields.add(name)
                out.append(("placeholder-field", line, name))
            elif FIELD_OFFSET.match(name):
                seen_fields.add(name)
                out.append(("offset-field", line, name))
        for kind, line, text in f["casts"]:
            out.append((kind, line, text))
        seen_names = set()
        for name, line in f["calls"] + f["ids"]:
            if name in seen_names or name == f["name"]:
                continue
            if ADDRESS_NAME.match(name):
                seen_names.add(name)
                out.append(("address-name", line, name))
            elif NUMBERED.search(name):
                seen_names.add(name)
                out.append(("numbered-callee", line, name))
        if NUMBERED.search(f["name"]) or ADDRESS_NAME.match(f["name"]):
            out.append(("numbered-name", f["start"], f["name"]))
        visible = None
        for role, v, line in f["literals"]:
            if role == ["addr"]:
                names = address_names.get(v, ())
            else:
                names = named_roles.get(_key(role), {}).get(json.dumps(v), ())
            if not names:
                continue
            visible = visible or closure(rel)
            hit = next((n for n in sorted(names) if defined_in[n] & visible), None)
            if hit:
                lit = f"~{v[1]:#x}" if isinstance(v, (list, tuple)) else (f"{v:#x}" if v > 9 else str(v))
                out.append(("magic-number", line, f"{lit} -> {hit}"))
        for _ in range(min(f["gotos"], 3)):
            out.append(("goto", f["start"], f"{f['gotos']} in the function"))
        if not f["parsed"] and not f.get("macro"):
            out.append(("unparsed", f["start"], ""))
        for line, level, kind, text in lint_sites:
            if f["start"] <= line <= f["end"]:
                reason = LINT_REASON.get(kind, "steering")
                out.append((reason, line, kind if reason != "steering" else f"{level} {kind}"))
        return out

    helper_cache: dict[str, list] = {}

    def helper_findings(name, depth=0, seen=frozenset()):
        """What helper or macro NAME hides, for its callers: [(reason, detail, where)]."""
        if name in helper_cache:
            return helper_cache[name]
        if depth > 3 or name in seen:
            return []
        out = []
        if name in helpers:
            rel, f, upstream = helpers[name]
            if not upstream:
                own = own_findings(rel, f, lint.get(rel, []))
                out += [(r, d, f"{rel}:{ln}") for r, ln, d in own if r in VIA]
                for callee, _ in f["calls"]:
                    out += helper_findings(callee, depth + 1, seen | {name})
        elif name in all_macros:
            rel, (params, body) = all_macros[name]
            if params is not None and not _upstream(rel):
                if re.search(r"\(\s*(?:const\s+)?(?:u8|s8|char)\s*\*\s*\)\s*\(?[^)]*\)?\s*\+", body):
                    out.append(("raw-offset", f"macro {name}", rel))
                for w in set(re.findall(r"\b[A-Za-z_]\w*\b", body)):
                    if ADDRESS_NAME.match(w):
                        out.append(("address-name", w, rel))
                    elif w in helpers or (w in all_macros and w != name):
                        out += helper_findings(w, depth + 1, seen | {name})
        uniq = list(dict.fromkeys(out))
        helper_cache[name] = uniq
        return uniq

    def record(rel, f, address):
        found = own_findings(rel, f, lint.get(rel, []))
        via = []
        callees = {c for c, _ in f["calls"]} | {i for i, _ in f["ids"] if i in all_macros}
        for c in sorted(callees - {f["name"]}):
            for reason, detail, where in helper_findings(c):
                via.append((reason, 0, f"{detail} via {c}"))
        rec = classify(found + list(dict.fromkeys(via)))
        rec.update({"name": f["name"], "address": address, "file": rel,
                    "unit": unit_of(rel), "top": Path(rel).parts[1],
                    "line": f["start"], "lines": f["lines"], "depth": f["depth"],
                    "parsed": f["parsed"]})
        return rec

    records, helper_records = [], []
    for rel, ff in facts_by_file.items():
        game = not _upstream(rel)
        for f in ff["functions"]:
            if rel.startswith("src/") and not f["static"] and f["name"] in rom:
                addr, home = rom[f["name"]]
                if home == rel:
                    records.append(record(rel, f, f"{addr:08X}"))
            elif game and (f["static"] or rel.startswith("include/")) \
                    and (rel.startswith("src/") or rel.endswith(".h")):
                helper_records.append(record(rel, f, ""))
    records.sort(key=lambda r: r["address"])
    helper_records.sort(key=lambda r: (r["file"], r["line"]))
    return records, helper_records


def unit_of(rel: str) -> str:
    """The object a file belongs to: its directory, or category/stem for a one-file object
    that sits directly in its category (src/monsters/ghost.c -> monsters/ghost)."""
    p = Path(rel)
    parts = p.parent.parts[1:]  # below src/ (or include/, for a header's helpers)
    if len(parts) <= 1:
        return "/".join(parts + (p.stem,))
    return "/".join(parts)


def classify(findings):
    points = Counter()
    count = Counter()
    for reason, _, _ in findings:
        count[reason] += 1
    for reason, n in count.items():
        per, cap = WEIGHT[reason]
        points[reason] = min(per * n, cap)
    total = sum(points.values())
    cls = "clean" if not total else ("hard" if total >= HARD_AT else "minor")
    return {"class": cls, "points": total, "reasons": dict(count),
            "findings": [{"reason": r, "line": ln, "detail": d} for r, ln, d in findings]}


def _upstream(rel):
    from source_layout import is_upstream
    return is_upstream(rel)


# --------------------------------------------------------------------------------------------
# Driver

def _sha(data: bytes) -> str:
    return hashlib.sha1(data).hexdigest()


def gather(jobs: int, refresh_lint: bool, quiet: bool = False):
    files = sorted([p for p in (ROOT / "src").rglob("*.c")] + [p for p in (ROOT / "include").rglob("*.h")]
                   + [p for p in (ROOT / "src").rglob("*.h")])
    raw = {p.relative_to(ROOT).as_posix(): p.read_bytes() for p in files}
    hashes = {rel: _sha(b) for rel, b in raw.items()}
    # the linter's own source is part of the key: a new lint kind reruns it on every file
    include_fp = _sha("".join(f"{r}{h}" for r, h in sorted(hashes.items()) if r.endswith(".h")).encode()
                      + (TOOLS / "concessions.py").read_bytes())
    # typedef names from every header and source (cheap regex)
    typedefs = set()
    for rel, b in raw.items():
        if b"typedef" in b:
            typedefs |= typedef_names(blank_comments(b.decode(errors="replace")))
    tdfp = _sha(" ".join(sorted(typedefs)).encode())[:12]
    rom = rom_order()
    rom_names = frozenset(rom)
    CACHE.mkdir(parents=True, exist_ok=True)
    facts, todo = {}, []
    for rel, h in hashes.items():
        cpath = CACHE / "files" / f"{h}-{tdfp}-{VERSION}.json"
        try:
            facts[rel] = json.loads(cpath.read_text())
        except (OSError, ValueError):
            todo.append(rel)
    # the linter in the background while files parse
    lint_proc = None
    lint_box = {}
    import threading
    lint_src = {rel: h for rel, h in hashes.items() if rel.endswith((".c", ".h"))}

    def run_lint():
        lint_box["v"] = lint_results(lint_src, include_fp, refresh_lint, max(1, jobs))
    lint_proc = threading.Thread(target=run_lint)
    lint_proc.start()
    if todo:
        if not quiet:
            print(f"parsing {len(todo)} files ...", file=sys.stderr)
        (CACHE / "files").mkdir(parents=True, exist_ok=True)
        tds = frozenset(typedefs)
        with ProcessPoolExecutor(max(1, jobs)) as pool:
            for rel, ff in pool.map(_file_job, [(r, tds, rom_names) for r in todo], chunksize=16):
                facts[rel] = ff
                cpath = CACHE / "files" / f"{hashes[rel]}-{tdfp}-{VERSION}.json"
                cpath.write_text(json.dumps(ff))
    lint_proc.join()
    return census(facts, lint_box.get("v", {}), rom)


def summarize(records, key):
    groups = defaultdict(list)
    for r in records:
        groups[r[key]].append(r)
    rows = []
    for k, rs in groups.items():
        c = Counter(r["class"] for r in rs)
        reasons = Counter()
        for r in rs:
            if r["class"] != "clean":
                for reason in r["reasons"]:
                    if WEIGHT[reason][0]:
                        reasons[reason] += 1
        rows.append({"name": k, "functions": len(rs), "clean": c["clean"], "minor": c["minor"],
                     "hard": c["hard"], "first": min(r["address"] or r["file"] for r in rs),
                     "top": [f"{x} {n}" for x, n in reasons.most_common(3)]})
    return rows


def print_table(rows, title, limit=None):
    print(f"\n{title}")
    print(f"{'':40} {'funcs':>6} {'clean':>6} {'minor':>6} {'hard':>6}  top reasons (functions)")
    for r in rows[:limit] if limit else rows:
        print(f"{r['name'][:40]:40} {r['functions']:6} {r['clean']:6} {r['minor']:6} {r['hard']:6}  "
              + ", ".join(r["top"]))


def describe(rec):
    out = [f"{rec['address']} {rec['name']}  {rec['class']} ({rec['points']} points)  "
           f"{rec['file']}:{rec['line']}  {rec['lines']} lines, nesting {rec['depth']}"
           + ("" if rec["parsed"] else ", tokens only")]
    for f in rec["findings"]:
        where = f":{f['line']}" if f["line"] else ""
        out.append(f"    {f['reason']:18} {where:6} {f['detail']}")
    return "\n".join(out)


def totals_line(records, what="functions"):
    c = Counter(r["class"] for r in records)
    n = len(records) or 1
    return (f"{len(records):,} {what}: {c['clean']:,} clean ({100 * c['clean'] / n:.1f}%), "
            f"{c['minor']:,} minor ({100 * c['minor'] / n:.1f}%), "
            f"{c['hard']:,} hard ({100 * c['hard'] / n:.1f}%)")


def list_line(r):
    shown = [f for f in r["findings"] if WEIGHT[f["reason"]][0]][:6]
    rest = sum(1 for f in r["findings"] if WEIGHT[f["reason"]][0]) - len(shown)
    reasons = "; ".join(f"{f['reason']} {f['detail']}".strip() for f in shown)
    return (f"{r['address'] or 'helper  '} {r['class']:5} {r['name']:44} {r['file']}:{r['line']}  "
            f"{reasons}" + (f" (+{rest})" if rest > 0 else ""))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("item", nargs="?", help="FILE.c, a directory under src/, or a function name")
    ap.add_argument("--list", action="store_true", help="the worklist in ROM order")
    ap.add_argument("--class", dest="cls", default="hard,minor", help="classes for --list (hard,minor,clean,all)")
    ap.add_argument("--helpers", action="store_true",
                    help="list static helpers (not ROM functions) instead, by file")
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--units", type=int, help="show only the N worst units")
    ap.add_argument("--no-lint", action="store_true", help="reuse cached linter results (no compiles)")
    ap.add_argument("-j", "--jobs", type=int, default=3)
    args = ap.parse_args(argv)
    records, helpers = gather(args.jobs, not args.no_lint, quiet=args.json)
    if args.helpers:
        records = helpers
    if args.item:
        item = args.item.rstrip("/")
        sel = [r for r in records
               if r["name"] == item or r["file"] == item or r["file"].startswith(item + "/")
               or r["file"] == f"src/{item}" or r["file"].startswith(f"src/{item}/")]
        if not args.helpers:  # a helper by name, without --helpers
            sel += [h for h in helpers if h["name"] == item]
        if not sel:
            sys.exit(f"no function or source file matches {args.item}")
        records = sel
        if not args.list and not args.json:
            for r in records:
                print(describe(r))
            if len(records) > 1:
                print("\n" + totals_line(records))
            return 0
    if args.json:
        json.dump({"version": VERSION, "reasons": REASONS, "hard_at": HARD_AT, "weights": WEIGHT,
                   "functions": records, "helpers": [] if args.item else helpers},
                  sys.stdout, indent=1)
        print()
        return 0
    if args.list:
        want = {"hard", "minor", "clean"} if "all" in args.cls else set(args.cls.split(","))
        for r in records:
            if r["class"] in want:
                print(list_line(r))
        return 0
    print(totals_line(records, "ROM functions"))
    print(totals_line(helpers, "static helpers (not ROM functions; --helpers lists them)"))
    hard_by = Counter()
    any_by = Counter()
    for r in records:
        for reason in r["reasons"]:
            any_by[reason] += 1
            if r["class"] == "hard":
                hard_by[reason] += 1
    print("\nreason               functions  of them hard")
    for reason in HARD + MINOR + CONTEXT:
        print(f"{reason:20} {any_by[reason]:9,} {hard_by[reason]:12,}")
    tops = sorted(summarize(records, "top"), key=lambda r: r["first"])
    print_table(tops, "by top-level directory (ROM order of first function)")
    units = sorted(summarize(records, "unit"), key=lambda r: (-(r["hard"] * 2 + r["minor"]), r["name"]))
    print_table(units, "by unit (source directory), worst first", args.units)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

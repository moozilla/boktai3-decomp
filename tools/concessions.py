"""Matching concessions: C that matches only because it steers the compiler.

Phase 3 (docs/ROADMAP.md) removes them. tools/progress.py scores every matched function by
the share of its lines that hold one (decomp.dev counts a function as matched only when it has
none), tools/scope/land.py refuses a match that adds one, and both read the kinds from here.

Scored kinds, in two groups:

* Never the original's C, so no comment excuses them: `pin` (`register T x asm("r4")`),
  `operand` (`asm("" : "+r"(x))`), `clobber` (`asm("" ::: "r4")`), `barrier` (`asm("")`,
  `asm("" ::: "memory")`).
* Judgment calls: `debug-nop` (DEBUG_NOP()), `empty-loop` (`do { } while (0)`), `grouping-loop`
  (`do { a += 4; b++; } while (0);` written in a function body, not a macro: a single pass whose
  body never leaves it with `break` or `continue`, so the loop only groups statements, for
  example in a loop step; the loop notes it adds are what it is for), `empty-if`
  (an `if` with nothing in its body), `single-use-macro` (a statement macro used at one site,
  or a one-statement `do { x = y; } while (0)` wrapper used by one function, tools/statement_macros.py), `volatile` (a volatile local or by-value parameter, including the
  `vu32`/`vs16` family of typedefs, a `T *volatile` or a
  `(volatile T *)&x` cast), `alias` (an `extern ... asm("Symbol")` declaration that gives a
  function a second prototype), `cflags` (a `// CFLAGS:` line other than the default flags,
  outside src/lib) and `raw-offset` (`*(u16 *)((u8 *)p + 0x172)`: a constant byte offset where
  a struct field belongs; the original's C named its fields, and the form can steer cse the way
  a field access doesn't). Each is a concession unless a comment on the same line, or alone on
  the line above, says why the original plausibly had it:

      DEBUG_NOP();  // concession-ok(debug-nop): the release build kept this debug hook

  The reason is required, and `lint` (run by tests/test_concessions.py) rejects an allow comment
  with an unknown or never-excusable kind, no reason, or nothing to excuse.

Tracked kinds are counted for the record (PROGRESS.md) but don't lower a function's score:
`goto` (accepted until phase 4 cleanup). A byte offset that varies (`(u8 *)table + offset`) is
ordinary C and isn't counted.

Library sources (src/lib, the SDK's own code) are exempt from the judgment-call kinds.

Errors and warnings. Run as a linter (`python3 tools/concessions.py [PATH...]`), every unexcused
scored site is an **error**. A **warning** is C a person plausibly would not have written, found by
its spelling, so each one is a question, not a verdict:

* `dead-code`: a call, store or branch the compiler deleted as unreachable after working out a
  condition the C left open (`x < 0` on a value that came from an unsigned halfword). People do
  write dead code by accident; an arm that looks like a real gap in the algorithm can be excused.
  One source check supplements the compiler: an assignment guarded by `(s32)x < 0` where `x` was
  just narrowed with `(u8)` or `(u16)`, which the compiler deletes as a register copy and so
  does not report.
* `proved-zero`: an operation an accepted compiler transformation proved is always zero
  (`(u16)x >> 16`, `(x & 31) >> 5`); rejected speculative combinations do not count.
  These two come from the compiler, not from spelling (tools/deadcode.py; they need scope's
  instrumented agbcc, tools/scope/build_agbcc.sh), so respelling the C does not hide them.
* `dead-local-update`: a block initializes a scalar and updates only that scalar using
  its own value and integer constants, then discards it.
* `once-loop`: a `do { ... } while (0)` with a body, outside a macro, that a `break` or `continue`
  leaves early (a structured exit). One with no exit only groups statements: that is the scored
  `grouping-loop`.
* `stmt-expr`: a `({ ... })` outside a macro, or an expression macro that wraps a single
  assignment in a one-pass loop before returning the assigned temporary.
* `const-local`: a local named for a number (`zero`, `one`, `two`, `zeroX`, `four`, ...), which
  only holds that constant, alone or in a grouped declaration (`u32 kind, zero;`), with or
  without `register`, or a parameter of a `static inline` named that way
  (`Restore(struct A *a, u32 kind, u32 zero)`). A `goto` label, a `return` operand or a struct
  member is not one.
* `literal-local`: any other local that is initialized to a literal (`0x17`, `-1`, `~8`) and never changed
  (`u32 mask = 0x17;` then `if (mask & flags)`), in any declarator of a declaration
  (`int i = 0, limit = 8;`). Also a local whose first use is a separate literal assignment in the
  declaration's own block (`u32 mask; ... mask = 0x17;`, reported at the assignment), and a local
  whose only use is a literal assignment inside an expression (`x & (mask = 0x7f)`). A person
  does name a constant now and then, so
  this is the weakest kind: write the literal where it is used when that matches, and leave
  the rest for the owner to rule on. A loop counter or anything reassigned is not one; a write to
  a member of the same name (`p->state = 1`) or to an inner local that shadows it is not a change.
* `addr-deref`: `*(&x)` in place of `x`.
* `register-local`: a local or parameter declared with the plain `register` keyword and no asm
  register name (that one is a scored `pin`). Period C did use the keyword, so it is a warning,
  but agbcc honors it in allocation, so a match that needs it is steered.
* `subtract-negative`: `x - -y` or `x - (-y)` in place of an addition.
* `duplicate-branches`: the same statements in both arms of an `if`/`else`, or in every arm of a
  `switch` that has a default. The test decides nothing.
* `placeholder-name`: a local named `new_var`, `dummy...` or `fake...`.
* `volatile-view`: a pointer to volatile that isn't a hardware register (the `volatile` kind only
  covers objects and `&x` casts). A global an interrupt writes is volatile in its header instead.
* `local-union`: a union defined inside a function (not a union member of a file-scope struct).
  Two views of one value are ordinary C; two unrelated values sharing storage are not.
* `literal-param`: one constant argument at a call to a small inline bit operation, including
  calls to helpers that also receive runtime masks. Named enum parameters count too.
  Macro arguments bound to mask temporaries are charged likewise. Expression-only flag macros
  do not bind the mask. See notes/flag-accessors_2026-11-25.md
  for the measured exception for the combined pause operation. Parked constants are charged
  by source uses (at least one per binding). The steering-debt subtotal sums both spellings.
  literal_params() retains the legacy definition inventory for historical comparisons.
* `empty-loop-body`: a for/while/do loop whose body is empty or only `DEBUG_PRINT();` and whose
  header waits on nothing outside it (no register, global or call), so it counts a local and
  throws the count away. Busy waits, searches (`keys[j] != key`) and reductions of a value set
  before the loop (`for (; n > 99; n -= 100);`) are ordinary C.

* `alias-local`: a local initialized to a parameter of the same type (`struct A *self = actor;`)
  when neither is changed afterwards and both are still read: two names for one value, which
  only steers allocation or cse (VanargandHead_UpdateMotionPhase, Hresvelgr_UpdateFlinch).
* `literal-first`: a local assigned a literal and masked with the runtime value (`&=`) in the very
  next statement (`u32 mask = ~0x100; mask &= *flags;`, `zero = 1; zero &= flags;`), where
  `x & ~0x100` is what a person writes; the literal goes first only to fix the operand order.

One more comes from macro_sites(), a pass over the statement macros of the tree, reported at each
use of the macro (the expansion is where a function pays for it):

* `macro-steering`: a function-like macro whose body, less its outer `do { } while (0)` (the
  ordinary statement-macro idiom), holds a counted kind (a nested grouping loop, an empty if, a
  const or literal local, literal-first, ...), or a statement macro that is the twin of a static
  inline with the same name (`RATATOSK_SET_FACING` and `Ratatosk_SetFacing`): the inline exists,
  so the macro form is there for the match (the do-while is the device). The note names the
  macro and what it holds.

Four more come from helper_sites(), a pass over the static inlines (and store macros) a unit can
see, reported at each call, because the steering a match depends on sits behind the call:

* `selector-param`: a constant argument for a parameter the inline only tests (`if (style ==
  GRAB)`, `offset == 0x2D4 ? a : b`), when no call anywhere passes a runtime value there.
* `store-helper`: a helper that only stores its argument through a pointer (`*slot = value`, a
  cast member view, `bits |= *field; *field = bits`) or a store macro through a temporary pointer
  (`GameState_Store`). A plain member setter (`p->duration = value`) is not one.
* `field-address`: a helper that returns, or writes through an out-pointer, the address of a
  member of its argument's own object (`return &actor->base.colliderA;`).
* `single-use-predicate`: the only call of a unit's own inline that turns a condition into 0 or 1.

Warnings don't lower a score. The order of work is errors to zero, then warnings to zero, adding
none. A warning is silenced the way a linter's is, by a `concession-ok(kind): reason` comment, and
the reason has to argue that the original authors wrote it this way ("the SDK's DmaSet macro reads
the register back"). A reason that talks about the compiler (registers, allocation, reload,
matching) is an admission, not a justification, and `lint` rejects it.
"""
from __future__ import annotations

import os
import re
from dataclasses import dataclass, field
from functools import lru_cache
from pathlib import Path

from source_layout import is_upstream

HARD = ("pin", "operand", "clobber", "barrier")
EXCUSABLE = ("debug-nop", "empty-loop", "empty-if", "single-use-macro", "volatile", "alias", "cflags", "raw-offset",
             "grouping-loop")
SCORED = HARD + EXCUSABLE
COMPILER = ("dead-code", "proved-zero")  # found by tools/deadcode.py, not by sites()
TREE = ("literal-param",)  # found by literal_params(), a pass over the whole tree, not by sites()
# found by helper_sites(), at each call of a static inline or store macro the unit can see
HELPER = ("selector-param", "store-helper", "field-address", "single-use-predicate")
# found by macro_sites(), at each use of a statement macro whose body steers (see _macro_index)
MACRO = ("macro-steering",)
WARN = COMPILER + ("once-loop", "stmt-expr", "const-local", "literal-local", "addr-deref",
        "subtract-negative", "duplicate-branches", "placeholder-name", "volatile-view", "local-union",
        "dead-local-update", "register-local", "empty-loop-body", "alias-local", "literal-first") + TREE + HELPER \
    + MACRO
TRACKED = ("goto",)
# words that make a concession-ok reason an admission of steering rather than a claim about the original
ADMISSION = re.compile(
    r"\b(?:alloc\w*|regalloc|registers?|reload\w*|regmove|combine|priorit\w*|match\w*|steer\w*|spill\w*|"
    r"lifetimes?|codegen|pseudo\w*|jump2|g?cse|scaffold\w*|pins?|pinned|permut\w*|byte-identical|r\d{1,2}|"
    r"the compiler (?:needs|wants|picks|keeps|puts))\b", re.I)
DEFAULT_CFLAGS = {"-O2", "-mthumb-interwork"}

_REG = r"(?:r\d+|sl|fp|ip|sb|lr)"
# A register declaration can name its register through a function-like macro parameter.
REGISTER_BINDING = r'\b(?:asm|__asm__)\s*\(\s*(?:"\w+"|[A-Za-z_]\w*)\s*\)'
# an asm("") statement; its operands decide the kind
_ASM_EMPTY = re.compile(r'\b(?:asm|__asm__)\s*(?:volatile\s*|__volatile__\s*)?\(\s*""\s*(?P<rest>(?:[^;()]|\([^()]*\))*)\)')
_REGEX = {
    "pin": re.compile(r'\bregister\b[^;{}]*?' + REGISTER_BINDING + r'|\b(?:asm|__asm__)\s*\(\s*"%s"\s*\)' % _REG),
    "debug-nop": re.compile(r"\bDEBUG_NOP\s*\(\s*\)"),
    "empty-loop": re.compile(r"\bdo\s*\{\s*\}\s*while\s*\(\s*0\s*\)"),
    # an if with nothing in its body; one whose body is DEBUG_PRINT() (include/debug.h) is ordinary C
    "empty-if": re.compile(r"\bif\s*\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)\s*(?:\{\s*\}|;)"),
    "volatile": re.compile(
        r"(?<![*\w])volatile\s+(?:const\s+)?(?:unsigned\s+|signed\s+|struct\s+)?\w+"
        r"\s+(?:const\s+)?(?!(?:const|volatile|restrict)\b)\w+\s*[=;,\[)]"
        r"|\*\s*volatile\b"
        r"|\(\s*(?:volatile\s+(?:const\s+)?\w+|v[us](?:8|16|32))\s*\*\s*\)\s*&\s*(?!REG_)"),
    "goto": re.compile(r"\bgoto\b"),
    "raw-offset": re.compile(r"\*\s*\(\s*(?:const\s+)?(?:volatile\s+)?(?:v?[us](?:8|16|32)|s?int|void)\s*\*\s*\)\s*"
                             r"\(\s*\(\s*(?:const\s+)?u8\s*\*\s*\)\s*[\w>.\-\[\]]+\s*\+\s*(?:0x[0-9A-Fa-f]+|\d+)\s*\)"),
}
# a local named for a number: zero, one, zeroX, two_, four2 (not zeroed, oneshot, tenth)
_NUMBER_NAME = (r"(?:zero|one|two|three|four|five|six|seven|eight|nine|ten|sixteen|minusOne|negOne|allOnes)"
                r"(?:[A-Z_0-9]\w*)?")
_LITERAL_DIGITS = r"(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*"
_LITERAL = r"(?:-|~\s*)?" + _LITERAL_DIGITS  # `~0x141C0` is as much a literal as `-1`
_DECL_TYPE = (r"(?:(?:register|const)\s+){0,2}(?:unsigned\s+|signed\s+)?"
              r"(?!v[us]\d|volatile\b|goto\b|return\b|static\b|else\b|case\b|register\b|const\b)\w+\s+\*?")
# A local declaration: its first declarator follows the type; _local_declarations walks the rest.
_DECL_START = re.compile(r"(?m)(?:^[ \t]+|(?<=[{;])[ \t]*)" + _DECL_TYPE + r"(?P<first>[A-Za-z_]\w*)(?=\s*[=,;\[])")
_DECL_PUNCT = re.compile(r"[][(){},;]")
_DECLARATOR = re.compile(r"\s*\*?\s*([A-Za-z_]\w*)\s*")
_LOCAL_CHANGE = (r"\b{0}\s*(?:[-+*/|&^%]|<<|>>)?=(?!=)|\b{0}\s*(?:\+\+|--)|(?:\+\+|--)\s*{0}\b"
                 r"|(?:[(,=?:]|\breturn)\s*&\s*{0}\b")
_MEMBER_ACCESS = re.compile(r"(?:->|\.)\s*[A-Za-z_]\w*")
_RECORD_HEAD = re.compile(r"\b(?:struct|union)\s*(?:[A-Za-z_]\w*\s*)?\{")
_QUOTED = re.compile(r'"(?:\\.|[^"\\\n])*"' r"|'(?:\\.|[^'\\\n])*'")
_INTEGER_SCALAR = r"[us](?:8|16|32|64)"
_DEAD_LOCAL_BLOCK = re.compile(
    rf"(?m)^[ \t]*\{{\s*{_INTEGER_SCALAR}\s+(?P<name>[A-Za-z_]\w*)\s*=\s*"
    rf"(?:\(\s*{_INTEGER_SCALAR}\s*\)\s*)?(?:[A-Za-z_]\w*|{_LITERAL})\s*;"
    r"(?P<updates>(?:\s*(?P=name)\s*(?:<<|>>|[-+*/%&^|])?=(?!=)[^;{}]+;)+)\s*\}"
)
_WARN_REGEX = {
    "stmt-expr": re.compile(r"\(\s*\{"),
    "addr-deref": re.compile(r"\*\s*\(\s*&\s*\w+\s*\)"),
    "subtract-negative": re.compile(r"(?:[)\]]|\b(?!(?:return|case|sizeof|_Alignof)\b)\w+)"
                                    r"\s*-(?:\s+|\s*\(\s*)-\s*(?=[A-Za-z_])"),
    # the plain `register` keyword with no asm binding (that is a `pin`): agbcc's local-alloc
    # and global-alloc treat it as a hint, so it steers allocation even without a register name
    "register-local": re.compile(r"\bregister\b(?![^;{}]*?\b(?:asm|__asm__)\s*\()"),
    "placeholder-name": re.compile(r"(?m)^[ \t]+[\w \t]*?\w[ \t]+\**\s*(?:new_var\w*|dummy\w*|fake\w*)\s*[=;,\[]"),
    "volatile-view": re.compile(
        r"\(\s*(?:const\s+)?volatile\s+(?:const\s+)?\w+\s*\*\s*\)\s*(?!&|REG_|0x0?4[0-9A-Fa-f]{6}\b)[\w(*]"
        r"|(?m:^[ \t]+(?:const\s+)?volatile\s+(?:const\s+)?\w+\s*\*\s*\w+\s*[=;])"),
}
_LOCAL_UNION = re.compile(r"(?m)^[ \t]*union\b[^;{}()]*\{")
_ONCE_END = re.compile(r"\}\s*while\s*\(\s*0\s*\)")
_IF_ELSE = re.compile(r"\bif\s*\([^{};]*?\)\s*\{(?P<yes>[^{}]*)\}"
                      r"\s*else\s*\{(?P<no>[^{}]*)\}")
_SWITCH = re.compile(r"\bswitch\s*\([^{};]*?\)\s*\{(?P<body>[^{}]*)\}")
_SWITCH_LABEL = re.compile(r"\b(?:case\s+[^:;\n]+|(?P<default>default))\s*:")
_SWITCH_EXIT = re.compile(r"(?:^|;)\s*(?:break|return\b[^;]*|goto\s+\w+)\s*;\s*$")
_MACRO_DEF = re.compile(r"(?m)^[ \t]*#[ \t]*define(?:.*\\\n)*.*$")
_WRAPPED_EXPR_MACRO = re.compile(
    r"[ \t]*#[ \t]*define[ \t]+\w+\([^()\n]*\)\s*\(\s*\{"
    r"\s*(?:[A-Za-z_]\w*\s+)+(?:\*\s*)*(?P<temporary>[A-Za-z_]\w*)\s*;"
    r"\s*do\s*\{\s*(?P=temporary)\s*=(?!=)[^;{}]+;\s*\}\s*while\s*\(\s*0\s*\)\s*;"
    r"\s*(?P=temporary)\s*;\s*\}\s*\)\s*"
)
_ALIAS = re.compile(r'^[^\n#]*\b(\w+)\s*\([^;{}]*\)\s*(?:asm|__asm__)\s*\(\s*"[A-Za-z_]\w*"\s*\)\s*;', re.M)
_CFLAGS = re.compile(r"^// CFLAGS: (.*)$", re.M)
_ALLOW = re.compile(r"concession-ok\(([\w,\s-]*)\)\s*:?\s*(.*?)\s*(?:\*/|$)", re.M)
_COMMENTS = re.compile(r'"(?:\\.|[^"\\\n])*"|/\*.*?\*/|//[^\n]*', re.S)
_VOLATILE_TYPEDEF = re.compile(
    r"\bv(?:[us](?:8|16|32|64)|bool(?:8|16|32))\s+(?:const\s+)?"
    r"(?!(?:const|volatile|restrict)\b)[A-Za-z_]\w*\s*[=;,\[)]")
_FUNCTION_BODY = re.compile(r"[A-Za-z_][\w\s\*]*?\b\w+\s*\([^;{]*\)\s*\{", re.S)
_FUNCTION_MACRO = re.compile(r"#\s*define\s+\w+\(")
# A value narrowed to unsigned just before `(s32)x < 0` can't be negative, so the guarded
# assignment is dead. Only the simple case: a change to the local or arithmetic after the cast
# could invalidate the range.
_NARROW_NEGATIVE_ASSIGNMENT = re.compile(
    r"(?m)^[ \t]+(?:const\s+)?[us]32\s+(?P<local>[A-Za-z_]\w*)\s*=\s*"
    r"\(\s*u(?:8|16)\s*\)\s*(?:\(\s*[us]32\s*\)\s*)?"
    r"[A-Za-z_]\w*(?:\s*(?:->|\.)\s*[A-Za-z_]\w*)*\s*;\s*"
    r"if\s*\(\s*\(\s*s32\s*\)\s*(?P=local)\s*<\s*0\s*\)\s*"
    r"(?:\{\s*)?(?P<assignment>[A-Za-z_]\w*\s*=(?!=)[^;{}]+;)"
)


@dataclass(frozen=True)
class Site:
    line: int  # 1-based, in the text scanned
    kind: str
    excused: bool = False
    weight: int = field(default=1, compare=False, kw_only=True)
    note: str = field(default="", compare=False)  # detail for the report ("12 call sites, ...")
    offset: int = field(default=-1, compare=False, kw_only=True)
    argument: int = field(default=-1, compare=False, kw_only=True)


def strip(text: str) -> str:
    """TEXT with comments blanked out (newlines kept, so line numbers hold)."""
    def blank(m):
        s = m.group(0)
        return s if s.startswith('"') else re.sub(r"[^\n]", " ", s)
    return _COMMENTS.sub(blank, text)


def _line(text: str, pos: int) -> int:
    return text.count("\n", 0, pos) + 1


def allows(text: str) -> dict[int, dict[str, str]]:
    """{line: {kind: reason}}: the lines each concession-ok comment covers (its own line, and the
    next line when the comment stands alone)."""
    out: dict[int, dict[str, str]] = {}
    lines = text.splitlines()
    for m in _ALLOW.finditer(text):
        line = _line(text, m.start())
        kinds = [k.strip() for k in m.group(1).split(",") if k.strip()]
        before = lines[line - 1][:lines[line - 1].find("concession-ok")] if line <= len(lines) else ""
        covered = [line]
        if re.fullmatch(r"\s*(//|/\*)\s*", before):
            covered.append(line + 1)
        for ln in covered:
            for k in kinds:
                out.setdefault(ln, {})[k] = m.group(2)
    return out


def is_library(path) -> bool:
    return is_upstream(path)


def asm_kind(rest: str) -> str:
    """operand, clobber or barrier, for the text after the "" of an asm("") statement."""
    parts = rest.split(":")
    if len(parts) > 1 and "(" in ":".join(parts[1:3]):
        return "operand"
    if len(parts) > 3 and re.search(r'"%s"' % _REG, parts[3]):
        return "clobber"
    return "barrier"


def _blank(m) -> str:
    return re.sub(r"[^\n]", " ", m.group(0))


def _function_items(code: str, *, include_macros=False):
    """(offset, text) of each function definition in CODE, and of each function-like macro on request."""
    from merge_unit import items

    offset = 0
    for item in items(code):
        start = code.find(item, offset)
        offset = start + len(item)
        declaration = item.lstrip()
        if _FUNCTION_BODY.match(declaration) or (include_macros and _FUNCTION_MACRO.match(declaration)):
            yield start, item


def _volatile_typedef_locals(code: str):
    """Offsets of scalar volatile-typedef declarations (locals and by-value parameters) in
    functions and macros.

    Top-level register layouts, globals and typedefs are not automatic locals.
    Pointer declarations are intentionally excluded, just as for volatile T *reg.
    """
    if not _VOLATILE_TYPEDEF.search(code):
        return
    for start, item in _function_items(code, include_macros=True):
        # String contents are data even when they spell a declaration.
        declarations = _COMMENTS.sub(_blank, item)
        for match in _VOLATILE_TYPEDEF.finditer(declarations):
            yield start + match.start()


def _scope_end(code: str, start: int) -> int:
    """Offset of the `}` that closes the block START is in (len(CODE) when there is none)."""
    depth = 0
    for token in _DECL_PUNCT.finditer(code, start):
        if token[0] == "{":
            depth += 1
        elif token[0] == "}":
            if not depth:
                return token.start()
            depth -= 1
    return len(code)


def _record_bodies(code: str):
    """(start, end) of each struct or union body: what is declared there is a member, not a local."""
    for head in _RECORD_HEAD.finditer(code):
        end = _scope_end(code, head.end())
        if end < len(code):
            yield head.end(), end


def _local_declarations(code: str):
    """Each indented declaration as [(name, offset, end, init), ...], one entry per declarator
    (`u32 a = 1, b, c = f(x, y);` has three). END is the offset after the declarator's `,` or `;`.
    INIT is None without an initializer, True for an integer literal, False for anything else.
    Commas inside calls, subscripts and braces do not start a declarator."""
    for declaration in _DECL_START.finditer(code):
        start = declaration.start("first")
        depth, found = 0, []
        for token in _DECL_PUNCT.finditer(code, start):
            char = token[0]
            if char in "([{":
                depth += 1
            elif char in ")]}":
                if not depth:
                    break  # a parameter list or an expression, not a declaration
                depth -= 1
            elif not depth:
                item = _DECLARATOR.match(code, start, token.start())
                if not item:
                    break
                init = None if item.end() == token.start() else \
                    (code[item.end():token.start()].lstrip().startswith("=") and
                     _is_constant_arg(code[item.end():token.start()].lstrip()[1:]))
                found.append((item[1], item.start(1), token.end(), init))
                if char == ";":
                    yield found
                    break
                start = token.end()


def _constant_locals(code: str, weights):
    """(offset, kind) for const-local and literal-local in CODE (macros and strings blanked)."""
    # A write to actor->state or sprite.state cannot modify a local named state.
    masked = _MEMBER_ACCESS.sub(lambda m: "@" * len(m[0]), code)
    declarators = [d for declaration in _local_declarations(code) for d in declaration]
    bindings: dict[str, list[int]] = {}
    for name, pos, _, _ in declarators:
        bindings.setdefault(name, []).append(pos)
    assigned = {m[1] for m in re.finditer(r"\b(\w+)\s*=(?!=)", masked)}
    records = None
    recovered = _fixed_accessor_masks(code)
    for name, pos, end, init in declarators:
        if pos in recovered:
            continue
        if init is False:
            continue
        numbered = bool(re.fullmatch(_NUMBER_NAME, name))
        if numbered:
            if records is None:
                records = list(_record_bodies(code))
            if any(start <= pos < stop for start, stop in records):
                continue
        if init is None and name not in assigned:
            if numbered:
                yield pos, "const-local"
            continue
        # The rest of the declaration's block, less the blocks of inner locals of the same name:
        # a write before an inner binding or after its block still changes this one.
        limit = _scope_end(code, end)
        body = masked[end:limit]
        for shadow in bindings[name]:
            if end <= shadow < limit:
                stop = _scope_end(code, shadow)
                body = body[:shadow - end] + " " * (stop - shadow) + body[stop - end:]
        n = re.escape(name)
        if init is None:
            first = re.search(rf"\b{n}\b", body)
            if not first:
                if numbered:
                    yield pos, "const-local"
                continue
            before = body[:first.start()].rstrip()
            assignment = re.compile(r"\s*=([^;{}]+);").match(body, first.end())
            # Only a statement of the declaration's own block counts as its first assignment: a
            # nested, conditional or labeled write, or one a goto can skip, depends on control flow.
            if assignment and _is_constant_arg(assignment[1]) and before.count("{") == before.count("}") and before[-1:] in ("", ";", "}") \
                    and not re.search(r"\bgoto\b", before):
                if not numbered:
                    pos = end + first.start()
                body = body[assignment.end():]
            else:
                # `sample & (mask = 0x7f)` where mask is never read: the local only carries the literal
                inside = re.search(rf"\(\s*({n})\s*=\s*{_LITERAL}\s*\)", body)
                if numbered:
                    yield pos, "const-local"
                elif inside and len(re.findall(rf"\b{n}\b", body)) == 1:
                    yield end + inside.start(1), "literal-local"
                continue
        if re.search(_LOCAL_CHANGE.format(n), body):
            if numbered:
                yield pos, "const-local"
        else:
            weights[pos] = max(1, len(re.findall(rf"\b{n}\b", body)))
            yield pos, "const-local" if numbered else "literal-local"


def _statements(source: str, start: int, end: int) -> str:
    """SOURCE[start:end] with spacing normalized, except inside quotes, for comparing two arms."""
    out, last = [], start
    for quoted in _QUOTED.finditer(source, start, end):
        out += [re.sub(r"\s+", "", re.sub(r"\b\s+\b", "\0", source[last:quoted.start()])), quoted[0]]
        last = quoted.end()
    out.append(re.sub(r"\s+", "", re.sub(r"\b\s+\b", "\0", source[last:end])))
    return "".join(out).replace("\0", " ")


def _duplicate_branches(code: str, source: str):
    """Offsets of an if/else or a switch whose arms all hold the same statements. CODE is SOURCE
    with quoted text blanked: the structure comes from CODE, the comparison from SOURCE, so
    arms that differ only in a string are different."""
    for match in _IF_ELSE.finditer(code):
        yes = _statements(source, *match.span("yes"))
        if yes and yes == _statements(source, *match.span("no")):
            yield match.start()
    for match in _SWITCH.finditer(code):
        body_start, body_end = match.span("body")
        labels = list(_SWITCH_LABEL.finditer(code, body_start, body_end))
        if not any(label["default"] for label in labels):
            continue
        ends = [label.start() for label in labels[1:]] + [body_end]
        arms = [_statements(source, label.end(), end) for label, end in zip(labels, ends)]
        if not arms[-1]:
            continue
        # Consecutive labels without statements already share a single arm.
        arms = [arm for arm in arms if arm]
        if len(arms) > 1 and _SWITCH_EXIT.search(arms[0]) and all(arm == arms[0] for arm in arms[1:]):
            yield match.start()


def _warn_sites(code: str, weights, loops_only=False):
    """(offset, kind) for the warning kinds in CODE (comments already blanked), and the scored
    `grouping-loop`, the only one LOOPS_ONLY (no warning kind wanted) computes."""
    if loops_only:
        yield from _once_loops(_QUOTED.sub(_blank, _MACRO_DEF.sub(_blank, code)))
        return
    for macro in _MACRO_DEF.finditer(code):
        if _WRAPPED_EXPR_MACRO.fullmatch(macro.group(0).replace("\\\n", " ")):
            yield macro.start(), "stmt-expr"
    source = _MACRO_DEF.sub(_blank, code)  # otherwise a macro's body is its own business
    code = _QUOTED.sub(_blank, source)  # and quoted text is data
    for kind, rx in _WARN_REGEX.items():
        for m in rx.finditer(code):
            yield m.start(), kind
    if _LOCAL_UNION.search(code):
        for start, item in _function_items(code):
            for m in _LOCAL_UNION.finditer(item):
                yield start + m.start(), "local-union"
    for m in _DEAD_LOCAL_BLOCK.finditer(code):
        updates = m["updates"]
        name = re.escape(m["name"])
        operators = re.sub(rf"(?<!\w)(?:{name}|{_LITERAL})(?!\w)", "", updates)
        if re.fullmatch(r"[\s()+\-*/%&|^~<>=!;]+", operators):
            yield m.start("updates") + len(updates) - len(updates.lstrip()), "dead-local-update"
    yield from _constant_locals(code, weights)
    for m in _INLINE_DEF.finditer(code):  # `u32 zero` as an inline's parameter is the same local
        params_start = m.start("params")
        for param in re.finditer(r"[^,]+", m["params"]):
            scalar = _SCALAR_PARAM.fullmatch(param[0])
            if scalar and re.fullmatch(_NUMBER_NAME, scalar[1]):
                yield params_start + param.start() + scalar.start(1), "const-local"
    for offset in _duplicate_branches(code, source):
        yield offset, "duplicate-branches"
    yield from _once_loops(code)
    yield from _empty_loop_bodies(code)
    yield from _alias_locals(code)
    for m in _LITERAL_FIRST.finditer(code):
        yield m.start("name"), "literal-first"


# `mask = ~0x100; mask &= *flags;`: a mask staged in a local, then combined with the value (only
# `&=`: `sum = 0; sum += a;` and `bits = 0; bits |= f;` are an accumulator's start)
_LITERAL_FIRST = re.compile(r"(?<![\w.>])(?P<name>[A-Za-z_]\w*)\s*=\s*(?:\(\s*\w+\s*\)\s*)?" + _LITERAL
                            + r"\s*;\s*(?P=name)\s*&=")
_ALIAS_DECL = re.compile(r"(?m)^[ \t]+(?:const\s+)?(?P<type>(?:struct\s+|union\s+)?\w+)\s*(?P<star>\**)\s*"
                         r"(?P<name>[A-Za-z_]\w*)\s*=\s*(?P<source>[A-Za-z_]\w*)\s*;")


def _alias_locals(code: str):
    """(offset, 'alias-local') for `T *self = param;` where neither name changes later and both
    are read afterwards (CODE has macros and quotes blanked)."""
    for start, item in _function_items(code):
        brace = item.find("{")
        if brace < 0:
            continue
        head, body = item[:brace], item[brace:]
        masked = _MEMBER_ACCESS.sub(lambda m: "@" * len(m[0]), body)
        for m in _ALIAS_DECL.finditer(masked):
            name, source = m["name"], m["source"]
            if name == source or m["type"] in ("return", "else", "goto", "case"):
                continue
            star = re.escape(m["star"])
            if not re.search(rf"\b{re.escape(m['type'])}\s*{star}\s*{source}\s*[,)]", head):
                continue  # not a parameter of that type
            rest = masked[m.end():]
            if any(re.search(_LOCAL_CHANGE.format(n), rest) for n in (name, source)):
                continue
            if re.search(rf"\b{name}\b", rest) and re.search(rf"\b{source}\b", rest):
                yield start + brace + m.start("name"), "alias-local"


_LOOP_HEAD = re.compile(r"\b(?P<kind>for|while)\s*\(")
_NOTHING = re.compile(r"\s*(?:;|\{\s*(?:DEBUG_PRINT\s*\([^()]*\)\s*;\s*)?\})")
# a wait for something outside the loop: a hardware register, a global an interrupt sets, a call
_WAIT = re.compile(r"\bREG_\w+|\bg[A-Z]\w*|\bv[us](?:8|16|32)\b|\bvolatile\b|\b[A-Za-z_]\w*\s*\(")


def _empty_loop_bodies(code: str):
    """(offset, "empty-loop-body") for each for/while/do loop in CODE whose body is empty or only
    `DEBUG_PRINT();` and whose header waits on nothing outside the loop (no register, global or
    call): the loop counts a local and throws the count away. `do { } while (0)` is the scored
    `empty-loop`. A busy wait (`while (REG_DMA3CNT_H & 0x8000) {}`), a search
    (`for (j = 0; j < n && keys[j] != key; j++);`) and a `for` with no initializer, which reduces
    a value set before it, are ordinary C."""
    for m in _LOOP_HEAD.finditer(code):
        depth, i = 1, m.end()
        while i < len(code) and depth:
            depth += {"(": 1, ")": -1}.get(code[i], 0)
            i += 1
        header = code[m.end():i - 1]
        if m["kind"] == "while" and code[:m.start()].rstrip().endswith("}"):
            # the tail of a do-while: its body is the block before it
            end = len(code[:m.start()].rstrip()) - 1
            depth, j = 0, end
            while j >= 0:
                depth += {"}": 1, "{": -1}.get(code[j], 0)
                if not depth:
                    break
                j -= 1
            if not re.search(r"\bdo\s*$", code[:j]) or not _NOTHING.fullmatch(code[j:end + 1]):
                continue
            if re.fullmatch(r"\s*0\s*", header):
                continue  # the scored empty-loop
            start = j
        elif _NOTHING.match(code, i):
            start = m.start()
        else:
            continue
        if m["kind"] == "for" and (re.match(r"\s*;", header) or re.search(r"\[|&&|\|\|", header)):
            continue  # a search (`tbl[j] != key`) or a reduction of a value set before the loop
        if not _WAIT.search(header):
            yield start, "empty-loop-body"


def _once_loops(code: str):
    """(offset, kind) of each `do { body } while (0)` with a body in CODE (macros blanked)."""
    for m in _ONCE_END.finditer(code):
        depth, i = 0, m.start()
        while i >= 0:
            if code[i] == "}":
                depth += 1
            elif code[i] == "{":
                depth -= 1
                if depth == 0:
                    break
            i -= 1
        if i >= 0 and code[i + 1:m.start()].strip():
            yield m.start(), "once-loop" if _leaves_early(code[i + 1:m.start()]) else "grouping-loop"


_OWNER = re.compile(r"\b(?:for|while|switch)\s*\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)\s*$|\bdo\s*$")


def _leaves_early(body: str) -> bool:
    """True when BODY (a do-while(0)'s, comments blanked) has a `break` or `continue` of its own: one not
    inside a nested loop (or, for `break`, a nested switch) of the body."""
    for m in re.finditer(r"\b(break|continue)\s*;", body):
        owners, depth, i = [], 0, m.start() - 1
        while i >= 0:  # the headers of the blocks that enclose the statement, innermost first
            if body[i] == "}":
                depth += 1
            elif body[i] == "{":
                if depth == 0:
                    head = _OWNER.search(body[max(0, i - 400):i])
                    owners.append(head.group(0).split("(")[0].strip() if head else "")
                else:
                    depth -= 1
            i -= 1
        # an unbraced `for (...) break;`: the header right before the statement owns it
        bare = _OWNER.search(body[max(0, m.start() - 400):m.start()])
        if bare:
            owners.insert(0, bare.group(0).split("(")[0].strip())
        if not any(o in ("for", "while", "do") or (o == "switch" and m.group(1) == "break") for o in owners):
            return True
    return False


def sites(text: str, path=None, *, single_use=frozenset(), kinds=SCORED + WARN + TRACKED,
          split_locals=False) -> list[Site]:
    """Every concession in TEXT (a function body, a unit or a header), excused or not.
    SINGLE_USE names the statement macros used at only one site in the tree.
    SPLIT_LOCALS exposes each binding even if several share a diagnostic line."""
    code = strip(text)
    ok = allows(text)
    library = is_library(path)
    found: list[Site] = []
    volatile_spans = []

    weights = {}

    def add(pos, kind):
        line = _line(code, pos)
        excused = kind in EXCUSABLE + WARN and (library or kind in ok.get(line, {}))
        found.append(Site(line, kind, excused, weight=weights.get(pos, 1), offset=pos))

    for m in _ASM_EMPTY.finditer(code):
        kind = asm_kind(m.group("rest"))
        if kind in kinds:
            add(m.start(), kind)
    for kind, rx in _REGEX.items():
        if kind in kinds:
            for m in rx.finditer(code):
                add(m.start(), kind)
                if kind == "volatile":
                    volatile_spans.append(m.span())
    if "volatile" in kinds:
        for pos in _volatile_typedef_locals(code):
            if not any(start <= pos < end for start, end in volatile_spans):
                add(pos, "volatile")
    if any(k in kinds for k in WARN + ("grouping-loop",)) and not library:
        seen = set()
        for pos, kind in _warn_sites(code, weights, loops_only=not any(k in kinds for k in WARN)):
            if kind in kinds and ((_line(code, pos), kind) not in seen or
                                  split_locals and kind in ("const-local", "literal-local")):
                seen.add((_line(code, pos), kind))
                add(pos, kind)
            elif kind in kinds and kind in ("const-local", "literal-local"):
                # Multiple bindings on one declaration line share its diagnostic.
                for i, site in enumerate(found):
                    if site.kind == kind and site.line == _line(code, pos):
                        found[i] = Site(site.line, kind, site.excused, weight=site.weight + weights.get(pos, 1))
                        break
    if "single-use-macro" in kinds and single_use:
        rx = re.compile(r"\b(" + "|".join(map(re.escape, sorted(single_use))) + r")\s*\(")
        for m in rx.finditer(code):
            if not re.match(r"[ \t]*#[ \t]*define\b", code[code.rfind("\n", 0, m.start()) + 1:m.start()]):
                add(m.start(), "single-use-macro")
    return sorted(found, key=lambda s: (s.line, s.kind))


def aliases(text: str, path=None) -> dict[str, bool]:
    """{name: excused} for the functions TEXT declares with an asm("Symbol") label."""
    code = strip(text)
    ok = allows(text)
    return {m.group(1): is_library(path) or "alias" in ok.get(_line(code, m.start()), {})
            for m in _ALIAS.finditer(code)}


def cflags(text: str, path=None) -> Site | None:
    """The unit's // CFLAGS: override as a site, or None when it has the default flags."""
    m = _CFLAGS.search(text)
    if not m or set(m.group(1).split()) <= DEFAULT_CFLAGS | {"-fhex-asm"} and \
            DEFAULT_CFLAGS <= set(m.group(1).split()):
        return None
    line = _line(text, m.start())
    return Site(line, "cflags", is_library(path) or "cflags" in allows(text).get(line, {}))


def compiler_sites(path, text=None, *, events=None) -> list[Site]:
    """The dead-code and proved-zero sites on PATH's own lines (a unit under src/), from the
    instrumented compiler. Empty for headers and when the compiler isn't built.

    The compiler's report leaves out register-only deletions because most are incidental. An
    assignment under a guard that an explicit narrowing makes impossible is recovered from the
    source (_NARROW_NEGATIVE_ASSIGNMENT)."""
    import deadcode
    rel = str(path).replace("\\", "/")
    if not rel.endswith(".c") or is_library(rel) or not deadcode.available():
        return []
    if text is None:
        text = open(os.path.join(deadcode.ROOT, rel), errors="replace").read()
    ok = allows(text)
    if events is None:
        events = deadcode.unit(rel)
    seen = {(line, kind) for kind, file, line, _, _ in events if file == rel}
    code = strip(text)
    for guard in _NARROW_NEGATIVE_ASSIGNMENT.finditer(code):
        seen.add((_line(code, guard.start("assignment")), "dead-code"))
    return [Site(line, kind, kind in ok.get(line, {})) for line, kind in sorted(seen)]


_SCALAR_TYPE = (r"(?:(?:unsigned|signed)\s+)?(?:[us](?:8|16|32|64)|bool(?:8|16|32)|int|short|long|char)"
                r"|unsigned|signed|enum\s+[A-Za-z_]\w*")
_SCALAR_CAST = re.compile(r"\(\s*(?:const\s+)?(?:" + _SCALAR_TYPE + r")\s*\)")
_SCALAR_PARAM = re.compile(r"\s*(?:const\s+)?(?:" + _SCALAR_TYPE + r")\s+(?:const\s+)?([A-Za-z_]\w*)\s*")
_INLINE_DEF = re.compile(
    r"(?m)^[ \t]*(?:static\s+(?:inline|__inline__)|inline\s+static)\b[^;{}()=]*?"
    r"\b(?P<name>[A-Za-z_]\w*)\s*\((?P<params>[^(){};]*)\)\s*\{")
_OPERATOR = r"<<=|>>=|[-+*/%&|^]=|&&|\|\||==|!=|<=|>=|<<|>>|\+\+|--|[-+*/%&|^~=<>!,?:\[;{}]"
_OPERATOR_BEFORE = re.compile(r"(?:" + _OPERATOR + r")$")
_OPERATOR_AFTER = re.compile(_OPERATOR)
_BITWISE = ("&", "|", "^", "~", "<<", ">>")
_BITWISE_STORE = ("&=", "|=", "^=", "<<=", ">>=")
# a call argument that is a constant: literals and ALL_CAPS names, joined by constant operators
_CONSTANT_ARG = re.compile(r"(?:\s|[-+~*()|&^]|<<|>>|(?<![\w.])(?:" + _LITERAL_DIGITS
                           + r"|[A-Z][A-Z0-9_]*)(?![\w.]))+")
_DECLARED_ARG = re.compile(r"\s*(?:void|(?:const\s+|struct\s+|union\s+|enum\s+)*[A-Za-z_]\w*[\s*]+\**\s*[A-Za-z_]\w*)\s*")
_INCLUDE = re.compile(r'(?m)^[ \t]*#[ \t]*include[ \t]+"([^"\n]+)"')
_literal_params_cache: dict[str, dict] = {}  # root -> _tree_index


def _operand_use(body: str, start: int, end: int) -> bool:
    """True when the operand at BODY[start:end] is an operand of a bitwise operation: `&`, `|`,
    `^`, `~`, a shift, or the right side of `&=`, `|=`, `^=`, `<<=`, `>>=`. A plain assignment of
    it (a setter) is not one. BODY has its member accesses (`->name`, `.name`) replaced by `@`s."""
    i, before = start, None
    while before is None:
        head = body[:i].rstrip()
        if head.endswith("("):  # look out through the parentheses around it
            outer = head[:-1].rstrip()
            word = re.search(r"\w+$", outer)
            if word and word[0] not in ("if", "while", "return", "switch"):
                return False  # an argument of a call
            if word:
                before = ""
            i = len(head) - 1
            continue
        m = _OPERATOR_BEFORE.search(head)
        before = m[0] if m else ""
        if before in ("&", "*", "-", "+") and not re.search(r"[\w)\]@]$", head[:m.start()].rstrip()):
            return False  # address-of, dereference or sign
    tail = body[end:].lstrip()
    closed = tail.startswith(")")
    while tail.startswith(")"):
        tail = tail[1:].lstrip()
    m = _OPERATOR_AFTER.match(tail)
    after = m[0] if m else ""
    # a plain `=` decides nothing: `p->flags = mask | p->flags` is a bitwise use, `p->state = value` a setter
    if before not in _BITWISE + _BITWISE_STORE + ("", "=", ";", "{", "}", "!", "?", ":", "&&", "||"):
        return False
    if not closed and after not in _BITWISE + ("", ";", "?", ":", "&&", "||"):
        return False
    return before in _BITWISE + _BITWISE_STORE or (not closed and after in _BITWISE)


def _inline_definitions(code: str):
    """(name, offset, {parameter index: name}) for each static inline in CODE (comments blanked)
    that literal-param could report: a short body and an integer parameter used only as an
    operand of bitwise operations."""
    for m in _INLINE_DEF.finditer(code):
        stop = _scope_end(code, m.end())
        body = _SCALAR_CAST.sub("", _QUOTED.sub(_blank, code[m.end():stop]))
        body = _MEMBER_ACCESS.sub(lambda access: "@" * len(access[0]), body)  # p->mask is not the parameter mask
        if body.count(";") > 2 and any(word not in _NOT_CALLS for word in _CALLED.findall(body)):
            continue  # a longer helper that does more than move bits (it calls something)
        params = {}
        for index, param in enumerate(m["params"].split(",")):
            scalar = _SCALAR_PARAM.fullmatch(param)
            if not scalar:
                continue
            uses = list(re.finditer(r"\b%s\b" % re.escape(scalar[1]), body))
            if uses and all(_operand_use(body, use.start(), use.end()) for use in uses):
                params[index] = scalar[1]
        if params:
            yield m["name"], m.start("name"), params


def _arguments(code: str, start: int):
    """(arguments, offset after the `)`) of the call whose `(` is at CODE[start - 1], or (None, start)."""
    depth, last, out = 0, start, []
    for token in _DECL_PUNCT.finditer(code, start):
        char = token[0]
        if char in "([{":
            depth += 1
        elif char in ")]}":
            if not depth:
                out.append(code[last:token.start()])
                return (out, token.end()) if char == ")" else (None, start)
            depth -= 1
        elif char == "," and not depth:
            out.append(code[last:token.start()])
            last = token.end()
        elif char == ";" and not depth:
            break
    return None, start


_CALLED = re.compile(r"\b([A-Za-z_]\w*)\s*\(")
_NOT_CALLS = frozenset(("if", "while", "for", "switch", "return", "sizeof"))


def _file_calls(text: str, names, called=None):
    """({name: [arguments or None, ...]}, {names TEXT defines a function for}) for the calls in
    TEXT to NAMES. CALLED is the set of names TEXT has before a `(`, when the caller kept it."""
    calls: dict[str, list] = {}
    defines = set()
    names = names & (set(_CALLED.findall(text)) if called is None else called)
    if names:
        code = _QUOTED.sub(_blank, strip(text))
        for m in re.finditer(r"\b(" + "|".join(sorted(names)) + r")\s*\(", code):
            arguments, end = _arguments(code, m.end())
            if arguments is not None and code[end:end + 200].lstrip().startswith("{"):
                defines.add(m[1])
            elif arguments is None or not all(_DECLARED_ARG.fullmatch(a) for a in arguments):  # not a prototype
                calls.setdefault(m[1], []).append(arguments)
    return calls, defines


def literal_param_definitions(rel: str, text: str) -> list:
    """Local inline definitions eligible for literal-param diagnostics."""
    if "inline" not in text or is_library(rel):
        return []
    return list(_inline_definitions(strip(text)))


def _tree_index(root) -> dict:
    """The per-file facts literal_params works from, for the tree on disk (cached per ROOT)."""
    from pathlib import Path
    if str(root) not in _literal_params_cache:
        texts = {}
        for sub in ("src", "include"):
            for path in sorted(Path(root, sub).rglob("*.[ch]")):
                texts[path.relative_to(root).as_posix()] = path.read_text(errors="replace")
        definitions = {rel: found for rel, text in texts.items() if (found := literal_param_definitions(rel, text))}
        names = {name for found in definitions.values() for name, _, _ in found}
        called = {rel: set(_CALLED.findall(text)) for rel, text in texts.items()}
        _literal_params_cache[str(root)] = {
            "texts": texts, "definitions": definitions, "names": names, "called": called,
            "calls": {rel: _file_calls(text, names, called[rel]) for rel, text in texts.items()}}
    return _literal_params_cache[str(root)]


def literal_params(root=None, overlay=None) -> dict[str, list[Site]]:
    """{path relative to ROOT: [Site(line, "literal-param", note="N call sites, ..."), ...]} for src and
    include (excused is not set here; literal_param_sites does that for one file). OVERLAY is
    {path: text} to use in place of what is on disk (a candidate that is not written yet).

    A call belongs to the definition in its own file when there is one (per-object clones share
    names), otherwise to the headers of that name the file includes."""
    from pathlib import Path
    root = Path(root or Path(__file__).resolve().parent.parent)
    index = _tree_index(root)
    if not overlay and "sites" in index:
        return index["sites"]
    texts, per_file, file_calls = index["texts"], index["definitions"], index["calls"]
    if overlay:
        texts, per_file = {**texts, **overlay}, dict(per_file)
        for rel, text in overlay.items():
            per_file[rel] = literal_param_definitions(rel, text)
        names = {name for found in per_file.values() for name, _, _ in found}
        file_calls = {**file_calls, **{rel: _file_calls(text, names) for rel, text in overlay.items()}}
        new = names - index["names"]
        for rel, text in index["texts"].items() if new else ():  # a new helper: any file may call it
            if rel not in overlay and new & index["called"][rel]:
                more, defines = _file_calls(text, new, index["called"][rel])
                file_calls[rel] = ({**file_calls[rel][0], **more}, file_calls[rel][1] | defines)
    definitions: dict[str, dict[str, list]] = {}  # name -> file -> [(offset, params)]
    for rel, found in per_file.items():
        for name, offset, params in found:
            definitions.setdefault(name, {}).setdefault(rel, []).append((offset, params))
    calls: dict[str, dict[str, list]] = {}  # name -> file -> [arguments or None, ...]
    for rel, (found, _) in file_calls.items():
        for name, arguments in found.items():
            calls.setdefault(name, {})[rel] = arguments

    direct: dict[str, list[str]] = {}
    reached: dict[str, set] = {}

    def reach(rel):
        """REL and every project header it includes, directly or not."""
        if rel not in reached:
            found, queue = {rel}, [rel]
            while queue:
                current = queue.pop()
                if current not in direct:
                    direct[current] = [target for name in _INCLUDE.findall(texts[current]) for target in (
                        "include/" + name, os.path.normpath(os.path.join(os.path.dirname(current), name)))
                        if target in texts]
                for target in direct[current]:
                    if target not in found:
                        found.add(target)
                        queue.append(target)
            reached[rel] = found
        return reached[rel]

    out: dict[str, list[Site]] = {}
    for name, files in definitions.items():
        headers = [rel for rel in files if rel.endswith(".h")]
        received: dict[str, list] = {rel: [] for rel in files}
        for rel, found in calls.get(name, {}).items():
            if rel in files:
                owners = [rel]
            elif name in file_calls[rel][1]:
                continue  # another function of the same name
            else:
                owners = [h for h in headers if h in reach(rel)] or headers
            for owner in owners:
                received[owner] += found
        for rel, sites_ in files.items():
            code = None
            for offset, params in sites_:
                found = received[rel]
                constant = [p for i, p in params.items() if found and all(
                    a is not None and i < len(a) and re.search(r"\w", a[i])
                    and _CONSTANT_ARG.fullmatch(_SCALAR_CAST.sub("", a[i])) for a in found)]
                if constant:
                    code = code if code is not None else strip(texts[rel])
                    out.setdefault(rel, []).append(Site(
                        _line(code, offset), "literal-param",
                        note=f"{len(found)} call site{'s' if len(found) != 1 else ''}, each with a constant"
                             f" for `{'`, `'.join(constant)}`"))
    if not overlay:
        index["sites"] = out
    return out


def literal_param_calls(site: Site) -> int:
    """The number of calls a literal-param site's note counts."""
    return int(re.match(r"(\d+) call site", site.note)[1])


def literal_param_sites(path, text=None, root=None, *, candidate=False) -> list[Site]:
    """The literal-param sites of PATH (relative to the tree), with TEXT's concession-ok comments
    applied. The calls come from the tree on disk; with CANDIDATE, TEXT stands in for PATH's
    own contents there (what land is about to write)."""
    from pathlib import Path
    rel = str(path).replace("\\", "/")
    root = Path(root or Path(__file__).resolve().parent.parent)
    if rel.startswith("..") or os.path.isabs(rel) or not rel.endswith((".c", ".h")):
        return []
    found = literal_params(root, {rel: text} if candidate and text is not None else None).get(rel, [])
    if not found:
        return []
    if text is None:
        text = (root / rel).read_text(errors="replace")
    ok = allows(text)
    return [Site(s.line, s.kind, s.kind in ok.get(s.line, {}), s.note) for s in found]


STAGED = ("literal-local", "const-local", "literal-param")


@lru_cache(maxsize=4096)
def _header_facts(path, mtime, size):
    return _argument_facts(path.read_text(errors="replace"))


def _recovered_operand(owners, body, operand):
    """Recognize reviewed operations by implementation and owning type, independent of name."""
    expr = f"(gEngineFlags|gScenePauseFlags)&{operand}"
    if not owners and body == f"return{expr};":
        return True
    if len(owners) != 1:
        return False
    owner = re.fullmatch(r"(?:const\s+)?struct\s+SceneActorChaseTracking\s*\*\s*(\w+)", owners[0])
    if not owner:
        return False
    field = f"{owner[1]}->flags"
    return body in {f"return{field}&{operand};", f"if({field}&{operand})return1;return0;",
                    f"{field}|={operand};", f"{field}&=~{operand};"}


_FIXED_MASK = re.compile(r"\s*(?:const\s+)?(?:" + _SCALAR_TYPE + r")\s+(?P<name>\w+)"
                         r"\s*(?:;\s*(?P=name)\s*)?=\s*(?P<value>[^;{}]+);")


def _fixed_accessor_masks(code):
    """Bindings in fixed-mask specializations of the reviewed operand operations."""
    found = set()
    if "gScenePauseFlags" not in code and "SceneActorChaseTracking" not in code:
        return found
    for fn in _INLINE_DEF.finditer(code):
        init = _FIXED_MASK.match(code, fn.end())
        if not init or not _is_constant_arg(init["value"]):
            continue
        body = re.sub(r"\s+", "", code[init.end():_scope_end(code, fn.end())])
        owners = [p.strip() for p in fn["params"].split(",") if p.strip() not in ("", "void")]
        if _recovered_operand(owners, body, init["name"]):
            found.add(init.start("name"))
    return found


_FUNCTION_DEFINE = re.compile(r"\s*#\s*define\s+(\w+)\(([^()]*)\)\s*(.*)", re.S)
_MASK_TEMP = re.compile(r"\b(?:const\s+)?(?:" + _SCALAR_TYPE + ")" +
                        r"\s+(\w+)\s*=\s*\(*\s*(\w+)\s*\)*\s*;")


def _staged_macros(code):
    """A function macro only stages an argument if its expansion binds the mask."""
    for m in _MACRO_DEF.finditer(code):
        macro = _FUNCTION_DEFINE.fullmatch(m[0].replace("\\\n", " "))
        if not macro:
            continue
        formals = [p.strip() for p in macro[2].split(",")]
        body = _MEMBER_ACCESS.sub("@", macro[3])
        params = {}
        for tmp in _MASK_TEMP.finditer(body):
            local, actual = tmp.groups()
            if actual not in formals:
                continue
            uses = list(re.finditer(rf"\b{local}\b", body[tmp.end():]))
            if uses and all(_operand_use(body, tmp.end() + u.start(), tmp.end() + u.end()) for u in uses):
                params[formals.index(actual)] = actual
        if params:
            yield macro[1], m.start(), params


def _argument_facts(text):
    code = strip(text)
    ok = allows(text)
    definitions = {}
    candidates = {offset: params for _, offset, params in _inline_definitions(code)}
    for m in _INLINE_DEF.finditer(code):
        params = candidates.get(m.start("name"), {})
        line = _line(code, m.start("name"))
        body = re.sub(r"\s+", "", code[m.end():_scope_end(code, m.end())])
        formals = [p.strip() for p in m["params"].split(",")]
        unresolved = {i: param for i, param in params.items()
                      if not _recovered_operand(formals[:i] + formals[i + 1:], body, param)}
        definitions[m["name"]] = unresolved, "literal-param" in ok.get(line, {})
    for name, pos, params in _staged_macros(code):
        definitions[name] = params, "literal-param" in ok.get(_line(code, pos), {})
    return definitions, _INCLUDE.findall(code)


_BODY_START = re.compile(r"\s*\{")


def literal_argument_sites(path, text, root=None, *, headers=None):
    """Charge each constant at its caller, including mixed dynamic/constant APIs.
    Resolve private definitions before included ones. A candidate only requires
    this unit and its transitive headers, independent of all other callers.
    """
    if not path or is_library(path):
        return []
    root = Path(root or Path(__file__).resolve().parent.parent)
    local, includes = _argument_facts(text)
    definitions = {}
    seen = {root / path}

    # Bulk reports see one source snapshot. Land uses a fresh include lookup
    # so a newly created, changed or shadowing header is visible immediately.
    if headers is None:
        headers = {}

    def visit(parent, names):
        for name in names:
            key = parent, name
            if key not in headers:
                target = parent / name
                if not target.is_file():
                    target = root / "include" / name
                if target.is_file():
                    st = target.stat()
                    headers[key] = target, _header_facts(target, st.st_mtime_ns, st.st_size)
                else:
                    headers[key] = None
            entry = headers[key]
            if entry is None:
                continue
            target, (defs, nested) = entry
            if target in seen:
                continue
            seen.add(target)
            visit(target.parent, nested)
            definitions.update(defs)

    visit((root / path).parent, includes)
    definitions.update(local)
    code = _QUOTED.sub(_blank, strip(text))
    ok = allows(text)
    out = []
    for call in _CALLED.finditer(code):
        name = call[1]
        if name not in definitions:
            continue
        params, excused = definitions[name]
        start = code.rfind("\n", 0, call.start()) + 1
        if re.fullmatch(r"\s*#\s*define\s+", code[start:call.start()]):
            continue
        if not params:
            continue
        args, end = _arguments(code, call.end())
        if args is None or _BODY_START.match(code, end):
            continue
        line = _line(code, call.start())
        for index, param in params.items():
            if index < len(args) and _is_constant_arg(args[index]):
                out.append(Site(line, "literal-param", excused or "literal-param" in ok.get(line, {}),
                                f"{name} argument {param}", offset=call.start(), argument=index))
    return out


def _is_constant_arg(arg):
    arg = _SCALAR_CAST.sub("", arg)
    return bool(re.search(r"\w", arg) and _CONSTANT_ARG.fullmatch(arg))


# --- helper kinds: steering moved behind an inline's call boundary --------------------------
# A pass like literal_argument_sites: facts about every static inline (and statement-expression
# macro) a unit can see, then a check of each call. See HELPER below for the kinds.

# a 0-or-1 predicate: local declarations, then `if (c) return 1; return 0;` (either way round) or
# `return c ? 1 : 0;`
_TRUE, _FALSE = r"(?:1|TRUE)", r"(?:0|FALSE)"
_PREDICATE = re.compile(
    r"\{\s*(?:(?:const\s+)?(?:struct\s+)?\w+\s*\**\s*[A-Za-z_]\w*\s*(?:=[^;{}]+)?;\s*)*"
    r"(?:if\s*\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)\s*\{?\s*return\s+(?:%s|%s)\s*;\s*\}?\s*return\s+(?:%s|%s)\s*;"
    r"|return\s+[^;?]+\?\s*%s\s*:\s*%s\s*;)\s*\}" % (_TRUE, _FALSE, _FALSE, _TRUE, _TRUE, _FALSE))
_PARAM = re.compile(r"\s*(?:const\s+)?(?:(?:struct|union|enum)\s+)?(?:unsigned\s+|signed\s+)?\w+"
                    r"(?:\s+const)?\s*(?P<stars>(?:\*\s*(?:const\s*)?)*)(?P<name>[A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*")
_CONDITION_HEAD = re.compile(r"\b(?:if|while|switch)\s*\(")
_COMPARE = r"(?:==|!=|<=|>=|<|>|&(?!&))"
# the access path of a member with constant subscripts only: `->base.colliderA`, `.slots[2]`
_MEMBER_PATH = r"(?:\s*(?:->|\.)\s*[A-Za-z_]\w*(?:\s*\[\s*(?:" + _LITERAL_DIGITS + r"|[A-Z][A-Z0-9_]*)\s*\])*)+"


def _parameters(params: str) -> list:
    """[(name, pointer depth)] for a parameter list ([] for `void`); None where it can't be read."""
    out = []
    for param in params.split(","):
        if param.strip() in ("", "void", "..."):
            continue
        m = _PARAM.fullmatch(param)
        out.append((m["name"], m["stars"].count("*")) if m else (None, 0))
    return out


def _condition_spans(body: str):
    """(start, end) of each if/while/switch condition and each `?:` test in BODY."""
    for head in _CONDITION_HEAD.finditer(body):
        args, end = _arguments(body, head.end())
        if args is not None:
            yield head.end(), end - 1
    for q in re.finditer(r"\?", body):
        # the test of a conditional expression runs back to the `(`, `=`, `,` or `return` before it
        depth, i = 0, q.start() - 1
        while i >= 0:
            ch = body[i]
            if ch == ")":
                depth += 1
            elif ch == "(":
                if not depth:
                    break
                depth -= 1
            elif not depth and (ch in ",;{}" or body[max(0, i - 5):i + 1] == "return" or ch == "=" and
                                body[i - 1:i] not in ("=", "!", "<", ">") and body[i + 1:i + 2] != "="):
                break
            i -= 1
        yield i + 1, q.start()


def _selector_parameters(body: str, params) -> dict[int, str]:
    """{index: name} of the scalar parameters BODY only tests: every use is in a branch condition
    (if, while, switch, `?:`), alone, negated or compared with a constant. A caller that passes a
    constant there picks the branch at compile time, out of the reader's sight."""
    spans = list(_condition_spans(body))
    out = {}
    for index, (name, depth) in enumerate(params):
        if not name or depth:
            continue
        uses = list(re.finditer(r"(?<![\w.>])%s\b" % re.escape(name), body))
        if not uses:
            continue
        constant = r"(?:%s|[A-Z][A-Z0-9_]*|\(\s*[A-Z][A-Z0-9_]*(?:\s*\|\s*[A-Z][A-Z0-9_]*)*\s*\))" % _LITERAL
        tested = re.compile(r"(?:%s\s*%s\s*|!\s*)?%s(?:\s*%s\s*%s)?" % (
            constant, _COMPARE, re.escape(name), _COMPARE, constant))
        for use in uses:
            span = next(((a, b) for a, b in spans if a <= use.start() < b), None)
            if span is None:
                break
            # the use with its comparison must be a whole operand of the condition
            ok = False
            for m in tested.finditer(body, span[0], span[1]):
                if m.start() <= use.start() < m.end():
                    before = body[span[0]:m.start()].rstrip()
                    after = body[m.end():span[1]].lstrip()
                    ok = (not before or before[-1] in "(!" or before.endswith(("&&", "||"))) and \
                         (not after or after[0] == ")" or after.startswith(("&&", "||")))
                    break
            if not ok:
                break
        else:
            out[index] = name
    return out


_STORE_TARGET = r"(?:\*\s*\(?\s*{p}\s*\)?|\(?\s*(?:\(\s*[^()]*\*\s*\)\s*)?&?\s*\(?\s*{p}" + _MEMBER_PATH + r"\s*\)?" \
                + r"(?:\s*\)\s*->\s*\w+)?)"


def _store_helper(body: str, params) -> bool:
    """True when BODY is only a store of a parameter through a pointer parameter: `*slot = value;`,
    `p->field = value;` through a cast view, or the reversed flag merge `bits |= *field; *field = bits;`.
    The plain member setter `p->field = value;` is not one: a caller usually varies the value."""
    body = re.sub(r"\s+", " ", body.strip().strip("{}")).strip()
    names = [n for n, _ in params if n]
    pointers = [n for n, d in params if n and d]
    for p in pointers:
        for v in names:
            if v == p:
                continue
            value = r"(?:\(\s*[\w\s*]+\)\s*)?%s" % re.escape(v)
            if re.fullmatch(r"\*\s*%s\s*=\s*%s\s*;" % (re.escape(p), value), body):
                return True
            # a member store written through a cast: ((struct T *)&p->x)->y = value
            if re.fullmatch(r"\(\s*\(\s*[^()]*\*\s*\)\s*&\s*%s%s\s*\)\s*->\s*\w+\s*=\s*%s\s*;"
                            % (re.escape(p), _MEMBER_PATH, value), body):
                return True
            if re.fullmatch(r"%s\s*[|&^+]=\s*\*\s*%s\s*;\s*\*\s*%s\s*=\s*%s\s*;"
                            % (re.escape(v), re.escape(p), re.escape(p), re.escape(v)), body):
                return True
    return False


_OWN_MEMBER = (r"\s*[A-Za-z_]\w*(?:\s*\[\s*(?:" + _LITERAL_DIGITS + r"|[A-Z][A-Z0-9_]*)\s*\])*"
               r"(?:\s*\.\s*[A-Za-z_]\w*(?:\s*\[\s*(?:" + _LITERAL_DIGITS + r"|[A-Z][A-Z0-9_]*)\s*\])*)*")


def _field_address(body: str, params) -> bool:
    """True when the helper hands back the address of a member of a pointer parameter: it returns
    `&p->member` (directly or through a local set to it) or stores it through a `T **` parameter.
    The caller then reads or writes the member through the pointer instead of naming it. A
    subscript that varies (`&p->items[i]`) is ordinary indexing, not counted."""
    pointers = [n for n, d in params if n and d]
    outs = [n for n, d in params if n and d >= 2]
    for p in pointers:
        # a member of the argument's own object: past the first `->`, only `.` and constant
        # subscripts (`&e->target.actor->position` is a member of another object)
        address = r"&\s*\(?\s*%s\s*->%s\s*\)?(?!\s*(?:->|\.|\[))" % (re.escape(p), _OWN_MEMBER)
        if re.search(r"\breturn\s+%s\s*;" % address, body):
            return True
        for local in re.finditer(r"\*\s*([A-Za-z_]\w*)\s*=\s*%s\s*;" % address, body):
            if re.search(r"\breturn\s+%s\s*;" % re.escape(local[1]), body):
                return True
        for out in outs:
            if re.search(r"\*\s*%s\s*=\s*%s\s*;" % (re.escape(out), address), body):
                return True
    return False


# a statement-expression macro that stores through a temporary pointer to its target:
# `({ __typeof__(&x) t = &x; *t = (value); })` (GameState_Store)
_STORE_MACRO = re.compile(r"\(\s*\{\s*[^;{}]*?\b(?P<tmp>[A-Za-z_]\w*)\s*=\s*&[^;{}]+;\s*\*\s*(?P=tmp)\s*=[^;{}]+;\s*\}\s*\)")


def _helper_facts(text: str) -> dict:
    """{name: (facts, excused kinds)} for the static inlines and store macros TEXT defines.
    FACTS is {"selector": {index: name}, "store": bool, "address": bool, "predicate": bool,
    "literal": {index} (arguments literal-param already charges)}."""
    code = _QUOTED.sub(_blank, strip(text))
    ok = allows(text)
    literal = {offset: params for _, offset, params in _inline_definitions(code)}
    out = {}
    for m in _INLINE_DEF.finditer(code):
        body = code[m.end() - 1:_scope_end(code, m.end()) + 1]
        params = _parameters(m["params"])
        line = _line(code, m.start("name"))
        excused = {k for k in HELPER if k in ok.get(line, {})}
        out[m["name"]] = ({"selector": _selector_parameters(body, params), "store": _store_helper(body, params),
                           "address": _field_address(body, params), "predicate": bool(_PREDICATE.fullmatch(body.strip())),
                           "literal": set(literal.get(m.start("name"), {})), "line": line}, excused)
    for macro in _MACRO_DEF.finditer(code):
        define = _FUNCTION_DEFINE.fullmatch(macro[0].replace("\\\n", " "))
        if define and _STORE_MACRO.search(define[3]):
            line = _line(code, macro.start())
            out[define[1]] = ({"selector": {}, "store": True, "address": False, "predicate": False,
                               "literal": set(), "line": line, "macro": True},
                              {k for k in HELPER if k in ok.get(line, {})})
    return out


@lru_cache(maxsize=4096)
def _header_helper_facts(path, mtime, size):
    text = path.read_text(errors="replace")
    return _helper_facts(text), _INCLUDE.findall(strip(text))


_selector_cache: dict[str, set] = {}  # root -> {(name, index)} that some call passes a runtime value


def _selector_runtime(root) -> set:
    """{(name, index)} for each selector parameter (see _selector_parameters) of a header inline
    that at least one call in the tree passes a runtime value: the helper then makes a real
    decision, and a constant at another call reads like any other argument. Calls in a file that
    defines its own inline of that name are that file's business."""
    key = str(root)
    if key not in _selector_cache:
        index = _tree_index(root)
        texts = index["texts"]
        facts = {rel: _helper_facts(text) for rel, text in texts.items()
                 if "inline" in text and not is_library(rel)}
        selectors = {name for found in facts.values() for name, (f, _) in found.items() if f["selector"]}
        runtime = set()
        for rel, text in texts.items():
            names = selectors & index["called"][rel]
            if not names or is_library(rel):
                continue
            own = set(facts.get(rel, {}))
            code = _QUOTED.sub(_blank, strip(text))
            for m in re.finditer(r"\b(" + "|".join(sorted(names - own)) + r")\s*\(", code) if names - own else ():
                args, end = _arguments(code, m.end())
                if args is None or _BODY_START.match(code, end):
                    continue
                for rel2, found in facts.items():
                    if m[1] in found and rel2.endswith(".h"):
                        for i in found[m[1]][0]["selector"]:
                            if i < len(args) and not _is_constant_arg(args[i]):
                                runtime.add((m[1], i))
        _selector_cache[key] = runtime
    return _selector_cache[key]


# --- macro-steering: what a statement macro's body steers, charged at each use --------------
_STATEMENT_BODY = re.compile(r"\s*do\s*\{(?P<inner>.*)\}\s*while\s*\(\s*0\s*\)\s*;?\s*|\s*\{(?P<block>.*)\}\s*", re.S)
# kinds a macro body can hold (the tree-wide and compiler kinds are reported on their own)
_MACRO_KINDS = tuple(k for k in SCORED + WARN if k not in COMPILER + TREE + HELPER + MACRO)


def _normal_name(name: str) -> str:
    return name.replace("_", "").lower()


def _macro_findings(body, path):
    """What macro BODY (line breaks kept) steers, as a note, or '' when nothing."""
    m = _STATEMENT_BODY.fullmatch(body)
    if not m:
        return ""
    inner = m["inner"] if m["inner"] is not None else m["block"]
    # the body as a function: the outer do-while is the statement-macro idiom, not counted
    found = [x for x in sites("void macro_body(void)\n{\n" + inner + "\n}\n", path, kinds=_MACRO_KINDS)
             if not x.excused]
    return ", ".join(dict.fromkeys(x.kind for x in found))


@lru_cache(maxsize=4)
def _macro_index(root: str) -> dict:
    """{name: note} for every game macro (src/, include/; not library or upstream code) whose
    body steers. A statement macro that is the twin of a static inline of the same name
    (RATATOSK_SET_FACING, Ratatosk_SetFacing) is noted as such."""
    base = Path(root)
    texts = {}
    for p in [*(base / "include").rglob("*.h"), *(base / "src").rglob("*.[ch]")]:
        rel = p.relative_to(base)
        if is_library(rel) or is_upstream(rel):
            continue
        texts[rel] = p.read_text(errors="replace")
    return _macro_notes(texts)


def _macro_notes(texts: dict) -> dict:
    inlines = set()
    for text in texts.values():
        if "inline" in text:
            inlines |= {_normal_name(m["name"]) for m in _INLINE_DEF.finditer(strip(text))}
    out = {}
    for rel, text in texts.items():
        if "define" not in text:
            continue
        code = strip(text)
        for d in _MACRO_DEF.finditer(code):
            raw = text[d.start():d.end()]
            # keep the comments (for concession-ok) and the line breaks
            define = re.match(r"\s*#\s*define\s+(\w+)\(([^()]*)\)(.*)", re.sub(r"\\\n", "\n", raw), re.S)
            if not define:
                continue
            name, body = define[1], define[3]
            note = _macro_findings(body, rel)
            statement = _STATEMENT_BODY.fullmatch(strip(body)) is not None
            if statement and _normal_name(name) in inlines and "concession-ok(macro-steering)" not in raw:
                note = ", ".join(filter(None, [note, "twin of a static inline of the same name"]))
            if note:
                out[name] = f"{name} at {rel}:{_line(code, d.start())}: {note}"
    return out


def macro_sites(path, text, root=None, *, index=None) -> list[Site]:
    """macro-steering at each use, in TEXT, of a macro _macro_index lists (not in #define lines)."""
    if is_library(path) or is_upstream(path):
        return []
    if index is None:
        index = _macro_index(str(root or Path(__file__).resolve().parent.parent))
    if not index:
        return []
    code = _MACRO_DEF.sub(_blank, strip(text))
    candidates = [n for n in index if n in code]
    if not candidates:
        return []
    ok = allows(text)
    out = []
    for m in re.finditer(r"\b(" + "|".join(map(re.escape, sorted(candidates))) + r")\s*\(", code):
        line = _line(code, m.start())
        out.append(Site(line, "macro-steering", "macro-steering" in ok.get(line, {}),
                        note=index[m[1]], offset=m.start()))
    return out


def helper_sites(path, text, root=None, *, headers=None) -> list[Site]:
    """The helper kinds at each call in PATH (TEXT is its contents), resolving helpers in the unit
    first, then in the project headers it includes (directly or not):

    * `selector-param`: a constant argument for a parameter the inline only tests (`if (style ==
      GRAB)`, `phase == PROBE ? 0x40 : 2`), when every call passes a constant there: each call
      picks one path at compile time, out of the reader's sight.
    * `store-helper`: a call to a helper that only stores its argument through a pointer
      (`*slot = value`, a cast member view, `bits |= *field; *field = bits`) or a statement-expression
      macro that stores through a temporary pointer (`GameState_Store`).
    * `field-address`: a call to a helper that returns, or writes through an out-pointer, the address
      of a member of its argument (`return &actor->base.colliderA;`).
    * `single-use-predicate`: the only call of a unit's own static inline that just turns a
      condition into 0 or 1 (`if (mask & flags) return 1; return 0;`, after optional locals).
      Single-use inlines in general are not reported: about half of a sample were readable named
      steps (notes/lint-gaps_2026-12-13.md).

    A `concession-ok(kind)` at the definition excuses every call, as for literal-param."""
    if not path or is_library(path):
        return []
    root = Path(root or Path(__file__).resolve().parent.parent)
    local = _helper_facts(text)
    definitions = {}
    seen = {root / path}
    headers = {} if headers is None else headers

    def visit(parent, names):
        for name in names:
            key = parent, name
            if key not in headers:
                target = parent / name
                if not target.is_file():
                    target = root / "include" / name
                if target.is_file():
                    st = target.stat()
                    headers[key] = target, _header_helper_facts(target, st.st_mtime_ns, st.st_size)
                else:
                    headers[key] = None
            entry = headers[key]
            if entry is None or entry[0] in seen:
                continue
            seen.add(entry[0])
            visit(entry[0].parent, entry[1][1])
            definitions.update(entry[1][0])

    visit((root / path).parent, _INCLUDE.findall(strip(text)))
    definitions.update(local)
    code = _QUOTED.sub(_blank, strip(text))
    ok = allows(text)
    out, calls = [], {}
    for call in _CALLED.finditer(code):
        name = call[1]
        if name not in definitions:
            continue
        start = code.rfind("\n", 0, call.start()) + 1
        if re.match(r"\s*#\s*define\s+", code[start:call.start()]):
            continue
        args, end = _arguments(code, call.end())
        if args is None or _BODY_START.match(code, end):
            continue  # a definition
        calls.setdefault(name, []).append((call, args))
    for name, found in calls.items():
        facts, excused = definitions[name]
        single = name in local and facts["predicate"] and len(found) == 1
        for call, args in found:
            line = _line(code, call.start())
            kinds = []
            for index, param in facts["selector"].items():
                if name not in local and (name, index) in _selector_runtime(root):
                    continue  # a real decision: other calls pass a runtime value
                if name in local and not all(i < len(a) and _is_constant_arg(a[i])
                                             for i in (index,) for _, a in found):
                    continue
                if index < len(args) and index not in facts["literal"] and _is_constant_arg(args[index]):
                    kinds.append(("selector-param", f"{name} argument {param}"))
            if facts["store"]:
                kinds.append(("store-helper", f"{name} only stores its argument"))
            if facts["address"]:
                kinds.append(("field-address", f"{name} hands back a member address"))
            if single and not kinds:
                kinds.append(("single-use-predicate", f"{name} has no other call"))
            for kind, note in kinds:
                out.append(Site(line, kind, kind in excused or kind in ok.get(line, {}), note,
                                offset=call.start()))
    return out


def _annotation_sites(rel, text, params):
    if params is not None and "literal-param" in text and "concession-ok" in text:
        # A definition-level justification describes the helper contract even
        # when a different caller starts passing a runtime mask.
        code = strip(text)
        return params + [Site(_line(code, offset), "literal-param", True)
                         for _, offset, _ in (*_inline_definitions(code), *_staged_macros(code))]
    return params


def helper_definition_sites(text: str) -> list[Site]:
    """Excused markers at the definition line of each helper TEXT defines, one per helper kind it
    has, so `lint` accepts a definition-level concession-ok for a kind counted at the calls."""
    out = []
    for facts, _ in _helper_facts(text).values():
        for kind, present in (("selector-param", facts["selector"]), ("store-helper", facts["store"]),
                              ("field-address", facts["address"]), ("single-use-predicate", facts["predicate"])):
            if present:
                out.append(Site(facts["line"], kind, True))
    return out


def warnings(found) -> list[Site]:
    """The unexcused warning sites."""
    return [s for s in found if s.kind in WARN and not s.excused]


def counted(found) -> list[Site]:
    """The sites that lower a score: scored kinds, not excused."""
    return [s for s in found if s.kind in SCORED and not s.excused]


def body_lines(body: str) -> int:
    """Lines of code in a function body or macro: non-blank once comments are gone."""
    return sum(1 for ln in strip(body).splitlines() if ln.strip() and ln.strip() not in ("{", "}"))


def score(body: str, lines_with_concessions: int) -> float:
    """A matched function's progress percent: the share of its code lines without a concession.
    Below 100 whenever there is one."""
    if not lines_with_concessions:
        return 100.0
    n = max(body_lines(body), lines_with_concessions)
    return min(round(100 * (1 - lines_with_concessions / n), 1), 99.9)


def lint(text: str, path=None, *, single_use=frozenset(), compiler=None, tree=None) -> list[str]:
    """Problems with TEXT's concession-ok comments: unknown kinds, kinds no comment can excuse,
    a missing reason, or a comment with nothing to excuse. COMPILER and TREE are the file's
    compiler_sites and literal_param_sites; without them a comment for one of those kinds is
    not checked for something to excuse."""
    if not _ALLOW.search(text):
        return []
    problems = []
    used: dict[int, set[str]] = {}
    for s in sites(text, path, single_use=single_use, kinds=EXCUSABLE + WARN):
        used.setdefault(s.line, set()).add(s.kind)
    c = cflags(text, path)
    if c:
        used.setdefault(c.line, set()).add("cflags")
    code = strip(text)
    for m in _ALIAS.finditer(code):
        used.setdefault(_line(code, m.start()), set()).add("alias")
    for s in [*(compiler or ()), *(tree or ())]:
        used.setdefault(s.line, set()).add(s.kind)
    for m in _ALLOW.finditer(text):
        line = _line(text, m.start())
        where = f"{path or '<text>'}:{line}"
        kinds = [k.strip() for k in m.group(1).split(",") if k.strip()]
        if not kinds:
            problems.append(f"{where}: concession-ok() names no kind")
        for k in kinds:
            if k in HARD:
                problems.append(f"{where}: {k} is never the original's C, so no comment excuses it")
            elif k not in EXCUSABLE + WARN:
                problems.append(f"{where}: unknown concession kind {k!r} (one of {', '.join(EXCUSABLE + WARN)})")
            elif k in COMPILER and compiler is None or k in TREE + HELPER + MACRO and tree is None:
                pass  # only a compile, or a pass over the tree, can say whether there is one here
            elif k not in used.get(line, set()) | used.get(line + 1, set()):
                problems.append(f"{where}: concession-ok({k}) has no {k} on this line or the next to excuse")
        if len(m.group(2)) < 10:
            problems.append(f"{where}: concession-ok needs a reason: why the original plausibly had this")
        elif any(k in WARN for k in kinds) and ADMISSION.search(m.group(2)):
            problems.append(f"{where}: the reason is an admission ({ADMISSION.search(m.group(2)).group(0)!r}), not a "
                            "justification: say why the original authors wrote it this way, or remove the form")
    return problems


def main(argv=None) -> int:
    """Lint PATHs (default: src and include): `file:line: error|warning [kind] text`, then totals."""
    import argparse
    import sys
    from pathlib import Path
    root = Path(__file__).resolve().parent.parent
    sys.path.insert(0, str(root / "tools"))
    ap = argparse.ArgumentParser(description=main.__doc__)
    ap.add_argument("paths", nargs="*")
    ap.add_argument("--errors-only", action="store_true")
    ap.add_argument("--kind", action="append", help="only these kinds")
    ap.add_argument("--summary", action="store_true", help="totals per kind only")
    ap.add_argument("-j", "--jobs", type=int, default=2, help="parallel compiler checks (default 2)")
    ap.add_argument("--no-compiler", action="store_true", help="skip dead-code and proved-zero (no compiles)")
    args = ap.parse_args(argv)
    if args.jobs < 1:
        ap.error("jobs must be positive")
    from statement_macros import single_use_names
    once = None if args.kind and "single-use-macro" not in args.kind else single_use_names(root)
    files = []
    for p in args.paths or [root / "src", root / "include"]:
        p = Path(p)
        files += sorted([*p.rglob("*.c"), *p.rglob("*.h")]) if p.is_dir() else [p]
    paths = {}
    for path in files:
        absolute = path.resolve()
        paths[path] = absolute.relative_to(root) if absolute.is_relative_to(root) else absolute
    events = {}
    import deadcode
    use_compiler = not args.no_compiler
    if use_compiler and not deadcode.available():
        sys.exit("dead-code and proved-zero need scope's compiler: sh tools/scope/build_agbcc.sh (or pass --no-compiler)")
    if use_compiler:  # compile in parallel up front; the loop below reads the cache
        from concurrent.futures import ThreadPoolExecutor
        units = [str(rel) for f, rel in paths.items()
                 if f.suffix == ".c" and not rel.is_absolute() and not is_library(rel)]
        with ThreadPoolExecutor(args.jobs) as pool:
            events = dict(zip(units, pool.map(deadcode.unit, units)))
    use_tree = not args.errors_only and (not args.kind or any(k in TREE + HELPER for k in args.kind))
    headers, helper_headers = {}, {}
    totals: dict[str, int] = {}
    for f in files:
        text = f.read_text(errors="replace")
        rel = paths[f]
        if once is None and "single-use-macro" in text and "concession-ok" in text:
            once = single_use_names(root)
        lines = text.splitlines()
        found = sites(text, rel, single_use=once or frozenset())
        flags = cflags(text, rel)
        compiled = compiler_sites(rel, text, events=events.get(str(rel), ())) if use_compiler else None
        params = literal_argument_sites(rel, text, root, headers=headers) if use_tree else None
        helpers = helper_sites(rel, text, root, headers=helper_headers) if use_tree else None
        if use_tree:
            helpers = helpers + macro_sites(rel, text, root)
        for s in sorted(found + (compiled or []) + (params or []) + (helpers or []), key=lambda s: (s.line, s.kind)) \
                + ([flags] if flags else []):
            if s.excused or s.kind in TRACKED or (args.kind and s.kind not in args.kind):
                continue
            level = "warning" if s.kind in WARN else "error"
            if level == "warning" and args.errors_only:
                continue
            totals[s.kind] = totals.get(s.kind, 0) + s.weight
            if not args.summary:
                print(f"{rel}:{s.line}: {level} [{s.kind}] "
                      f"{lines[s.line - 1].strip()[:100] if 0 < s.line <= len(lines) else ''}"
                      + (f"  ({s.note})" if s.note else "")
                      + (f"  ({s.weight} uses)" if s.weight > 1 else ""))
        for problem in lint(text, rel, single_use=once or frozenset(), compiler=compiled if f.suffix == ".c" else None, tree=_annotation_sites(rel, text, params) + (helpers or []) + helper_definition_sites(text) if use_tree else None):
            totals["bad-ignore"] = totals.get("bad-ignore", 0) + 1
            if not args.summary:
                print(f"{problem.split(': ', 1)[0]}: error [bad-ignore] {problem.split(': ', 1)[1]}")
    errors = sum(n for k, n in totals.items() if k not in WARN)
    warns = sum(n for k, n in totals.items() if k in WARN)
    for k in [*SCORED, "bad-ignore", *WARN]:
        if k in totals:
            print(f"{'warning' if k in WARN else 'error':8} {k:18} {totals[k]:6,}", file=sys.stderr)
    if not args.errors_only and not args.kind:
        print(f"steering debt: {sum(totals.get(k, 0) for k in STAGED):,} constant uses", file=sys.stderr)
    print(f"{errors:,} errors, {warns:,} warnings in {len(files):,} files", file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())

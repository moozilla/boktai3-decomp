"""Find one natural argument narrowing when PRE needs a few more insns.

An inline call with an int local read from a byte table can introduce a
mask at expansion even though combine later removes it. This is a source
hypothesis. Only the subsequent stock compile measures its cost and effect.
"""
from dataclasses import dataclass
import re

from pycparser import c_ast as c, c_parser


@dataclass(frozen=True)
class Candidate:
    helper: str
    formal: str
    before: str
    after: str
    table: str
    calls: int
    source: str


def nodes(root, cls):
    if isinstance(root, cls):
        yield root
    for _, child in root.children():
        yield from nodes(child, cls)


def scalar(typ):
    if isinstance(typ, c.TypeDecl) and not typ.quals and isinstance(typ.type, c.IdentifierType):
        return " ".join(typ.type.names)


def plain_id(node, name):
    return isinstance(node, c.ID) and node.name == name


def arithmetic_only(helper, name):
    """Only read as a direct binary arithmetic operand (integer promotions)."""
    uses = [x for x in nodes(helper.body, c.ID) if x.name == name]
    return bool(uses) and all(any(x in (op.left, op.right) for op in nodes(helper.body, c.BinaryOp))
                              for x in uses)


def previous_load(previous, stmt, call, index, decls):
    """A direct read followed immediately by a call with simple arguments."""
    if not call.args or not all(isinstance(a, c.ID) for a in call.args.exprs) or index >= len(call.args.exprs):
        return
    actual = call.args.exprs[index].name
    if decls.get(actual) not in ("s32", "int"):
        return
    if isinstance(previous, c.Assignment) and previous.op == "=" and plain_id(previous.lvalue, actual):
        value = previous.rvalue
    elif isinstance(previous, c.Decl) and previous.name == actual:
        value = previous.init
    else:
        return
    if not isinstance(value, c.ArrayRef) or not isinstance(value.name, c.ID):
        return
    # No conditional operator, intervening side effect, or compound expression.
    if stmt != call:
        if not (isinstance(stmt, c.If) and isinstance(stmt.cond, c.BinaryOp)
                and stmt.cond.left == call and isinstance(stmt.cond.right, c.Constant)):
            return
    return value.name.name


def candidates(pre, func, lo, hi):
    """All direct uses must agree. Skip GNU C we cannot parse or identify."""
    if hi < 1:
        return []
    clean = re.sub(r'^asm\("\.include .*?\);$', '', pre, flags=re.M)
    try:
        tree = c_parser.CParser().parse(clean)
    except c_parser.ParseError:
        return []
    functions = {d.decl.name: d for d in tree.ext if isinstance(d, c.FuncDef)}
    if func not in functions:
        return []
    caller = functions[func]
    arrays = {d.name: scalar(d.type.type) for d in tree.ext
              if isinstance(d, c.Decl) and isinstance(d.type, c.ArrayDecl)}
    decls = {}
    for d in nodes(caller, c.Decl):
        if d.name in arrays:
            del arrays[d.name]  # shadowing
        decls[d.name] = scalar(d.type) if d.name not in decls else None
    sites = {}
    for block in nodes(caller.body, c.Compound):
        stmts = block.block_items or []
        for previous, stmt in zip(stmts, stmts[1:]):
            top = stmt.cond if isinstance(stmt, c.If) else stmt
            for call in nodes(top, c.FuncCall):
                if isinstance(call.name, c.ID):
                    sites.setdefault(call.name.name, []).append((previous, stmt, call))
    out = []
    for name, calls in sites.items():
        helper = functions.get(name)
        if not helper or helper.decl.storage != ["static"] or "inline" not in helper.decl.funcspec:
            continue
        if not lo <= len(calls) <= hi or sum(i.name == name for i in nodes(tree, c.ID)) != len(calls):
            continue
        if not helper.decl.type.args or sum(d.name == name for d in nodes(tree, c.Decl)) != 1:
            continue
        for i, arg in enumerate(helper.decl.type.args.params):
            if not isinstance(arg, c.Decl) or scalar(arg.type) not in ("s32", "int"):
                continue
            if not arithmetic_only(helper, arg.name):
                continue
            sources = {previous_load(*site, i, decls) for site in calls}
            if len(sources) != 1:
                continue
            table = sources.pop()
            after = arrays.get(table)
            if after not in ("u8", "u16"):
                continue
            before, at = scalar(arg.type), arg.type.type.coord
            lines = pre.splitlines(keepends=True)
            line, start = lines[at.line - 1], at.column - 1
            if line[start:start + len(before)] != before:
                continue
            lines[at.line - 1] = line[:start] + after + line[start + len(before):]
            out.append(Candidate(name, arg.name, before, after, table, len(calls), "".join(lines)))
    return out

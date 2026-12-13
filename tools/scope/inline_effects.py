"""Summarize very small inline setters for the PRE slot diagnostic.

This deliberately narrow language accepts one object and an ordered set
of field writes from small integer arguments and literals. It excludes
reads, arithmetic, casts, control flow, indirect calls and aliasing between
objects. A wrapper can delegate to another setter that meets the same rules.
"""
from collections import defaultdict
from dataclasses import dataclass
from functools import lru_cache
import re


_NAME = r"[A-Za-z_]\w*"
_NAMED = rf"(?:struct\s+{_NAME}|void)"
_NUMBER = r"(?:0[xX][\da-fA-F]+|0|[1-9]\d*)"
_DEFINITION = re.compile(rf"\bstatic\s+(?:inline|__inline__)\s+void\s+({_NAME})"
                         r"\s*\(([^(){};]*)\)\s*\{([^{}]*)\}")
_POINTER = re.compile(rf"({_NAMED})\s*\*\s*({_NAME})")
_SCALAR = re.compile(rf"(?:[us](?:8|16|32)|int|unsigned)\s+({_NAME})")
_WRITE = re.compile(rf"({_NAME})->({_NAME}(?:\.{_NAME})*)\s*=\s*({_NAME}|{_NUMBER})")
_CALL = re.compile(rf"({_NAME})\s*\(([^();]*)\)")


@dataclass(frozen=True)
class Setter:
    name: str
    receiver: str
    pointer: str
    arity: int
    # Right-hand sides are either the argument index or a literal spelling.
    writes: tuple

    def instantiate(self, args):
        if self.arity == len(args):
            return [(field, args[x] if isinstance(x, int) else x) for field, x in self.writes]

    def arguments_for(self, receiver, stores):
        """Invert this setter at a known sequence of stores on the same object."""
        if self.receiver != receiver or len(self.writes) != len(stores):
            return
        args = [None] * self.arity
        for (field, value), (other, actual) in zip(self.writes, stores):
            if field != other:
                return
            if isinstance(value, int):
                if args[value] not in (None, actual):
                    return
                args[value] = actual
            elif int(value, 0) != int(actual, 0):
                return
        if None not in args:
            return args


def small(text):
    # Safe across the signed and unsigned narrow formal types.
    return bool(_LITERAL.fullmatch(text)) and int(text, 0) <= 127


_LITERAL = re.compile(_NUMBER)


def setter(name, formals, body, known):
    args = [arg.strip() for arg in formals.split(",")]
    ptr = _POINTER.fullmatch(args[0])
    if not ptr or not body.strip().endswith(";"):
        return
    pointer = receiver = " ".join(ptr[1].split())
    aliases = {ptr[2]}
    inputs = {}
    for i, arg in enumerate(args[1:]):
        item = _SCALAR.fullmatch(arg)
        if not item or item[1] in aliases or item[1] in inputs:
            return
        inputs[item[1]] = i

    def scalar(x):
        return x if small(x) else inputs.get(x)

    stores = []
    for sentence in body.strip()[:-1].split(";"):
        stmt = " ".join(sentence.split())
        if decl := re.fullmatch(_POINTER.pattern + rf"\s*=\s*({_NAME})", stmt):
            typ, new, rhs = decl.groups()
            if (new in aliases or new in inputs or rhs not in aliases or typ == "void"
                    or receiver not in ("void", typ)):
                return
            receiver = typ
            aliases.add(new)
        elif write := _WRITE.fullmatch(stmt):
            dest, field, rhs = write.groups()
            if dest not in aliases or scalar(rhs) is None:
                return
            stores.append((field, scalar(rhs)))
        elif call := _CALL.fullmatch(stmt):
            child = known.get(call[1])
            passed = [arg.strip() for arg in call[2].split(",")]
            if not child or passed[0] not in aliases or receiver not in ("void", child.receiver):
                return
            receiver = child.receiver
            values = [scalar(arg) for arg in passed[1:]]
            if None in values or not (part := child.instantiate(values)):
                return
            stores.extend(part)
        else:
            return
    if stores and receiver != "void" and len({field for field, _ in stores}) == len(stores):
        return Setter(name, receiver, pointer, len(inputs), tuple(stores))


def setters(pre):
    """Only earlier definitions may be referenced by a setter wrapper."""
    known = {}
    for match in _DEFINITION.finditer(pre):
        if item := setter(*match.groups(), known):
            known[item.name] = item
    return known


def trace(stderr, func, src):
    """Saved pseudo ceilings and active, same-file inline call sites.

    Parsing a header also expands its wrapper bodies. Discard calls whose
    containing function was never itself copied into the requested function.
    """
    maxima, parents, sites = {}, defaultdict(list), defaultdict(list)
    for line in stderr.splitlines():
        if line.startswith("inverse saved "):
            _, _, name, _, limit, _, _ = line.split(maxsplit=6)
            maxima[name] = int(limit)
        elif line.startswith("inverse inline "):
            _, _, caller, name, _, _, ln, path = line.split(maxsplit=7)
            parents[name].append(caller)
            if path == src:
                sites[caller, name].append(int(ln))
    @lru_cache(None)
    def copies(caller):
        # Successful inlining is acyclic. A call in a wrapper that itself
        # appears three times can shift all later PRE bases by 3 * delta.
        if caller == func:
            return 1
        return sum(copies(parent) for parent in parents[caller])

    return maxima, {key: (copies(key[0]), lines)
                    for key, lines in sites.items() if copies(key[0])}


def typed_receiver(pre, caller, receiver, arg):
    """Do not introduce an unchecked conversion from a void-pointer API.
    Require an explicit, matching parameter of the calling function."""
    headers = re.findall(r"\b" + re.escape(caller) + r"\s*\(([^(){};]*)\)\s*\{", pre)
    if len(headers) != 1:
        return False
    return any(" ".join(m[1].split()) == receiver and m[2] == arg
               for part in headers[0].split(",") if (m := _POINTER.fullmatch(part.strip())))


def calls(source, name, lines, known):
    """All listed calls must be standalone and have simple, literal operands."""
    func = known.get(name)
    if not func or len(set(lines)) != len(lines):
        return
    out = []
    for n in lines:
        if not 1 <= n <= len(source):
            return
        statement = source[n - 1].strip()
        if not statement.endswith(";") or not (call := _CALL.fullmatch(statement[:-1])) or call[1] != name:
            return
        args = [arg.strip() for arg in call[2].split(",")]
        if not re.fullmatch(_NAME, args[0]) or not all(map(small, args[1:])):
            return
        if not (stores := func.instantiate(args[1:])):
            return
        out.append((n, statement, args[0], stores))
    return out


def candidates(pre, source, maxima, sites):
    """Yield one consistent replacement for the setter family within a caller."""
    known = setters(pre)
    for (caller, name), (copies, lines) in sites.items():
        if name not in maxima or not (uses := calls(source, name, lines, known)):
            continue
        original = known[name]
        for other, limit in maxima.items():
            if other not in known or limit >= maxima[name]:
                continue
            edits = []
            for line, stmt, arg, stores in uses:
                if (original.pointer == "void" and known[other].pointer != "void"
                        and not typed_receiver(pre, caller, original.receiver, arg)):
                    break
                rest = known[other].arguments_for(original.receiver, stores)
                if rest is None:
                    break
                text = f"{other}({', '.join([arg] + rest)});"
                edits.append((line, stmt, text))
            else:
                yield dict(caller=caller, old=name, new=other, before=maxima[name],
                           after=limit, edits=edits, copies=copies, delta=copies * (limit - maxima[name]))

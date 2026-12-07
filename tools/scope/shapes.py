"""A small, fixed catalog of semantics-preserving source rewrites around one C statement.

scope.py FILE.c FUNC shapes LINE [TARGET] writes each rewrite of the statement at LINE (and of the
loop or declaration it belongs to) as a variant file, compiles it, says whether it flips TARGET (a
compiler decision) and ranks the variants by how close the whole function gets to the ROM.

Every rewrite keeps the C's meaning and is something a person writes: no pins, barriers, empty
loops, volatile or one-pass loops. The catalog:

  swap        a OP b -> b OP a for a commutative OP (+ * & | ^) at the top of the right-hand side
  split       x = a OP b;  ->  x = a; x OP= b;        (x not in b)
  join        x = a; x OP= b;  ->  x = a OP b;         (the reverse, on two adjacent statements)
  compound    x OP= e;  <->  x = x OP e;
  temp        x = a OP b;  ->  { T t = a; x = t OP b; }   (the left operand in its own local)
  inline      t = e; use(t);  ->  use(e)              (t read once, in the next statement, then dead)
  separate    x = e; ...uses...  ->  T x2 = e; ...uses of x2...   (until x's next plain assignment)
  inner/outer move the assigned variable's declaration to the innermost block holding all its uses,
              or to the function's top block
  for/while/do  the enclosing loop as a while, a for, or a do-while guarded by its test (the guard is
              dropped when the first test is known true: `i = 0` ... `i < 16`)
  up/down     swap the statement with its neighbor when neither reads or writes what the other writes
              and they do not both touch memory or call
  type        the assigned local's type among u8/s8/u16/s16/u32/s32: valid only when every value it
              holds fits (the tool cannot prove it; the report marks these "check the range")
  branches    the statement after an if/else into the end of each arm that falls through to it; jump2
              cross-jumps the copies back into one tail, but flow counted every copy's references, so
              the registers it reads gain allocation priority (fact 65). branches= : with the tail
              `LHS = v;` and every such arm ending `v = E;`, each arm assigns `LHS = E;` instead
  else/else!  `if (c) A; T;` -> `if (c) { A; T } else { T }` (else!: `if (!c) { T } else { A; T }`):
              the same extra references for an if that had no else
  postinc     `... a[i] ...; i++;` -> `... a[i++] ...;` (statements between that do not mention i stay),
              and the reverse; moves where gcse's PRE finds `i + 1` (NavMesh_FindRoute)

Pure text functions over a unit's source; each rewrite returns (name, new_text, caveat) or nothing.
"""
import re

COMMUTATIVE = ("+", "*", "&", "|", "^")
TYPES = ("u8", "s8", "u16", "s16", "u32", "s32")
_IDENT = re.compile(r"\b[A-Za-z_]\w*\b")
_KEYWORDS = {"if", "else", "for", "while", "do", "switch", "case", "default", "return", "break", "continue",
             "goto", "sizeof", "struct", "union", "enum", "const", "volatile", "static", "inline", "void",
             "unsigned", "signed", "int", "char", "short", "long", "register"} | set(TYPES)
_DECL = re.compile(r"^\s*(?:(?:const|register|static)\s+)*(?:struct\s+\w+|union\s+\w+|unsigned\s+\w+|\w+)"
                   r"(?:\s*\*+\s*|\s+)\w+\s*(?:\[[^\]]*\])?\s*(?:=[^;]*)?;\s*$")


# ---------------------------------------------------------------- source helpers

def strip_comments(text):
    """TEXT with comments and string contents blanked (same length, newlines kept)."""
    return re.sub(r"""/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'""",
                  lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)


def line_starts(text):
    out, i = [0], 0
    while True:
        i = text.find("\n", i)
        if i < 0:
            return out
        i += 1
        out.append(i)


def statement_at(text, line):
    """(start, end) offsets of the statement that starts on 1-based LINE (up to its ';' at paren depth 0),
    or None when LINE holds no simple statement (a brace, a control header, a declaration)."""
    code = strip_comments(text)
    starts = line_starts(code)
    if not 1 <= line <= len(starts):
        return None
    s = starts[line - 1]
    while s < len(code) and code[s] in " \t":
        s += 1
    depth, i = 0, s
    while i < len(code):
        ch = code[i]
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        elif ch in "{}" and depth == 0:
            return None
        elif ch == ";" and depth == 0:
            stmt = code[s:i + 1]
            if re.match(r"(if|for|while|switch|return|do|else|case|default|break|continue|goto)\b", stmt):
                return None
            return s, i + 1
        i += 1
    return None


def split_top(expr, ops):
    """[(op, position)] of top-level (paren depth 0) binary operators in EXPR among OPS (single chars),
    skipping compound tokens (&&, ||, <<, >>, ->, ==, !=, <=, >=, ++, --) and unary uses."""
    out, depth, i = [], 0, 0
    while i < len(expr):
        ch = expr[i]
        two = expr[i:i + 2]
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        elif two in ("&&", "||", "<<", ">>", "->", "==", "!=", "<=", ">=", "++", "--"):
            i += 2
            continue
        elif depth == 0 and ch in ops:
            before = expr[:i].rstrip()
            if before and (before[-1].isalnum() or before[-1] in "_)]"):
                out.append((ch, i))
        i += 1
    return out


def assignment(stmt):
    """(lhs, op, rhs) for `lhs = rhs;` or `lhs OP= rhs;` (OP may be empty), else None."""
    m = re.fullmatch(r"\s*([A-Za-z_][\w.\->\[\]\s]*?)\s*(<<|>>|[-+*/%&|^])?=(?!=)\s*(.*?);\s*", stmt, re.S)
    if not m:
        return None
    return m.group(1).strip(), m.group(2) or "", m.group(3).strip()


def unparen(e):
    """E without one pair of parentheses around the whole of it."""
    e = e.strip()
    if e.startswith("(") and e.endswith(")"):
        depth = 0
        for i, ch in enumerate(e):
            depth += (ch == "(") - (ch == ")")
            if depth == 0 and i < len(e) - 1:
                return e
        return e[1:-1].strip()
    return e


def is_name(s):
    return re.fullmatch(r"[A-Za-z_]\w*", s or "") is not None


def mentions(text, name):
    return re.search(r"(?<![\w.>])" + re.escape(name) + r"\b", text) is not None


def function_body(text, func):
    """(open_brace, close_brace) offsets of FUNC's body in TEXT, or None."""
    code = strip_comments(text)
    m = re.search(r"^[^\n;#]*\b" + re.escape(func) + r"\s*\([^;{]*\)\s*\{", code, re.M)
    if not m:
        return None
    open_ = m.end() - 1
    depth = 0
    for i in range(open_, len(code)):
        depth += {"{": 1, "}": -1}.get(code[i], 0)
        if depth == 0:
            return open_, i
    return None


def blocks(code, lo, hi):
    """[(open, close)] brace pairs inside code[lo:hi+1]."""
    out, stack = [], []
    for i in range(lo, hi + 1):
        if code[i] == "{":
            stack.append(i)
        elif code[i] == "}" and stack:
            out.append((stack.pop(), i))
    return out


def enclosing_block(code, blks, pos):
    inside = [b for b in blks if b[0] < pos < b[1]]
    return min(inside, key=lambda b: b[1] - b[0]) if inside else None


def declaration_of(text, code, body, name):
    """(start, end, type, init, rest) of NAME's declaration line in the body: `T name;`, `T name = e;`, or
    one declarator of `T a, name, b;` (no initializer there). REST is what replaces [start, end) to take
    NAME out: "" for a line of its own, the line without NAME for a list. None when not found."""
    seg = code[body[0]:body[1]]
    for m in re.finditer(r"(?m)^[ \t]*((?:const\s+)?(?:struct\s+\w+\s*\*?|union\s+\w+\s*\*?|\w+\s*\**))\s*"
                         + re.escape(name) + r"\s*(=\s*[^;]*)?;[ \t]*\n", seg):
        typ = re.sub(r"\s+", " ", m.group(1)).strip()
        if typ.split()[0] in ("return", "goto", "else", "case"):
            continue
        start, end = body[0] + m.start(), body[0] + m.end()
        init = text[body[0] + m.start(2):body[0] + m.end(2)].lstrip("=").strip() if m.group(2) else None
        return start, end, typ, init, ""
    for m in re.finditer(r"(?m)^([ \t]*)((?:const\s+)?(?:unsigned\s+|signed\s+)?\w+)\s+([\w\s,]+);[ \t]*\n", seg):
        if m.group(2).split()[-1] in _KEYWORDS - set(TYPES) - {"int", "char", "short", "long"}:
            continue
        names = [x.strip() for x in m.group(3).split(",")]
        if name in names and len(names) > 1 and all(is_name(x) for x in names):
            others = ", ".join(x for x in names if x != name)
            return (body[0] + m.start(), body[0] + m.end(), m.group(2), None,
                    f"{m.group(1)}{m.group(2)} {others};\n")
    return None


def decl_insert_point(text, code, open_brace):
    """Offset just after the declarations that open the block at OPEN_BRACE (C89)."""
    i = code.index("\n", open_brace) + 1
    while True:
        j = code.find("\n", i)
        if j < 0:
            return i
        ln = code[i:j]
        if ln.strip() == "" or _DECL.match(ln) and not re.match(r"\s*(return|goto)\b", ln):
            i = j + 1
            continue
        return i


def indent_at(text, pos):
    ls = text.rfind("\n", 0, pos) + 1
    return re.match(r"[ \t]*", text[ls:]).group(0)


def replace(text, start, end, new):
    return text[:start] + new + text[end:]


# ---------------------------------------------------------------- the catalog

def r_swap(text, s, e, ctx):
    a = assignment(text[s:e])
    if not a:
        return
    lhs, op, rhs = a
    tops = split_top(rhs, "".join(COMMUTATIVE) + "-/%<>?:=")
    if len(tops) == 1 and tops[0][0] in COMMUTATIVE:
        o, i = tops[0]
        left, right = rhs[:i].strip(), rhs[i + 1:].strip()
        yield "swap", replace(text, s, e, f"{lhs} {op}= {right} {o} {left};"), ""
    elif op in COMMUTATIVE and not tops and is_name(lhs):
        yield "swap", replace(text, s, e, f"{lhs} = {rhs} {op} {lhs};"), ""


def r_split(text, s, e, ctx):
    a = assignment(text[s:e])
    if not a or a[1] or not is_name(a[0]):
        return
    lhs, _, rhs = a
    tops = split_top(rhs, "".join(COMMUTATIVE) + "-/%<>?:=")
    if len(tops) == 1 and tops[0][0] in COMMUTATIVE + ("-",):
        o, i = tops[0]
        left, right = unparen(rhs[:i]), rhs[i + 1:].strip()
        if not mentions(right, lhs):
            ind = indent_at(text, s)
            yield "split", replace(text, s, e, f"{lhs} = {left};\n{ind}{lhs} {o}= {right};"), ""


def r_join(text, s, e, ctx):
    prv = ctx["prev"](s)
    if prv:  # this statement as the second half: x = a; x OP= b;
        yield from _join(text, prv[0], prv[1], ctx)
    yield from _join(text, s, e, ctx)


def _join(text, s, e, ctx):
    a = assignment(text[s:e])
    if not a or a[1] or not is_name(a[0]):
        return
    nxt = ctx["next"](e)
    if not nxt:
        return
    b = assignment(text[nxt[0]:nxt[1]])
    if b and b[0] == a[0] and b[1] in COMMUTATIVE + ("-", "<<", ">>") and not mentions(b[2], a[0]):
        left = a[2] if not split_top(a[2], "+-*&|^<>?:/%") else f"({a[2]})"
        right = b[2] if not split_top(b[2], "+-*&|^<>?:/%") else f"({b[2]})"
        yield "join", text[:s] + f"{a[0]} = {left} {b[1]} {right};" + text[nxt[1]:], ""


def r_compound(text, s, e, ctx):
    a = assignment(text[s:e])
    if not a:
        return
    lhs, op, rhs = a
    if op:
        paren = f"({rhs})" if split_top(rhs, "+-*&|^<>?:/%") else rhs
        yield "compound", replace(text, s, e, f"{lhs} = {lhs} {op} {paren};"), ""
        return
    m = re.fullmatch(re.escape(lhs) + r"\s*(<<|>>|[-+*/%&|^])\s*(.*)", rhs, re.S)
    if m and len(split_top(rhs, "+-*&|^<>?:/%")) == 1:
        yield "compound", replace(text, s, e, f"{lhs} {m.group(1)}= {m.group(2).strip()};"), ""


def r_temp(text, s, e, ctx):
    a = assignment(text[s:e])
    if not a or a[1]:
        return
    lhs, _, rhs = a
    tops = split_top(rhs, "".join(COMMUTATIVE) + "-/%<>?:=")
    if len(tops) != 1:
        return
    o, i = tops[0]
    left = rhs[:i].strip()
    if is_name(left) or re.fullmatch(r"-?(0x[0-9A-Fa-f]+|\d+)[uUlL]*", left):
        return
    typ = ctx["type_of"](lhs) if is_name(lhs) else None
    if not typ:
        return
    ind = indent_at(text, s)
    yield "temp", replace(text, s, e, f"{{\n{ind}    {typ} t = {unparen(left)};\n{ind}    {lhs} = t {o} {rhs[i + 1:].strip()};"
                                       f"\n{ind}}}"), ""


def r_inline(text, s, e, ctx):
    a = assignment(text[s:e])
    if not a or a[1] or not is_name(a[0]):
        return
    t = a[0]
    nxt = ctx["next"](e)
    if not nxt or len(re.findall(r"\b" + re.escape(t) + r"\b", text[nxt[0]:nxt[1]])) != 1:
        return
    b = assignment(text[nxt[0]:nxt[1]])
    if b and b[0] == t:
        return
    rest = ctx["code"][nxt[1]:ctx["body"][1]]
    later = re.search(r"\b" + re.escape(t) + r"\b", rest)
    if later and not re.match(re.escape(t) + r"\s*=(?!=)", rest[later.start():]):
        return  # t is read again later
    val = a[2] if is_name(a[2]) or not split_top(a[2], "+-*&|^<>?:/%=") else f"({a[2]})"
    new_next = re.sub(r"\b" + re.escape(t) + r"\b", lambda m: val, text[nxt[0]:nxt[1]])
    if val != a[2]:  # no parentheses where the value is the whole right-hand side
        new_next = new_next.replace("= " + val + ";", "= " + a[2] + ";")
    yield "inline", text[:s] + new_next + text[nxt[1]:], ""


def r_separate(text, s, e, ctx):
    a = assignment(text[s:e])
    if not a or a[1] or not is_name(a[0]):
        return
    x = a[0]
    typ = ctx["type_of"](x)
    if not typ or mentions(a[2], x):
        return
    code, body = ctx["code"], ctx["body"]
    blk = enclosing_block(code, ctx["blocks"], s)
    end = blk[1] if blk else body[1]
    rest = code[e:end]

    def deref(i):  # `*x = ...` stores through x: not an assignment of x
        j = i - 1
        while j >= 0 and rest[j] in " \t\n":
            j -= 1
        if j < 0 or rest[j] != "*":
            return False
        k = j - 1
        while k >= 0 and rest[k] in " \t\n":
            k -= 1
        return k < 0 or rest[k] in ";{}(,=!&|?:"
    m = next((m for m in re.finditer(r"(?<![\w.>])" + re.escape(x) + r"\s*=(?!=)", rest) if not deref(m.start())),
             None)
    region_end = e + (m.start() if m else len(rest))
    if not m:  # the value must not flow past the block
        after = code[end:body[1]]
        nxt = re.search(r"(?<![\w.>])" + re.escape(x) + r"\b", after)
        if nxt and not re.match(re.escape(x) + r"\s*=(?!=)", after[nxt.start():]):
            return
        # ... and that next assignment must run on every path: no branch, loop or block between
        if nxt and re.search(r"\b(if|else|while|for|switch|case|default|do|goto|return|break|continue)\b|[{}]",
                             after[1:nxt.start()]):
            return
    # x must not be set in the region by ++/--/OP= (then it is not one value)
    if re.search(r"(?<![\w.>])" + re.escape(x) + r"\s*(?:\+\+|--|(?:<<|>>|[-+*/%&|^])=)|(?:\+\+|--)\s*" + re.escape(x)
                 + r"\b", code[e:region_end]):
        return
    x2 = x + "2"
    if re.search(r"\b" + re.escape(x2) + r"\b", code[body[0]:body[1]]):
        return
    seg = re.sub(r"(?<![\w.>])" + re.escape(x) + r"\b", x2, text[e:region_end])
    new = text[:s] + f"{x2} = {a[2]};" + seg + text[region_end:]
    at = decl_insert_point(text, code, (blk or body)[0])  # C89: declared with the block's others
    new = new[:at] + indent_at(text, (blk or body)[0]) + f"    {typ} {x2};\n" + new[at:]
    yield "separate", new, ""


def r_scope(text, s, e, ctx):
    a = assignment(text[s:e])
    name = a[0] if a and is_name(a[0]) else None
    if not name:
        return
    code, body = ctx["code"], ctx["body"]
    d = declaration_of(text, code, body, name)
    if not d:
        return
    dstart, dend, typ, init, rest = d
    uses = [m.start() for m in re.finditer(r"(?<![\w.>])" + re.escape(name) + r"\b", code[body[0]:body[1]])]
    uses = [body[0] + u for u in uses if not dstart <= body[0] + u < dend]
    if not uses:
        return
    blks = ctx["blocks"]
    holder = None
    for b in sorted(blks, key=lambda b: b[1] - b[0]):
        if all(b[0] < u < b[1] for u in uses):
            holder = b
            break
    here = enclosing_block(code, blks, dstart)
    decl_line = f"{indent_at(text, dstart)}{typ} {name};\n"
    if holder and holder != here and here and holder[0] > here[0] and init is None:
        at = decl_insert_point(text, code, holder[0])
        ind = indent_at(text, holder[0]) + "    "
        new = text[:at] + f"{ind}{typ} {name};\n" + text[at:]
        new = new[:dstart] + rest + new[dend:]
        yield "inner", new, ""
    top = (body[0], body[1])
    if here and here != top:
        at = decl_insert_point(text, code, body[0])
        ind = indent_at(text, body[0]) + "    "
        repl = rest if init is None else f"{indent_at(text, dstart)}{name} = {init};\n"
        new = text[:dstart] + repl + text[dend:]
        if init is not None and not re.fullmatch(r"\s*", code[decl_insert_point(text, code, here[0]):dstart]):
            return  # the init would land among declarations
        new = new[:at] + f"{ind}{typ} {name};\n" + new[at:]
        yield "outer", new, ""


def _loop_head(code, pos, blks):
    """The for/while loop whose body block encloses POS: (kind, head_start, paren_open, paren_close,
    body_open, body_close), innermost first."""
    for b in sorted([b for b in blks if b[0] < pos < b[1]], key=lambda b: b[1] - b[0]):
        head = code[:b[0]].rstrip()
        if not head.endswith(")"):
            continue
        depth, i = 0, len(head) - 1
        while i >= 0:
            depth += {")": 1, "(": -1}.get(head[i], 0)
            if depth == 0:
                break
            i -= 1
        m = re.search(r"\b(for|while)\s*$", head[:i])
        if m and not re.search(r"\}\s*$", head[:m.start()]):  # not the while of a do-while
            return m.group(1), m.start(), i, len(head) - 1, b[0], b[1]
    return None


def r_loop(text, s, e, ctx):
    code = ctx["code"]
    lp = _loop_head(code, s, ctx["blocks"])
    if not lp:
        return
    kind, hs, po, pc, bo, bc = lp
    inner = text[po + 1:pc]
    body = text[bo + 1:bc]
    if re.search(r"\bcontinue\b", strip_comments(body)):
        return
    ind = indent_at(text, hs)
    if kind == "for":
        parts = inner.split(";")
        if len(parts) != 3:
            return
        init, cond, step = (p.strip() for p in parts)
        cond_c = cond or "1"
        pre = f"{init};\n{ind}" if init else ""
        stepline = f"    {step};\n{ind}" if step else ""
        body_t = body.rstrip() + "\n" + ind
        yield "while", text[:hs] + f"{pre}while ({cond_c}) {{" + body_t + stepline + "}" + text[bc + 1:], ""
        known = re.fullmatch(r"(\w+)\s*=\s*(-?\d+)", init or "")
        c = re.fullmatch(r"(\w+)\s*(<|<=|!=)\s*(-?\d+)", cond or "")
        do = f"do {{" + body_t + stepline + f"}} while ({cond_c});"
        if known and c and known.group(1) == c.group(1) and int(known.group(2)) < int(c.group(3)):
            yield "do", text[:hs] + pre + do + text[bc + 1:], ""
        else:
            yield "do", text[:hs] + pre + f"if ({cond_c}) {{\n{ind}    " + \
                do.replace("\n", "\n    ") + f"\n{ind}}}" + text[bc + 1:], ""
    else:
        cond = inner.strip()
        yield "for", text[:hs] + f"for (; {cond};) {{" + body + "}" + text[bc + 1:], ""
        yield "do", text[:hs] + f"if ({cond}) {{\n{ind}    do {{" + body.replace("\n", "\n    ") + \
            f"}} while ({cond});\n{ind}}}" + text[bc + 1:], ""


def _effects(stmt, is_local):
    """(writes, reads, stores memory, touches memory) of a simple statement. A name that is not a local
    or parameter is a global: memory."""
    a = assignment(stmt)
    calls = bool(re.search(r"\b(?!if\b|while\b|for\b|switch\b|return\b|sizeof\b)\w+\s*\(", stmt))
    writes, store = set(), calls
    if a:
        if is_name(a[0]):
            writes.add(a[0])
            store = store or not is_local(a[0])
        else:
            store = True
        reads = set(_IDENT.findall(a[2])) | (set(_IDENT.findall(a[0])) - ({a[0]} if is_name(a[0]) else set()))
        if a[1] and is_name(a[0]):
            reads.add(a[0])
    else:
        m = re.fullmatch(r"\s*(\+\+|--)?\s*([A-Za-z_]\w*)\s*(\+\+|--)?\s*;\s*", stmt)
        if m and (m.group(1) or m.group(3)):
            writes.add(m.group(2))
            reads = {m.group(2)}
            store = not is_local(m.group(2))
        else:
            reads, store = set(_IDENT.findall(stmt)), True
    reads -= _KEYWORDS
    calls_names = set(re.findall(r"\b(\w+)\s*\(", stmt))
    touch = store or bool(re.search(r"->|\[|\*\s*\w", stmt)) or any(not is_local(r) for r in reads - calls_names)
    return writes, reads, store, touch


def _independent(a, b, is_local):
    wa, ra, sa, ta = _effects(a, is_local)
    wb, rb, sb, tb = _effects(b, is_local)
    if wa & (rb | wb) or wb & ra:
        return False
    return not ((sa and tb) or (sb and ta))


def r_move(text, s, e, ctx):
    prv = ctx["prev"](s)
    if prv and _independent(text[prv[0]:prv[1]], text[s:e], ctx["is_local"]):
        between = text[prv[1]:s]
        yield "up", text[:prv[0]] + text[s:e] + between + text[prv[0]:prv[1]] + text[e:], ""
    nxt = ctx["next"](e)
    if nxt and _independent(text[s:e], text[nxt[0]:nxt[1]], ctx["is_local"]):
        between = text[e:nxt[0]]
        yield "down", text[:s] + text[nxt[0]:nxt[1]] + between + text[s:e] + text[nxt[1]:], ""


def r_type(text, s, e, ctx):
    a = assignment(text[s:e])
    if not a or not is_name(a[0]):
        return
    d = declaration_of(text, ctx["code"], ctx["body"], a[0])
    if not d or d[2] not in TYPES + ("int", "u32", "s32"):
        return
    dstart, dend, rest = d[0], d[1], d[4]
    line = text[dstart:dend]
    for t in TYPES:
        if t != d[2]:
            if rest:  # one declarator of a list: its own line, after the list
                new = rest + f"{indent_at(text, dstart)}{t} {a[0]};\n"
            else:
                new = re.sub(r"\b" + re.escape(d[2]) + r"\b", t, line, count=1)
            yield f"type {t}", text[:dstart] + new + text[dend:], "check the range: valid only if every value fits " + t


# ------------------------------------------------- statements of a block, if/else arms

def _skip_ws(code, i):
    while i < len(code) and code[i] in " \t\n":
        i += 1
    return i


def _match(code, i, open_, close):
    """Offset of the bracket closing the one at I."""
    depth = 0
    for j in range(i, len(code)):
        depth += (code[j] == open_) - (code[j] == close)
        if depth == 0:
            return j
    raise ValueError("unbalanced")


def parse_stmt(code, i):
    """One statement starting at I (after whitespace): dict(start, end (exclusive), kind, arms). ARMS of an
    `if` are [(start, end)] of its then and else statements (an else-less if has one); kind is if, block,
    loop, do, switch or simple."""
    i = _skip_ws(code, i)
    m = re.match(r"(if|for|while|switch)\b\s*\(", code[i:])
    if m:
        pc = _match(code, i + m.end() - 1, "(", ")")
        body = parse_stmt(code, pc + 1)
        if m.group(1) != "if":
            return dict(start=i, end=body["end"], kind="switch" if m.group(1) == "switch" else "loop", arms=[])
        arms, end = [(body["start"], body["end"])], body["end"]
        j = _skip_ws(code, end)
        if re.match(r"else\b", code[j:]):
            other = parse_stmt(code, j + 4)
            arms.append((other["start"], other["end"]))
            end = other["end"]
        return dict(start=i, end=end, kind="if", arms=arms, head=pc)
    if re.match(r"do\b", code[i:]):
        body = parse_stmt(code, i + 2)
        j = _skip_ws(code, body["end"])
        m = re.match(r"while\s*\(", code[j:])
        if not m:
            raise ValueError("do without while")
        pc = _match(code, j + m.end() - 1, "(", ")")
        return dict(start=i, end=code.index(";", pc) + 1, kind="do", arms=[])
    if code[i] == "{":
        return dict(start=i, end=_match(code, i, "{", "}") + 1, kind="block", arms=[])
    depth, j = 0, i
    while j < len(code):
        depth += (code[j] in "([") - (code[j] in ")]")
        if code[j] == ";" and depth == 0:
            return dict(start=i, end=j + 1, kind="simple", arms=[])
        if code[j] in "{}" and depth == 0:
            raise ValueError("not a statement")
        j += 1
    raise ValueError("no end")


def block_statements(code, blk):
    """The statements directly inside the block BLK (open, close), declarations included."""
    out, i = [], blk[0] + 1
    while True:
        i = _skip_ws(code, i)
        if i >= blk[1]:
            return out
        st = parse_stmt(code, i)
        out.append(st)
        i = st["end"]


def _leaf_arms(code, st):
    """The innermost arms of an if/else chain as (start, end), with whether each can fall through to the
    statement after the chain (it does not end in return, break, continue or goto). None when some if in
    the chain has no else (the chain's fall-through then skips every arm)."""
    if len(st["arms"]) < 2:
        return None
    out = []
    for a in st["arms"]:
        sub = parse_stmt(code, a[0])
        if sub["kind"] == "if":
            leaves = _leaf_arms(code, sub)
            if leaves is None:
                return None
            out += leaves
        else:
            last = code[a[0]:a[1]]
            if sub["kind"] == "block":
                inner = block_statements(code, (a[0], a[1] - 1))
                last = code[inner[-1]["start"]:inner[-1]["end"]] if inner else ""
            out.append((a, not re.match(r"\s*(return|break|continue|goto)\b", last)))
    return out


def _head_end(code, arm):
    """Offset just after the `)` or `else` that ARM follows."""
    j = arm[0] - 1
    while code[j] in " \t\n":
        j -= 1
    return j + 1


def _arm_with(text, code, arm, tail):
    """(start, end, replacement): ARM with TAIL as its last statement; an arm that is a single statement
    becomes a block whose brace sits on the if or else line."""
    s, e = arm
    h = _head_end(code, arm)
    ind = indent_at(text, h - 1)
    if code[s] == "{":
        return s, e, text[s:e - 1].rstrip() + f"\n{ind}    {tail}\n{ind}}}"
    return h, e, f" {{\n{ind}    {text[s:e]}\n{ind}    {tail}\n{ind}}}"


_NEGATE = {"==": "!=", "!=": "==", "<": ">=", ">=": "<", ">": "<=", "<=": ">"}


def negate(cond):
    """COND negated as a person writes it: a single comparison flipped, `!x` for a name, else `!(...)`."""
    c = unparen(cond)
    tops = [(o, i) for o, i in _top_comparisons(c)]
    if len(tops) == 1 and not re.search(r"&&|\|\||\?", c):
        o, i = tops[0]
        return f"{c[:i].rstrip()} {_NEGATE[o]} {c[i + len(o):].lstrip()}"
    if is_name(c):
        return f"!{c}"
    if c.startswith("!") and is_name(c[1:].strip()):
        return c[1:].strip()
    return f"!({c})"


def _top_comparisons(expr):
    out, depth, i = [], 0, 0
    while i < len(expr):
        ch, two = expr[i], expr[i:i + 2]
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        elif depth == 0 and two in ("==", "!=", "<=", ">="):
            out.append((two, i))
            i += 2
            continue
        elif depth == 0 and two in ("<<", ">>", "->"):
            i += 2
            continue
        elif depth == 0 and ch in "<>":
            out.append((ch, i))
        i += 1
    return out


def _else_with_tail(text, code, st, s, e):
    """`if (c) A; T;` (A falls through) -> `if (c) { A; T } else { T }` and `if (!c) { T } else { A; T }`:
    the tail written in an else the if did not have, for the same reference count as `branches`."""
    (a0, a1), = st["arms"]
    sub = parse_stmt(code, a0)
    last = code[a0:a1]
    if sub["kind"] == "block":
        inner = block_statements(code, (a0, a1 - 1))
        last = code[inner[-1]["start"]:inner[-1]["end"]] if inner else ""
    if re.match(r"\s*(return|break|continue|goto)\b", last):
        return
    po = code.index("(", st["start"])
    cond = text[po + 1:st["head"]]
    tail = text[s:e]
    ind = indent_at(text, st["start"])
    arm = text[a0 + 1:a1 - 1].strip("\n").rstrip() if sub["kind"] == "block" else f"{ind}    {text[a0:a1]}"
    then = f"{arm}\n{ind}    {tail}"
    other = f"{ind}    {tail}"
    cut = code.rfind("\n", 0, s)
    head = text[:st["start"]]
    rest = text[e:]
    yield "else", head + f"if ({cond}) {{\n{then}\n{ind}}} else {{\n{other}\n{ind}}}" + rest, ""
    yield "else!", head + f"if ({negate(cond)}) {{\n{other}\n{ind}}} else {{\n{then}\n{ind}}}" + rest, ""


def r_branches(text, s, e, ctx):
    """The statement after an if/else into each arm that reaches it (jump2 then cross-jumps the copies back
    into one tail, but flow counted each copy's references: a register's priority, fact 65). With
    `LHS = v;` after arms that each end `v = E;`, also the form that assigns E to LHS in each arm."""
    code = ctx["code"]
    blk = enclosing_block(code, ctx["blocks"], s)
    if not blk:
        return
    stmts = block_statements(code, blk)
    k = next((n for n, st in enumerate(stmts) if st["start"] == s), None)
    if not k or stmts[k - 1]["kind"] != "if":
        return
    if len(stmts[k - 1]["arms"]) == 1:
        yield from _else_with_tail(text, code, stmts[k - 1], s, e)
        return
    leaves = _leaf_arms(code, stmts[k - 1])
    if not leaves or not any(f for _, f in leaves):
        return
    tail = text[s:e]
    cut = code.rfind("\n", 0, s)  # the tail's line goes, with the newline before it
    new = text[:cut] + text[e:]
    for a, falls in sorted(leaves, key=lambda x: -x[0][0]):
        if falls:
            rs, re_, rep = _arm_with(text, code, a, tail)
            new = new[:rs] + rep + new[re_:]
    yield "branches", new, ""
    m = assignment(tail)
    if not (m and not m[1] and is_name(m[2])) or mentions(code[e:ctx["body"][1]], m[2]):
        return
    lasts = []
    for a, falls in leaves:
        if not falls:
            continue
        last = block_statements(code, (a[0], a[1] - 1))[-1] if code[a[0]] == "{" else dict(start=a[0], end=a[1])
        la = assignment(text[last["start"]:last["end"]])
        if not la or la[0] != m[2] or la[1]:
            return
        lasts.append((last["start"], last["end"], la[2]))
    new = text[:cut] + text[e:]
    for ls, le, rhs in sorted(lasts, reverse=True):
        new = new[:ls] + f"{m[0]} = {rhs};" + new[le:]
    yield "branches=", new, ""


def r_postinc(text, s, e, ctx):
    """`... a[i] ...; i++;` <-> `... a[i++] ...;`: the index's increment folded into its one use in the
    statement before it (statements between that do not mention i stay where they are), or split back out
    of the statement holding `a[i++]`."""
    code = ctx["code"]
    stmt = code[s:e]
    ind = indent_at(text, s)
    m = re.search(r"\[\s*([A-Za-z_]\w*)\s*(\+\+|--)\s*\]", stmt)
    if m and len(re.findall(r"\b" + m.group(1) + r"\b", stmt)) == 1:
        i, op = m.group(1), m.group(2)
        new = text[s:e][:m.start()] + f"[{i}]" + text[s:e][m.end():]
        yield "postinc", replace(text, s, e, f"{new}\n{ind}{i}{op};"), ""
        return
    blk = enclosing_block(code, ctx["blocks"], s)
    if not blk:
        return
    stmts = block_statements(code, blk)
    k = next((n for n, st in enumerate(stmts) if st["start"] == s), None)
    if k is None:
        return
    for name in sorted(set(re.findall(r"\[\s*([A-Za-z_]\w*)\s*\]", stmt))):
        if len(re.findall(r"\b" + name + r"\b", stmt)) != 1 or not ctx["is_local"](name):
            continue
        for st in stmts[k + 1:]:
            seg = code[st["start"]:st["end"]]
            inc = re.fullmatch(r"\s*(?:(\+\+|--)\s*" + name + r"|" + name + r"\s*(\+\+|--)|" + name +
                               r"\s*([-+])=\s*1)\s*;\s*", seg)
            if inc:
                op = inc.group(1) or inc.group(2) or inc.group(3) * 2
                cut = code.rfind("\n", 0, st["start"])
                new = text[:cut] + text[st["end"]:]
                folded = re.sub(r"\[\s*" + name + r"\s*\]", f"[{name}{op}]", text[s:e], count=1)
                yield "postinc", replace(new, s, e, folded), ""
                break
            if mentions(seg, name):
                break


CATALOG = (r_swap, r_split, r_join, r_compound, r_temp, r_inline, r_separate, r_scope, r_loop, r_move, r_type,
           r_branches, r_postinc)


def enclosing_function(text, pos):
    """The name of the function whose body holds offset POS (FUNC itself or an inline helper it calls)."""
    code = strip_comments(text)
    for m in re.finditer(r"^[^\n;#{}()]*?\b(\w+)\s*\([^;{}]*\)\s*\{", code, re.M):
        body = function_body(text, m.group(1))
        if body and body[0] < pos < body[1]:
            return m.group(1)
    return None


def context(text, func):
    code = strip_comments(text)
    body = function_body(text, func)
    if body is None:
        return None
    blks = blocks(code, body[0], body[1])

    def stmt_from(i, stop):
        while i < stop and code[i] in " \t\n":
            i += 1
        ln = code.count("\n", 0, i) + 1
        span = statement_at(text, ln)
        return span if span and span[0] == i else None

    def nxt(e):
        return stmt_from(e, body[1])

    def prv(s):
        j = s - 1
        while j > body[0] and code[j] in " \t\n":
            j -= 1
        if code[j] != ";":
            return None
        k = code.rfind("\n", 0, j)
        while k > body[0]:
            span = statement_at(text, code.count("\n", 0, k + 1) + 1)
            if span and span[1] == j + 1:
                return span
            k = code.rfind("\n", 0, k)
        return None

    def type_of(name):
        d = declaration_of(text, code, body, name)
        return d[2] if d else None

    head = code[:body[0]]
    params = set(re.findall(r"(\w+)\s*(?:\[[^\]]*\])?\s*[,)]", head[head.rfind("(", 0, head.rfind(")") + 1):]))

    def is_local(name):
        return name in params or type_of(name) is not None or re.search(
            r"[,\w*]\s*\b" + re.escape(name) + r"\s*(?:=[^;,]*)?[,;]", code[body[0]:body[1]]) is not None and \
            re.search(r"(?m)^\s*(?:const\s+)?\w+[\s*]+[^;=()]*\b" + re.escape(name) + r"\b[^;()]*;",
                      code[body[0]:body[1]]) is not None

    return dict(code=code, body=body, blocks=blks, next=nxt, prev=prv, type_of=type_of, is_local=is_local)


def rewrites(text, func, line):
    """[(name, new_text, caveat)] for the statement at LINE of FUNC, each distinct and different from TEXT."""
    span = statement_at(text, line)
    if span is None:
        return []
    ctx = context(text, func)
    if ctx is None or not ctx["body"][0] < span[0] < ctx["body"][1]:
        # a statement of an inline helper FUNC calls: rewrite it in the helper's body
        helper = enclosing_function(text, span[0])
        ctx = context(text, helper) if helper else None
        if ctx is None:
            return []
    out, seen = [], {text}
    for r in CATALOG:
        try:
            found = list(r(text, span[0], span[1], ctx))
        except (ValueError, IndexError):
            continue
        for name, new, caveat in found:
            if new not in seen:
                seen.add(new)
                out.append((name, new, caveat))
    return out

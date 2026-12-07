"""What loop.c decided, read from its dump (u.i.loop, both loop passes): per pass and loop, the real
insn count loop.c compared against, the thresholds that apply, each movable's verdict, each giv's,
and whether the loop was found reversible and reversed. scope.py hoist prints it.

loop.c (agbcc gcc/loop.c) numbers behind the text:
* invariant motion (move_movables): moved when threshold x savings x lifetime >= insns (twice the
  insns when the register was already moved once); threshold = (call in loop ? 1 : 2) x 13 = 13 or
  26, less 3 after each hoist in the same loop.
* strength reduction (strength_reduce): a giv is reduced when lifetime x threshold x benefit >= insns,
  threshold = (call ? 1 : 2) x 15 = 15 or 30, or whenever the loop was reversed.
* reversal (check_dbra_loop): a counting-up loop is turned into a countdown when it has at most one
  nonfixed memory read, no call, no volatile, at most one store whose address is not invariant, and
  every insn is a giv, a biv, the store, a movable or the end compare -- or when the counter is used
  only to count. The dump says "Can reverse loop" when that holds and "Reversed loop" when it did.
"""
import re

MOVE_THRESHOLD = {False: 26, True: 13}
GIV_THRESHOLD = {False: 30, True: 15}


def function_section(text, func):
    m = re.search(r"^;; Function " + re.escape(func) + r"\s*$", text, re.M)
    if not m:
        return None
    nxt = re.search(r"^;; Function ", text[m.end():], re.M)
    return text[m.end():m.end() + nxt.start() if nxt else None]


def _calls_between(rtl, start, end):
    """True when a call_insn lies between the notes START and END in the dump's RTL listing."""
    uids = [(m.group(1), int(m.group(2))) for m in
            re.finditer(r"^\((insn|jump_insn|call_insn|code_label|note|barrier)(?:/\w)* (\d+) ", rtl, re.M)]
    inside = False
    for kind, uid in uids:
        if uid == start:
            inside = True
        elif uid == end:
            return False
        elif inside and kind == "call_insn":
            return True
    return False


def parse(section):
    """[pass] where each pass is [loop dict] in the dump's order. A loop dict: start, end, insns
    (None when phony), phony, call, movables [{insn, regno, life, savings, verdict, flags}], givs
    [{insn, verdict, detail}], reversible, reversed, biv notes."""
    passes, cur, loop = [], None, None
    seen = set()
    rtl = section
    for ln in section.splitlines():
        m = re.match(r"Loop from (\d+) to (\d+)(?:: (\d+) real insns| is phony)", ln)
        if m:
            start, end = int(m.group(1)), int(m.group(2))
            if cur is None or start in seen:
                cur, seen = [], set()
                passes.append(cur)
            seen.add(start)
            loop = dict(start=start, end=end, insns=int(m.group(3)) if m.group(3) else None,
                        phony=m.group(3) is None, movables=[], givs=[], reversible=False, reversed=False,
                        notes=[])
            loop["call"] = _calls_between(rtl, start, end)
            cur.append(loop)
            continue
        if loop is None:
            continue
        m = re.match(r"Insn (\d+): regno (\d+) \(life (\d+)\), (.*)$", ln)
        if m:
            rest = m.group(4)
            sv = re.search(r"savings (\d+)", rest)
            verdict = ("moved" if "moved to" in rest else "not desirable" if "not desirable" in rest
                       else "not safe" if "not safe" in rest else "?")
            flags = [f for f in ("consec", "cond", "force", "global", "done", "move-insn", "matches", "forces",
                                 "halved since already moved") if f in rest]
            loop["movables"].append(dict(insn=int(m.group(1)), regno=int(m.group(2)), life=int(m.group(3)),
                                         savings=int(sv.group(1)) if sv else None, verdict=verdict, flags=flags))
            continue
        m = re.match(r"giv of insn (\d+) not worth while, (\d+) vs (\d+)\.", ln)
        if m:
            loop["givs"].append(dict(insn=int(m.group(1)), verdict="kept",
                                     detail=f"lifetime x threshold x benefit = {m.group(2)} < {m.group(3)} insns"))
            continue
        m = re.match(r"giv of insn (\d+): would need a multiply\.", ln)
        if m:
            loop["givs"].append(dict(insn=int(m.group(1)), verdict="kept", detail="would need a multiply"))
            continue
        m = re.match(r"giv at (\d+) reduced to", ln)
        if m:
            loop["givs"].append(dict(insn=int(m.group(1)), verdict="reduced", detail=""))
            continue
        if ln.startswith("Can reverse loop"):
            loop["reversible"] = True
        elif ln.startswith("Reversed loop"):
            loop["reversed"] = True
        elif re.match(r"(Reg \d+: biv|Cannot eliminate biv|biv \d+ (was|can be) eliminated)", ln):
            loop["notes"].append(ln.strip())
    return passes


def header(loop):
    """One line: the loop, its real insn count and the tests that use it."""
    if loop["phony"]:
        return f"loop {loop['start']}-{loop['end']}: phony (no real loop body)"
    n, call = loop["insns"], loop["call"]
    t, g = MOVE_THRESHOLD[call], GIV_THRESHOLD[call]
    need = -(-n // t)  # smallest savings x lifetime that moves at the starting threshold
    out = (f"loop {loop['start']}-{loop['end']}: {n} real insns as loop.c counts them"
           f" ({'a call in the loop' if call else 'no call'}): an invariant moves when {t} x savings x lifetime"
           f" >= {n} (savings x lifetime >= {need} at the start; the threshold drops by 3 per hoist);"
           f" a giv is reduced when lifetime x {g} x benefit >= {n}")
    return out


def reversal(loop):
    if loop["phony"]:
        return None
    if not any("biv verified" in n for n in loop["notes"]):
        return "no counter (no verified biv): loop.c considered neither reversal nor strength reduction"
    if loop["reversed"]:
        return "reversed (check_dbra_loop turned the count into a countdown to zero)"
    if loop["reversible"]:
        return ("reversible but not reversed (the end test is not an LT/LE against a constant start and"
                " step, or the final value is not computable)")
    return ("not reversible: check_dbra_loop needs at most one nonfixed read, no call, at most one store at a"
            " varying address, and every insn a giv, biv, store, movable or the end test (or a counter used"
            " only to count)")

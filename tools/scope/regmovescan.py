"""regmove's forward tie (fixup_match_1, agbcc gcc/regmove.c ~3083), replayed on its input.

For a two-address insn `dst = src OP x` whose input SRC dies there, fixup_match_1 scans forward from
the insn for DST's next use. If DST dies at that use, both insns are rewritten to use SRC's register
(the "tie": no copy `dst = src` is needed). The scan stops, and no tie is made, at:

* a code label, a jump, or a NOTE_INSN_LOOP_BEG / NOTE_INSN_LOOP_END note (a do-while(0) wrapper
  adds a pair of these, which is the whole effect of many statement macros);
* an insn that sets SRC or DST;
* a use of DST that is not its death (DST lives on);
* a call, unless SRC already lives across a call.

`scan(items, uid, src, dst)` replays this on the combine dump's items (passdump.items) and says
what it found. The log in the regmove dump only says "Could fix" (scan started) and "Fixed" (tied).
"""
import re


def reg_rx(n):
    return re.compile(r"\(reg(?:/\w)*:\w+ %d\)" % n)


def _sets(text, n):
    pat = text.split("  ; ")[0]
    return bool(re.search(r"\((?:set|clobber) (?:\(subreg(?:/\w)*:\w+ )?\(reg(?:/\w)*:\w+ %d\)" % n, pat))


def _dies(text, n):
    notes = text.split("  ; ", 1)[1] if "  ; " in text else ""
    return bool(re.search(r"REG_DEAD \(reg(?:/\w)*:\w+ %d\)" % n, notes))


def _mentions(text, n):
    return bool(reg_rx(n).search(text.split("  ; ")[0]))


def scan(items, uid, src, dst):
    """Replay fixup_match_1's forward scan from insn UID. Returns a dict: outcome ('tie', 'stopped',
    'no-death' when SRC does not die at UID, 'missing'), at (uid of the insn or note that decided it),
    reason (text), between [(uid, line)] insns passed."""
    at = next((i for i, it in enumerate(items) if it[1] == uid and it[0] in ("insn", "jump_insn", "call_insn")),
              None)
    if at is None:
        return dict(outcome="missing", at=None, reason=f"insn {uid} is not in regmove's input", between=[])
    if not _dies(items[at][2], src):
        return dict(outcome="no-death", at=uid, reason=f"the input does not die at insn {uid} (it is used"
                    " later), so fixup_match_1 does not tie it (only its add/shift-by-constant case applies)",
                    between=[])
    between = []
    for kind, u, text, line in items[at + 1:]:
        if kind == "label":
            return dict(outcome="stopped", at=u, line=line, reason="a code label (a branch target)", between=between)
        if kind == "note":
            if text in ("NOTE_INSN_LOOP_BEG", "NOTE_INSN_LOOP_END"):
                return dict(outcome="stopped", at=u, line=line,
                            reason=f"a {text.replace('NOTE_INSN_', '').lower().replace('_', ' ')} note"
                                   " (a loop starts or ends here: a for/while/do, also a do-while(0))",
                            between=between)
            continue
        if kind == "jump_insn":
            return dict(outcome="stopped", at=u, line=line, reason="a jump (an if, loop test or goto)", between=between)
        if _sets(text, src) or _sets(text, dst):
            return dict(outcome="stopped", at=u, line=line,
                        reason=f"insn {u} sets the {'input' if _sets(text, src) else 'output'} again",
                        between=between)
        if _dies(text, dst):
            return dict(outcome="tie", at=u, line=line, reason=f"the output dies at insn {u}", between=between)
        if _mentions(text, dst):
            return dict(outcome="stopped", at=u, line=line,
                        reason=f"insn {u} reads the output and it lives on past it", between=between)
        if kind == "call_insn":
            return dict(outcome="stopped", at=u, line=line,
                        reason="a call (the scan passes one only when the input already lives across a call)",
                        between=between)
        between.append((u, line))
    return dict(outcome="stopped", at=None, reason="the end of the function", between=between)


def operands(pattern):
    """(dest, [input regs in operand order]) of `(set (reg D) (op (reg A) (reg B)))`, or None."""
    m = re.match(r"\(set \((?:reg(?:/\w)*:\w+ (\d+))\) \(\w+:\w+ (.*)\)\)", pattern.split("  ; ")[0])
    if not m:
        return None
    return int(m.group(1)), [int(x) for x in re.findall(r"\(reg(?:/\w)*:\w+ (\d+)\)", m.group(2))]


def describe(result, nm, at):
    """One or two sentences for `why`: NM names a pseudo, AT(uid) gives 'insn U (line L)'."""
    if result["outcome"] == "tie":
        span = (f"{len(result['between'])} insn(s) between" if result["between"] else "nothing between")
        return (f"its forward scan reached the output's death at {at(result['at'])} with {span}: no label,"
                " jump, loop note, call, set of either register or other read of the output stopped it."
                " To keep the copy, put one of those between the two-address insn and that death (in C: the"
                " result read again later, a branch, or the operation in its own block/loop), or make the"
                " input live on past the operation")
    if result["outcome"] == "stopped":
        where = at(result["at"]) if result["at"] is not None else "the end"
        return (f"its forward scan stopped at {where}: {result['reason']}"
                + (f", after {len(result['between'])} insn(s)" if result["between"] else "")
                + ", so no tie: the output keeps its own register and the copy stays")
    return result["reason"]

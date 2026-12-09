"""MP2K (m4a) song data as text: song headers and track streams.

The source is an assembly-like listing in the MPlayDef.s vocabulary that pret's
mid2agb writes (W24, N12, VOICE, VOL, GOTO, PATT, ...), one command per line:

    trk_0857D8D8:
        KEYSH   0
        TEMPO   75
        VOICE   12
        N24     Cn3 v100
        ~       Dn3 v90          @ running status: the previous command again
        W24
        GOTO    trk_0857D8E0
        FINE
        .align  2
    song_0857DA10:
        .song   blocks=0 priority=10 reverb=0x00 voicegroup=0x08251234
        .track  trk_0857D8D8

`.song` is the 8-byte header (the track count is the number of `.track` lines
that follow). Keys are MPlayDef note names (CnM2 = 0, Cn3 = 60), velocities
`vN`, gate adjustments `gN`. Labels name addresses inside the range; any other
operand is an absolute ROM address. Pointers (header voicegroup and tracks,
GOTO/PATT/REPT targets, many unaligned) are emitted as relocatable symbols by
tools/symbolize.py. `.byte` keeps bytes that are not a command (unknown opcodes,
dead bytes).

The disassembly is linear: command boundaries agree with tools/m4a.py's walk
(fixed-arity commands take their argument bytes unconditionally; note commands
take up to three bytes below 0x80; a byte below 0x80 in command position is a
running-status repeat). Song header positions come from the song table.
"""
import re
import struct

SOURCE = "decoded"
ROM_BASE = 0x08000000

LENGTHS = list(range(25)) + [28, 30, 32, 36, 40, 42, 44, 48, 52, 54, 56, 60, 64, 66, 68, 72, 76, 78,
                             80, 84, 88, 90, 92, 96]
NAMES = {0xB1: "FINE", 0xB2: "GOTO", 0xB3: "PATT", 0xB4: "PEND", 0xB5: "REPT", 0xB9: "MEMACC",
         0xBA: "PRIO", 0xBB: "TEMPO", 0xBC: "KEYSH", 0xBD: "VOICE", 0xBE: "VOL", 0xBF: "PAN",
         0xC0: "BEND", 0xC1: "BENDR", 0xC2: "LFOS", 0xC3: "LFODL", 0xC4: "MOD", 0xC5: "MODT",
         0xC8: "TUNE", 0xCD: "XCMD", 0xCE: "EOT", 0xCF: "TIE"}
for _i, _n in enumerate(LENGTHS):
    NAMES[0x80 + _i] = f"W{_n:02d}"
    if _i:
        NAMES[0xCF + _i] = f"N{_n:02d}"
CODES = {v: k for k, v in NAMES.items()}
ARGS1 = {0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF, 0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC8}
FIXED = {**{c: 1 for c in ARGS1}, 0xB9: 3, 0xCD: 2}  # plain argument bytes
ARITY = {0xB9: 3, 0xCD: 2, **{c: 3 for c in range(0xCE, 0x100)}}  # running-status bytes per repeat
XCMDS = {0x08: "xIECV", 0x09: "xIECL"}
XCODES = {v: k for k, v in XCMDS.items()}
KEYS = ["Cn", "Cs", "Dn", "Ds", "En", "Fn", "Fs", "Gn", "Gs", "An", "As", "Bn"]


def key_name(k):
    o = k // 12 - 2
    return KEYS[k % 12] + (f"M{-o}" if o < 0 else str(o))


def key_value(s):
    m = re.fullmatch(r"([A-G][ns])(M?)(\d)", s)
    if not m:
        return int(s, 0)
    o = int(m.group(3)) * (-1 if m.group(2) else 1)
    return 12 * (o + 2) + KEYS.index(m.group(1))


def headers(rom, start, end):
    """{header address: track count}, {header address: [song numbers]} for the
    song table entries whose header lies inside [start, end)."""
    import m4a
    out, nums, i = {}, {}, 0
    while True:
        ent = m4a.SONG_TABLE - ROM_BASE + 8 * i
        song, = struct.unpack_from("<I", rom, ent)
        if not ROM_BASE <= song < ROM_BASE + len(rom):
            break
        n = rom[song - ROM_BASE]
        if n > 16:
            break
        if start <= song < end:
            out[song] = n
            nums.setdefault(song, []).append(i)
        i += 1
    return out, nums


def fmt_args(cmd, args):
    """Argument bytes of CMD as text: note names and vN/gN for notes, XCMD sub-commands by name."""
    if cmd >= 0xCE:
        return " ".join(key_name(v) if j == 0 else ("v" if j == 1 else "g") + str(v) for j, v in enumerate(args))
    if cmd == 0xCD:
        return " ".join(XCMDS.get(v, str(v)) if j == 0 else str(v) for j, v in enumerate(args))
    return " ".join(map(str, args))


def decode(rom, start, end, names):
    heads, numbers = headers(rom, start, end)
    b = lambda a: rom[a - ROM_BASE]  # noqa: E731
    u32 = lambda a: struct.unpack_from("<I", rom, a - ROM_BASE)[0]  # noqa: E731
    lines = []   # (address, text) ; address None for non-label lines
    targets = set()
    a = start
    status = None  # running status: the last command >= 0xBD (VOICE ... notes)
    prev = None    # the previous command byte
    stops = sorted(heads) + [end]

    def stop_after(a):
        return next(s for s in stops if s > a)

    def plain(at, n, limit):
        """Up to n argument bytes below 0x80 from at, within limit."""
        args = []
        while len(args) < n and at + len(args) < limit and b(at + len(args)) < 0x80:
            args.append(b(at + len(args)))
        return args

    while a < end:
        if a in heads:
            n = heads[a]
            blocks, prio, rev = rom[a - ROM_BASE + 1:a - ROM_BASE + 4]
            vg = u32(a + 4)
            lines.append((a, f"\t.song\tblocks={blocks} priority={prio} reverb={rev:#04x} voicegroup=V{vg:08X}"
                          "\t@ song " + ", ".join(map(str, numbers[a]))))
            for t in range(n):
                tp = u32(a + 8 + 4 * t)
                targets.add(tp)
                lines.append((None, f"\t.track\tT{tp:08X}"))
            a += 8 + 4 * n
            status = prev = None
            continue
        limit = stop_after(a)
        rest = rom[a - ROM_BASE:limit - ROM_BASE]
        if prev in (0xB1, 0xB2) and limit % 4 == 0 and len(rest) < 4 and not any(rest) and limit in heads:
            lines.append((a, "\t.align\t2"))
            a = limit
            continue
        c = b(a)
        if c < 0x80 and status is not None:          # running status
            args = plain(a, ARITY.get(status, 1), limit)
            lines.append((a, "\t~\t" + fmt_args(status, args)))
            a += len(args)
            continue
        if c in (0xB2, 0xB3) and a + 5 <= limit:
            t = u32(a + 1)
            targets.add(t)
            lines.append((a, f"\t{NAMES[c]}\tT{t:08X}"))
            a += 5
        elif c == 0xB5 and a + 6 <= limit:
            t = u32(a + 2)
            targets.add(t)
            lines.append((a, f"\tREPT\t{b(a + 1)} T{t:08X}"))
            a += 6
        elif c in FIXED and a + 1 + FIXED[c] <= limit:
            args = [b(a + 1 + k) for k in range(FIXED[c])]
            lines.append((a, f"\t{NAMES[c]}\t" + fmt_args(c, args)))
            a += 1 + len(args)
        elif c >= 0xCE:
            args = plain(a + 1, 3, limit)
            lines.append((a, f"\t{NAMES[c]}\t{fmt_args(c, args)}".rstrip()))
            a += 1 + len(args)
        elif c >= 0x80 and c in NAMES and c not in FIXED:
            lines.append((a, f"\t{NAMES[c]}"))
            a += 1
        else:
            lines.append((a, f"\t.byte\t{c:#04x}"))
            a += 1
            prev = None
            continue
        prev = c
        if c >= 0xBD:
            status = c

    def ref(m):
        v = int(m.group(2), 16)
        if start <= v < end:
            return ("song_" if v in heads else "trk_") + f"{v:08X}"
        return f"{v:#010x}"
    out = [f"@ MP2K songs {start:08X}-{end:08X} (tools/datafmt/m4a_songs.py)"]
    for addr, text in lines:
        if addr is not None and (addr in targets or addr in heads):
            out.append(("song_" if addr in heads else "trk_") + f"{addr:08X}:")
        out.append(re.sub(r"(\b[TV])([0-9A-F]{8})\b", ref, text))
    return "\n".join(out) + "\n"


def assemble(text, start):
    """Two passes: [(size, value or label, pointer)] then resolve labels."""
    out, labels, pos = [], {}, start
    pending = None  # header awaiting its .track lines: index into out

    def operand(s):
        return s if not re.fullmatch(r"0x[0-9a-fA-F]+|\d+", s) else int(s, 0)
    for ln in text.splitlines():
        ln = ln.split("@", 1)[0].rstrip()
        if not ln.strip():
            continue
        if not ln[0].isspace():
            name = ln.strip()
            if not name.endswith(":"):
                raise ValueError(f"m4a_songs: bad line {ln!r}")
            labels[name[:-1]] = pos
            continue
        op, *rest = ln.split()
        if op != ".track":
            pending = None
        if op == ".song":
            f = dict(kv.split("=", 1) for kv in rest)
            pending = len(out)
            out.append((1, 0, False))
            out += [(1, int(f["blocks"], 0), False), (1, int(f["priority"], 0), False),
                    (1, int(f["reverb"], 0), False), (4, operand(f["voicegroup"]), True)]
            pos += 8
            continue
        if op == ".track":
            if pending is None:
                raise ValueError("m4a_songs: .track outside a .song")
            out[pending] = (1, out[pending][1] + 1, False)
            out.append((4, operand(rest[0]), True))
            pos += 4
            continue
        if op == ".align":
            n = 1 << int(rest[0])
            while pos % n:
                out.append((1, 0, False))
                pos += 1
            continue
        if op == ".byte":
            for v in " ".join(rest).replace(",", " ").split():
                out.append((1, int(v, 0), False))
                pos += 1
            continue
        code = None
        if op != "~":
            code = CODES[op]
            out.append((1, code, False))
            pos += 1
        if code in (0xB2, 0xB3):
            out.append((4, operand(rest[0]), True))
            pos += 4
        elif code == 0xB5:
            out += [(1, int(rest[0], 0), False), (4, operand(rest[1]), True)]
            pos += 5
        else:
            for v in rest:
                if v in XCODES:
                    v = XCODES[v]
                elif v[0] in "vg":
                    v = int(v[1:])
                else:
                    v = key_value(v)
                out.append((1, v, False))
                pos += 1
    items = []
    for size, value, ptr in out:
        if isinstance(value, str):
            if value not in labels:
                raise ValueError(f"m4a_songs: undefined label {value}")
            value = labels[value]
        items.append((size, value, ptr))
    return items


def encode(text, start, end):
    return assemble(text, start)

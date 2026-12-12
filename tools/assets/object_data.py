"""Small compiler and library records between the C-owned data spans.

The former __FILE__ strings remain local even while checking. Never put
their contents in diagnostics or in the public manifest. Do not infer a
file owner from adjacency.
"""
import csv
import json
from pathlib import Path
import re
import struct

from .runtime_tables import functions

ROOT = Path(__file__).resolve().parents[2]
ROM = 0x08000000
FILE_GROUPS = (
    (0x0824DFA4, 0x0824E0D8), (0x0824E0E4, 0x0824E114),
    (0x0824E11C, 0x0824E128), (0x0824E134, 0x0824E1A4),
    (0x0824E1A8, 0x0824E20C), (0x0824E23C, 0x0824E274),
    (0x0824E280, 0x0824E2A8), (0x0824E2B4, 0x0824E6A4),
    (0x0824F124, 0x0824F150), (0x0824F9A1, 0x0824F9C8),
    (0x0824FBF8, 0x0824FC1C), (0x0824FC80, 0x0824FCA4),
    (0x08602CAC, 0x08602CD0),
)
LOCALE = 0x086032CC
REENT = 0x08E87E54
REGISTRY = 0x08603300


def _source(obj):
    return json.loads(json.dumps(obj))


def _require(value, reason):
    if not value:
        raise ValueError(reason)


def file_names(raw, address):
    """Read the emitted C/H names, using the compiler's word alignment."""
    lead = (-address) % 4
    pos = lead
    files = []
    while pos < len(raw):
        token = re.match(rb"[A-Za-z0-9._/+-]+\.[ch]\0", raw[pos:])
        _require(token, "invalid source name record")
        files.append(token.group()[:-1].decode("ascii"))
        pos += (len(token.group())+3) & ~3
    out = bytearray(lead)
    for path in _source(files):
        out += path.encode("ascii")+b"\0"
        out += bytes((-len(out)-address) % 4)
    return bytes(out)


def _names():
    symbols = {0x080000C6: "CART_GPIO_DIRECTION"}
    for file, allowed in (("ram.csv", {"gRtcProtected", "gEEPROMConfig"}),
                          ("data.csv", {"EEPROMConfig512", "EEPROMConfig8k"})):
        with (ROOT / "symbols" / file).open(encoding="utf-8") as f:
            symbols.update({int(r["addr"], 16): r["name"] for r in csv.DictReader(f) if r["name"] in allowed})
    return symbols


def io_libraries(raw):
    """EEPROM and RTC library references either side of the RTC version string."""
    symbols = _names()
    addresses = {name: address for address, name in symbols.items()}
    eeprom = [symbols[w] for w, in struct.iter_unpack("<I", raw[:28])]
    rtc = [symbols[w] for w, in struct.iter_unpack("<I", raw[40:])]
    version = re.fullmatch(rb"SIIRTC_V([0-9]{3})\0", raw[28:40])
    _require(version, "invalid RTC version record")
    d = _source(dict(eeprom=eeprom, rtcVersion=int(version.group(1)), rtc=rtc))
    return (struct.pack("<7I", *(addresses[name] for name in d["eeprom"])) +
            f"SIIRTC_V{d['rtcVersion']:03d}\0".encode("ascii") +
            struct.pack("<11I", *(addresses[name] for name in d["rtc"])))


def screen_orbit_callbacks(raw):
    names = functions()
    addresses = {name: addr for addr, name in names.items()}
    rows = _source([names[addr] for addr, in struct.iter_unpack("<I", raw)])
    return struct.pack("<3I", *(addresses[name] for name in rows))


def fdlibm(raw):
    # enum __fdlibm_version in the agbcc math.h.
    variants = {-1: "IEEE", 0: "SVID", 1: "XOPEN", 2: "POSIX"}
    name = _source(variants[struct.unpack("<i", raw)[0]])
    return struct.pack("<i", {k: v for v, k in variants.items()}[name])


def locale_record(raw):
    """newlib's C locale and linker fill before the first object of .data."""
    lang, separator, fill = raw.partition(b"\0")
    _require(separator and lang == b"C" and not any(fill), "unexpected locale or linker fill")
    source = _source(dict(locale=lang.decode("ascii")))
    return (source["locale"].encode("ascii")+b"\0").ljust(REGISTRY-LOCALE, b"\0")


def newlib(raw):
    """Reconstruct _REENT_INIT and _impure_ptr from the bundled agbcc ABI.

    The three embedded __sFILE records start at 0x1E4, with stride 0x58.
    The C initializer zero-initializes the rest of the struct. The test
    independently relocates the upstream impure.o to check every field.
    """
    files = [REENT+0x1E4+0x58*i for i in range(3)]
    err, *streams = struct.unpack_from("<iIII", raw)
    _require(struct.unpack_from("<I", raw, 0x34)[0] == LOCALE, "unexpected locale pointer")
    _require(struct.unpack_from("<I", raw, 0x2EC)[0] == REENT, "unexpected _impure_ptr")
    row = _source(dict(errno=err, stdio=[files.index(p) for p in streams],
                       randNext=struct.unpack_from("<I", raw, 0x58)[0]))
    out = bytearray(0x2EC)
    struct.pack_into("<iIII", out, 0, row["errno"], *(files[i] for i in row["stdio"]))
    struct.pack_into("<I", out, 0x34, LOCALE)
    struct.pack_into("<I", out, 0x58, row["randNext"])
    return bytes(out) + struct.pack("<I", REENT)


def check(rom, result):
    for a, b in FILE_GROUPS:
        result.check(a, rom[a-ROM:b-ROM], lambda raw, start=a: file_names(raw, start),
                     "compiler filenames", "objects")
    for a, b, codec, label in (
        (0x08602CA0, 0x08602CAC, screen_orbit_callbacks, "orbit callbacks"),
        (0x08602D44, 0x08602D98, io_libraries, "EEPROM and RTC references"),
        (0x086032A8, 0x086032AC, fdlibm, "fdlibm variant"),
        (LOCALE, REGISTRY, locale_record, "locale and linker fill"),
        (REENT, 0x08E88144, newlib, "newlib reentrancy data"),
    ):
        result.check(a, rom[a-ROM:b-ROM], codec, label, "objects")

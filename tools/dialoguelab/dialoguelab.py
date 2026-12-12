#!/usr/bin/env python3
"""Package an offline dialogue workbench or materialize a reviewed change set."""
import argparse
import base64
from functools import lru_cache
import hashlib
import io
import json
from pathlib import Path
import re
import struct
import sys

import story

HERE = Path(__file__).resolve().parent
BASE = 0x08000000
# FE3F h/k operands in GCX procedures 1458, 1459 and 1775. The blank
# string is the last entry of each page (NAME_ENTRY_BLANK_STRING).
NAME_KEYS = tuple(base + offset for base in (9516, 9601) for offset in range(0x55))


def setup(root):
    if not (root / "tools/assets/gcx.py").exists():
        raise ValueError("Pass --root pointing to the decomp repository")
    sys.path[:0] = [str(root / "tools/assets"), str(root / "tools")]


def resource(rom, kind, key=None):
    import archive
    for name, _, _, entries in archive.archives(rom):
        if name == kind:
            for h, addr, size in entries:
                if key is None or h == key:
                    return rom[addr - BASE:addr - BASE + size]
    raise ValueError(f"Missing {kind} resource")


def b64(data):
    return base64.b64encode(data).decode("ascii")


def portraits(root, rom):
    """Studio's portrait lookup, using C selector names instead of gen/code.s."""
    import bigsprites
    path = root / "src/ui/dialogue/text_interpreter/text_playback.c"
    play = path.read_text(encoding="utf8")
    ids = dict.fromkeys(("R_DJANGO", "B_DJANGO", "W_DJANGO"), 0)
    for label, number in re.findall(r'Text_ComparePrefix\([^,]+, "(\w+)", \d+\)\)\s*speaker = (\d+);', play):
        if int(number) < 31:
            ids[label] = int(number)
    anim = resource(rom, "anm", 0x4BBF)
    pool = resource(rom, "t9B1B")
    art = bigsprites.BigSprites(rom)
    records = {rec[0]: i for i, rec in enumerate(art.records)}
    palettes = {4: 505, 5: 505, 13: 505, 19: 507, 20: 504, 25: 504, 30: 506}
    result = {}
    for label, number in ids.items():
        offset, = struct.unpack_from("<H", anim, 6 + 4 * number)
        frame = struct.unpack_from("<H", anim, offset)[0] >> 6
        key = 0x593A if frame < 16 else 0x593B
        i = frame if frame < 16 else frame - 16
        bank = palettes.get(number, 503)
        colors = struct.unpack_from("<16H", pool, 4 + 32 * bank)
        pal = [tuple(((c >> shift) & 31) * 255 // 31 for shift in (0, 5, 10)) for c in colors]
        image = art.render(list(art.frames(records[key]))[i], pal)
        if image:
            buf = io.BytesIO()
            image.save(buf, format="PNG")
            result[label] = dict(png=b64(buf.getvalue()), frame=i, sprite=f"{key:X}", pool=bank)
    return result


def rows(bank):
    result = {}
    for line in bank.split("\n"):
        fields = line.split("\t")
        if len(fields) < 2 or fields[1] != "T" or line.startswith("#"):
            continue
        key = int(fields[0])
        if len(fields) != 3 or key in result:
            raise ValueError(f"Malformed or duplicate text row #{key}")
        result[key] = fields[2]
    return result


def read_banks(root, target=None):
    import romlib
    from datafmt import load_manifest, text_bank
    rom = romlib.load_rom()
    manifest = next(e for e in load_manifest() if e.name == "text_bank")
    original = text_bank.decode(rom, manifest.start, manifest.end)
    source = rows(original)
    default = root / "build/text/english.tsv"
    if target is None and default.exists():
        target = default
    baseline = target.read_text(encoding="utf8") if target else original
    working = rows(baseline)
    if source.keys() != working.keys():
        raise ValueError("The target bank must have exactly the original text IDs")
    digest = hashlib.sha256((original + "\0" + baseline).encode()).hexdigest()
    return rom, manifest, original, source, working, digest


def dataset(root, target=None):
    from datafmt import text_bank
    rom, _, _, source, working, digest = read_banks(root, target)
    index = story.catalogue(root, source)
    # Use sparse target overrides to avoid duplicating the source.
    index.update(source=source, nameKeys=NAME_KEYS, target={k: v for k, v in working.items() if v != source[k]},
                 digest=digest, font=b64(resource(rom, "fnt")), faces=portraits(root, rom),
                 cmap={c: k for k, c in text_bank.charmap().items()})
    return index


def render(data):
    template = (HERE / "workbench.html").read_text(encoding="utf8")
    for name in ("theme.css", "engine.js", "app.js"):
        template = template.replace(f"/*{name}*/", (HERE / name).read_text(encoding="utf8"))
    payload = json.dumps(data, ensure_ascii=False, separators=(",", ":")).replace("<", "\\u003c")
    return template.replace("/*catalogue*/", payload)


@lru_cache(maxsize=1)
def mapping():
    from datafmt import text_bank
    cmap = text_bank.charmap()
    return cmap, {c: g for g, c in cmap.items()}


def answer_warning(source, starting, text):
    """Compare answer slots with both banks, without judging a translation."""
    if "<ALTER>" not in source:
        return None

    def literals(labels):
        return [re.sub(r"<[^<>]*>", "", label).strip() for label in labels]

    raw = [re.findall(r"<ALTER>(.*?)</ALTER>", s) for s in (source, starting, text)]
    if raw[1] == raw[2]:
        return None
    jp, before, after = ([label.strip() for label in group] for group in raw)
    if before != after and sorted(before) == sorted(after):
        return "Answer swap detected against starting text"
    if jp != after and sorted(jp) == sorted(after):
        return "Answer swap detected against Japanese"
    words = literals(after)
    if all(words) and any(words != ref and sorted(words) == sorted(ref)
                          for ref in map(literals, (before, jp))):
        return "Answer swap detected in literal text"
    if len(set(after)) < len(after):
        return "Repeated answer labels"
    for reference in (before, jp):
        if any(label and label in reference and (i >= len(reference) or reference[i] != label)
               for i, label in enumerate(after)):
            return "An answer label appears in another slot"
    return "Answer text changed"


def validate(source, text, starting=None):
    """Raise on invalid bank notation. Return a nonblocking answer advisory."""
    from datafmt import text_bank
    if not isinstance(text, str) or len(text) > 8192 or re.search(r"[\x00-\x1f\x7f]", text):
        raise ValueError("Use text-bank escapes, up to 8192 characters")
    if re.search(r"\$[A-Z]=====", text):
        raise ValueError("Embedded fan-script record")
    pattern = r"<[^<>\n]*>"
    if re.findall(pattern, text) != re.findall(pattern, source) or "<" in re.sub(pattern, "", text):
        raise ValueError("Changed engine controls")
    if text.partition("<END>")[2] != source.partition("<END>")[2]:
        raise ValueError("Changed data after END")
    cmap, inverse = mapping()
    for token in text_bank.TOKEN.finditer(text):
        hx, esc, brace, ch = token.groups()
        if hx or esc and esc not in ("n", "\\", "{") or ch in ("{", "\\"):
            raise ValueError("Unknown or raw byte escape")
        if brace and brace not in inverse and not (re.fullmatch(r"\{[0-9A-F]{4}\}", brace)
                                                   and int(brace[1:-1], 16) in cmap):
            raise ValueError("Unknown glyph code")
    encoded = text_bank.encode_string(text, inverse)
    if b"\0" in encoded:
        raise ValueError("Embedded NUL")

    # Decode numeric glyph aliases before testing for a whitespace-only body.
    def visible(s):
        bare = re.sub(pattern, "", s)
        return any(m[2] != "n" and m[0].strip() for m in text_bank.TOKEN.finditer(bare))

    canonical = text_bank.decode_string(encoded, cmap)
    # The menu scanner can consume the suffix, but normal playback stops here.
    if visible(source.partition("<END>")[0]) and not visible(canonical.partition("<END>")[0]):
        raise ValueError("Empty body")
    for choice in re.findall(r"<ALTER>(.*?)</ALTER>", canonical):
        if any(m[2] == "n" for m in text_bank.TOKEN.finditer(choice)):
            raise ValueError("Line break inside choice")
        if not visible(choice) and not re.search(r"<(?:NAME|BIKE|VAR|EXTEND)(?:=\d+)?>", choice):
            raise ValueError("Empty choice")
    return answer_warning(source, source if starting is None else starting, text)


def materialize(root, target, patch, overlay=False):
    from datafmt import text_bank
    _, manifest, original, source, working, digest = read_banks(root, target)
    if not isinstance(patch, dict) or patch.get("format") != "dialoguelab/1" or patch.get("base") != digest:
        raise ValueError("Wrong patch format or bank revision")
    changes = patch.get("changes")
    if not isinstance(changes, list) or not changes:
        raise ValueError("Expected a nonempty changes list")
    edits = {}
    answer_notes = {}
    for change in changes:
        if not isinstance(change, dict):
            raise ValueError("Invalid change")
        i = change.get("id")
        if type(i) is not int or i not in source or i in edits or change.get("before") != working[i]:
            raise ValueError(f"Duplicate, stale or non-text ID {i!r}")
        try:
            warning = validate(source[i], change.get("after"), working[i])
            if warning:
                answer_notes[i] = warning
        except ValueError as error:
            raise ValueError(f"#{i}: {error}") from error
        edits[i] = change["after"]
    base = working if overlay else source
    result = []
    for line in original.split("\n"):
        cells = line.split("\t")
        if len(cells) == 3 and cells[1] == "T":
            i = int(cells[0])
            line = f"{i}\tT\t{edits.get(i, base[i])}"
        result.append(line)
    bank = "\n".join(result)
    # This validates alignment, every string and the original binary records.
    text_bank.encode(bank, manifest.start, manifest.end)
    if answer_notes:
        print("Warning: callbacks still use the original slot numbers. Valid formatting cannot "
              "confirm meaning. Check each answer against its response.", file=sys.stderr)
        for i, warning in answer_notes.items():
            print(f"  #{i} · {warning}", file=sys.stderr)
    count = sum(edits.get(i, base[i]) != source[i] for i in NAME_KEYS)
    if count:
        print(f"Warning: {count} modified name-entry keys. Stock code copies two bytes "
              "per key. This export does not apply code patches.", file=sys.stderr)
    return bank


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=HERE.parents[1])
    parser.add_argument("--target", type=Path, help="Full target TSV (default build/text/english.tsv if present)")
    parser.add_argument("--out", type=Path, help="Local HTML or new bank TSV destination")
    parser.add_argument("--apply", type=Path, help="Materialize a JSON patch over Japanese")
    parser.add_argument("--overlay-target", action="store_true", help="Also include unedited target rows")
    args = parser.parse_args()
    root = args.root.resolve()
    setup(root)
    out = (args.out or root / "build/dialoguelab/index.html").absolute()
    if args.apply and (not args.out or out.suffix != ".tsv" or out.exists()):
        parser.error("--apply requires an unused --out path ending in .tsv")
    if not args.apply and (out.suffix != ".html" or args.overlay_target):
        parser.error("Choose .html output. --overlay-target needs --apply")
    if any(out.resolve().is_relative_to(p) for p in (HERE, root / "src", root / "tools")):
        parser.error("Keep generated output outside source directories")
    if args.apply:
        patch = json.loads(args.apply.read_text(encoding="utf8"))
        result = materialize(root, args.target, patch, args.overlay_target)
        if args.overlay_target:
            print("Warning: retained unreviewed target rows, including any pre-existing control issues.")
        print(f"{len(patch['changes'])} changes, text_bank.encode passed")
    else:
        data = dataset(root, args.target)
        result = render(data)
        print(f"{len(data['source'])} strings, {len(data['books'])} scripts with dialogue, "
              f"{sum(bool(b.get('fork')) for b in data['books'])} branching directors")
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("x" if args.apply else "w", encoding="utf8") as f:
        f.write(result)
    print(out.name, f"({len(result.encode()):,} bytes)")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as exc:
        raise SystemExit(str(exc))

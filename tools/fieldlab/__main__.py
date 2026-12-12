"""Field Lab command line."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
from urllib.parse import urlsplit

if __package__:
    from .catalog import Catalog, MODES, VERSION
    from .query import Query, find
    from .scan import scan
    from .web import render
else:
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
    from fieldlab.catalog import Catalog, MODES, VERSION
    from fieldlab.query import Query, find
    from fieldlab.scan import scan
    from fieldlab.web import render


def source_base(root, sha, custom=None):
    if custom:
        url = urlsplit(custom)
        if (url.scheme != "https" or not url.hostname or url.username is not None or
                url.query or url.fragment or "\\" in custom):
            raise ValueError("Use a public HTTPS source URL, without credentials or query parameters")
        return custom.rstrip("/")
    remote = subprocess.run(["git", "-C", str(root), "remote", "get-url", "origin"],
                            capture_output=True, text=True).stdout.strip()
    match = re.fullmatch(r"(?:git@github.com:|https://github.com/)([\w.-]+/[\w.-]+)", remote)
    if not match or not sha:
        return ""
    return "https://github.com/" + match[1].removesuffix(".git") + "/blob/" + sha


def read_catalog(path):
    return json.loads(path.read_text(encoding="utf-8"))


def show_record(obj):
    def out_access(a):
        print(f'    {a["mode"]:7s} {a["function"]}  {a["location"]}\n            {a["code"]}')
    def out_witness(e):
        sep = " ↔ " if e["kind"] in ("global", "prototype") else " → "
        depth = e["pointerDepth"]
        storage = "" if depth is None else f" (pointer depth {depth})"
        print(f'    {e["kind"]}  {e["detail"]}{storage}  {e["site"]["location"]}')
        print(f'      {e["from"]["location"]}{sep}{e["to"]["location"]}')
    if "focus" in obj:
        print(f'  +{obj["offset"]:#06x}  {obj["focus"]}  ↔  {obj["peer"]}   '
              f'[{obj["kind"]}, {obj["evidence"]["witnesses"]} witnesses, rank {obj["score"]}]')
        for x in obj["evidence"]["evidence"][:1]:
            out_witness(x)
    elif "function" in obj:
        rom = f'0x{obj["address"]:08X}' if obj["address"] else "source"
        print(f'{obj["function"]}  {rom}  {obj["location"]}  {obj["count"]} direct accesses')
        for event in obj["accesses"]:
            out_access(event)
    elif "global" in obj:
        base = f'0x{obj["address"]:08X}' if obj["address"] is not None else ""
        if base and obj["within"]:
            base += f' +0x{obj["within"]:02X} → 0x{obj["selectedAddress"]:08X}'
        print(obj["global"], base)
        if obj["pointerDepth"]:
            print("  Pointer slot. The target has no inferred fixed RAM address.")
        for key in ("storage", "target"):
            if key in obj:
                show_record(obj[key])
    else:
        off = obj["offset"]
        print(obj["record"], f'+0x{off:X}' if off is not None else "", obj["declaration"]["location"])
        if obj.get("status"):
            print("  " + obj["status"])
        if any(f.get("accesses") for f in obj["fields"]):
            print("  References include all uses of each declaration across objects and array indices.")
        for f in obj["fields"]:
            span = f' bit {f["bit"]}, width {f["bits"]}' if f.get("bits") else ""
            print(f'  +{f["offset"]:#06x}{span}  {f["field"]}  {f["type"]}  {f.get("counts", "")}')
            port = f.get("portCoordinate")
            if port and (span or port["bits"] or not port["matches"]):
                form = f' bit {port["bit"]}, width {port["bits"]}' if port["bits"] else ""
                check = "agree" if port["matches"] else "different"
                print(f'    Port +{port["offset"]:#06x}{form} ({check})')
            for a in f.get("accesses", []):
                out_access(a)
            if f.get("sameFunctions"):
                print("    Same functions: " + ", ".join(
                    f'{item["field"]} ({item["functions"]})' for item in f["sameFunctions"][:3]))
        for rel in obj.get("related", []) + obj.get("manual", []):
            labels = ", ".join(rel["fields"]) or (rel["record"] + " (no member spans this byte)")
            print(f'  {rel["status"]}  {rel["declaration"]["location"]}  {labels}')
            for e in rel.get("evidence", [])[:1]:
                out_witness(e)
            for f in rel.get("members", []):
                for a in f["accesses"]:
                    out_access(a)


def main(argv=None):
    parser = argparse.ArgumentParser(prog="fieldlab", description="Investigate source fields and related layouts.")
    sub = parser.add_subparsers(dest="action", required=True)
    b = sub.add_parser("build", help="Scan C definitions and package an offline explorer")
    b.add_argument("--root", type=Path, default=Path.cwd())
    b.add_argument("--out", type=Path, default=Path("build/fieldlab"))
    b.add_argument("--port", type=Path, help="Port agent types.json")
    b.add_argument("--source-url", help="HTTPS base through the revision, otherwise use GitHub origin")
    b.add_argument("--reuse", action="store_true", help="Reuse completed observations, checking source digests")
    b.add_argument("--html-only", action="store_true", help="Repackage an existing catalog")
    for action in ("find", "leads"):
        p = sub.add_parser(action)
        p.add_argument("text", nargs="?" if action == "leads" else None, default="")
        p.add_argument("--catalog", type=Path, default=Path("build/fieldlab/catalog.json"))
        p.add_argument("--json", action="store_true")
        p.add_argument("--limit", type=int, default=8)
        if action == "find":
            p.add_argument("--compare", help="Compare at the selected byte with this record")
            p.add_argument("--mode", choices=MODES.values())
        else:
            p.add_argument("--kind", choices=["gap", "names"])
    ns = parser.parse_args(argv)
    if ns.action == "build":
        output = ns.out.resolve()
        output.mkdir(parents=True, exist_ok=True)
        catalog = output / "catalog.json"
        stream = output / "observations.ndjson"
        if ns.html_only:
            if read_catalog(catalog).get("version") != VERSION:
                raise ValueError("Incompatible catalog. Rebuild with --reuse before repackaging.")
        else:
            root = ns.root.resolve()
            if not ns.reuse:
                scan(root, stream)
            metadata = ns.port or root / "build/port/agent/types.json"
            port = read_catalog(metadata) if ns.port or metadata.exists() else {}
            with stream.open(encoding="utf-8") as fh:
                data = Catalog(root, port).load(fh)
                data["meta"]["source"] = source_base(root, data["meta"]["revision"], ns.source_url)
            print({k: len(data[k]) for k in ("records", "fields", "uses", "relations", "leads", "errors")})
            temp = catalog.with_suffix(".partial")
            try:
                with temp.open("w", encoding="utf-8") as fh:
                    json.dump(data, fh, separators=(",", ":"), ensure_ascii=False)
                temp.replace(catalog)
            finally:
                temp.unlink(missing_ok=True)
        render(catalog, output / "index.html")
        print(output / "index.html")
        return 0
    if ns.limit < 1:
        parser.error("--limit must be positive")
    data = read_catalog(ns.catalog)
    query = Query(data)
    if ns.action == "leads":
        rows = query.leads(ns.text, ns.limit, ns.kind)
    else:
        hits = find(data, ns.text)
        rows = [query.describe(item, ns.limit, ns.mode, ns.compare) for item in hits[:ns.limit]]
    if ns.json:
        print(json.dumps(rows, ensure_ascii=False, indent=2))
    else:
        for obj in rows:
            show_record(obj)
        if not rows:
            print("No indexed match.", file=sys.stderr)
    return 0 if rows else 1


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (ValueError, OSError, RuntimeError) as exc:
        raise SystemExit(f"fieldlab: {exc}") from exc

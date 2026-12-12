"""Compare and edit GCL in local GBA images and single-image ZIPs."""
import argparse
import json
from pathlib import Path

from . import layout
from .scripts import Project, write
from ..assets.registry_time import utc
from ..ips import ips_patch


def summary(data):
    code, revision = layout.identity(data)
    actors = layout.registry(data)
    bank = layout.scripts(data)
    print(f"{code} rev {revision:<3}  {layout.ROM + actors.at:08X}  {utc(actors.stamp)}  "
          f"{layout.ROM + bank.image:08X}  {utc(bank.stamp)}  {len(actors.handlers):4}  "
          f"{len(bank.units)-1:5}  {bank.text_count:5}")


def check(data, as_json):
    project = Project(data)
    report = project.report()
    if as_json:
        print(json.dumps(report))
    else:
        print(f"{project.game} rev {project.revision}  {report['procedures']} procedures + main, "
              f"{report['executable']} executable bytes, {report['directory']} directory bytes exact, "
              f"{len(project.unresolved)} unresolved literal references")
    return bool(project.unresolved)


def procedure(name):
    return 0 if name == "main" else int(name, 0)


def find(project, args):
    for pid, row in project.records.items():
        if args.caller is not None and args.caller not in row["calls"] + row["refs"]:
            continue
        if args.actor is not None and args.actor not in row["actors"]:
            continue
        if args.text is not None and args.text not in row["texts"]:
            continue
        if args.contains and args.contains.casefold() not in row["source"].casefold():
            continue
        print(pid or "main", row["size"], "bytes", row["source"].splitlines()[1].strip()[:100])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    subs = parser.add_subparsers(dest="action", required=True)
    scan = subs.add_parser("scan", help="compare the actor registry and script image")
    scan.add_argument("images", type=Path, nargs="+")
    test = subs.add_parser("check", help="recompile and verify every script and the complete directory")
    test.add_argument("images", type=Path, nargs="+")
    test.add_argument("--json", action="store_true")
    show = subs.add_parser("show", help="print numeric GCL source")
    show.add_argument("image", type=Path)
    show.add_argument("ids", nargs="+", type=procedure, help="procedure numbers or main")
    search = subs.add_parser("find", help="find direct uses in the syntax tree")
    search.add_argument("image", type=Path)
    search.add_argument("--caller", type=procedure, help="find calls and references to this procedure")
    search.add_argument("--actor", type=lambda x: int(x, 0), help="literal chara or command key")
    search.add_argument("--text", type=int, help="text table index")
    search.add_argument("--contains", help="search the numeric source as text")
    extract = subs.add_parser("extract", help="write a source tree for all or selected procedures")
    extract.add_argument("image", type=Path)
    extract.add_argument("ids", nargs="*", type=procedure)
    extract.add_argument("--to", required=True, type=Path)
    build = subs.add_parser("build", help="recompile a working tree to a local .gba image or .ips file")
    build.add_argument("image", type=Path)
    build.add_argument("--from", dest="source", required=True, type=Path)
    build.add_argument("-o", "--output", required=True, type=Path)
    build.add_argument("--relocate", action="store_true", help="also relocate equal or shorter code for testing")
    args = parser.parse_args()
    try:
        if args.action == "scan":
            print("Game          After end marker (inferred UTC)   Script header (UTC)             Keys  Procs  Texts")
            for path in args.images:
                summary(layout.read(path))
        elif args.action == "check":
            failed = False
            for path in args.images:
                failed |= check(layout.read(path), args.json)
            return int(failed)
        else:
            game = Project(layout.read(args.image))
            if args.action == "show":
                for pid in args.ids:
                    print(game.record(pid)["source"])
            elif args.action == "find":
                find(game, args)
            elif args.action == "extract":
                print("Extracted", game.extract(args.to, args.ids or None), "declarations")
            elif args.action == "build":
                if args.output.suffix not in (".gba", ".ips"):
                    parser.error("choose a .gba or .ips file")
                new, info = game.rebuild(game.changes(args.source), args.relocate)
                write(args.output, ips_patch(game.image, new) if args.output.suffix == ".ips" else new)
                print(json.dumps(info))
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.error(str(exc))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

"""Recover and assemble editable GCL using a private, verified U33J image."""
import argparse
import json
from pathlib import Path

from . import project, workspace


def _id(text):
    return 0 if text == "main" else int(text)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action", required=True)
    check = commands.add_parser("check", help="recompile all sources and compare coverage with the manifest")
    check.add_argument("--record", action="store_true", help="refresh gcl/progress.csv after a verified round trip")
    show = commands.add_parser("show", help="print one editable declaration by call ID, or main")
    show.add_argument("id", type=_id)
    show.add_argument("--json", action="store_true", help="include packet locations and naming blockers")
    locate = commands.add_parser("locate", help="map a hexadecimal ROM address back to its innermost statement")
    locate.add_argument("address", type=lambda s: int(s, 16))
    locate.add_argument("--report", type=Path, help="resolve the layout of a previous build")
    extract = commands.add_parser("extract", help="generate source files and the symbol map")
    extract.add_argument("ids", nargs="*", type=_id, help="optional list of call IDs or main")
    extract.add_argument("--to", type=Path, default=workspace.DEFAULT)
    build = commands.add_parser("build", help="compile the workspace or selected files into a new image")
    build.add_argument("files", type=Path, nargs="*", help="individual .gcl files (default uses the extracted tree)")
    build.add_argument("--from", dest="root", type=Path, default=workspace.DEFAULT)
    build.add_argument("--rom", type=Path, help="apply on a U33J image containing unrelated edits")
    build.add_argument("-o", "--output", type=Path, default=workspace.DEFAULT / "edited.gba")
    build.add_argument("--layout", choices=("auto", "overlay", "linked", "redirect"), default="auto")
    build.add_argument("--free-start", type=lambda s: int(s, 16), default=project.FREE, help="hex ROM tail address")
    build.add_argument("--allow-new", action="store_true", help="allow new procedures to replace unused zero aliases")
    args = parser.parse_args()
    try:
        if args.action == "show":
            row = project.describe(args.id)
            print(json.dumps(row, ensure_ascii=False, indent=2) if args.json else row["source"])
        elif args.action == "locate":
            report = json.loads(args.report.read_text()) if args.report else None
            result = project.locate(args.address, report)
            if not result:
                raise ValueError("no active GCL declaration here")
            print(json.dumps(result, indent=2))
        elif args.action == "check":
            print(json.dumps(workspace.check(args.record), indent=2))
        elif args.action == "extract":
            count = workspace.export(args.to, args.ids or None)
            print(f"Wrote {count:,} declarations to {args.to.name}/src")
        elif args.action == "build":
            dest = workspace.private(args.output)
            if dest.suffix != ".gba" or (args.rom and args.rom.resolve() == dest):
                raise ValueError("choose a separate .gba output file under build/")
            edits = workspace.edits(args.root, args.files)
            rom = args.rom.read_bytes() if args.rom else None
            image, report = project.rebuild(edits, rom, layout=args.layout, allow_new=args.allow_new,
                                            free_start=args.free_start)
            workspace.save(dest, image)
            workspace.save(dest.with_suffix(".json"), workspace.json_bytes(report))
            print(f"{dest.name} ({report['layout']}) with {len(edits)} edited sources and "
                  f"{report['freeUsed']:,} bytes allocated in the tail")
            for span in report["ranges"]:
                print(f"  {span['start']:08X}..{span['end']:08X}  {span['what']}")
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()

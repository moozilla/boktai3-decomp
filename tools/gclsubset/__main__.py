"""Recover and assemble editable GCL using a private, verified U33J image."""
import argparse
import json
from pathlib import Path

from . import courses, director, missions, project, rooms, wanted, workspace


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
    room = commands.add_parser("room", help="trace room construction calls, guards and editable fields")
    room.add_argument("id", type=int)
    scene = commands.add_parser("scene", help="edit one of the 240 cutscene director tables")
    scene.add_argument("id", type=int)
    scene.add_argument("--to", type=Path, help="write the editable JSON under build/")
    scene.add_argument("--info", action="store_true", help="include callers, choices and packet addresses")
    course = commands.add_parser("course", help="edit Coffin Bike terrain columns and placements")
    course.add_argument("id", type=int, choices=courses.ids())
    course.add_argument("--to", type=Path, help="write editable course JSON under build/")
    course.add_argument("--info", action="store_true", help="include launch procedures and terrain cells")
    tables = commands.add_parser("missions", help="edit rank thresholds, mission rewards and statue layouts")
    tables.add_argument("--to", type=Path, help="write editable JSON under build/")
    tables.add_argument("--info", action="store_true", help="include table ranges and script readers")
    hunts = commands.add_parser("wanted", help="edit the Wanted encounter roll and Lady reward pools")
    hunts.add_argument("--to", type=Path, help="write editable JSON under build/")
    hunts.add_argument("--info", action="store_true", help="include conditions, dialogue IDs and entry points")
    build = commands.add_parser("build", help="compile the workspace or selected files into a new image")
    build.add_argument("files", type=Path, nargs="*", help="individual .gcl files (default uses the extracted tree)")
    build.add_argument("--from", dest="root", type=Path)
    build.add_argument("--scene", action="append", type=Path, default=[], help="edited cutscene JSON (repeatable)")
    build.add_argument("--course", action="append", type=Path, default=[], help="edited course JSON (repeatable)")
    build.add_argument("--missions", type=Path, help="edited mission JSON")
    build.add_argument("--wanted", type=Path, help="edited Wanted JSON")
    build.add_argument("--rom", type=Path, help="apply on a U33J image containing unrelated edits")
    build.add_argument("-o", "--output", type=Path, default=workspace.DEFAULT / "edited.gba")
    build.add_argument("--layout", choices=("auto", "overlay", "linked", "redirect"), default="auto")
    build.add_argument("--free-start", type=lambda s: int(s, 16), default=project.FREE, help="hex ROM tail address")
    build.add_argument("--allow-new", action="store_true", help="allow new procedures to replace unused zero aliases")
    build.add_argument("--save-signature-utc", default=project.structure.U33J_SIGNATURE_UTC,
                       help="YYYY-MM-DDTHH:MM:SSZ, changing this invalidates existing main saves")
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
        elif args.action == "room":
            print(json.dumps(rooms.scene(args.id), ensure_ascii=False, indent=2))
        elif args.action in ("scene", "course", "missions", "wanted"):
            if args.action == "scene":
                entry = director.describe(args.id)
            elif args.action == "course":
                entry = courses.describe(args.id)
            else:
                entry = missions.describe() if args.action == "missions" else wanted.describe()
            if args.to:
                if args.to.suffix != ".json" or args.to.exists():
                    raise ValueError("choose a new .json output under build/")
                workspace.save(args.to, workspace.json_bytes(entry["source"]))
            if args.info or not args.to:
                print(json.dumps(entry if args.info else entry["source"], ensure_ascii=False, indent=2))
        elif args.action == "build":
            dest = workspace.private(args.output)
            if dest.suffix != ".gba" or (args.rom and args.rom.resolve() == dest):
                raise ValueError("choose a separate .gba output file under build/")
            edits = {}
            if args.files or args.root or not (args.scene or args.course or args.missions or args.wanted):
                edits = workspace.edits(args.root or workspace.DEFAULT, args.files)
            if args.wanted:
                if args.wanted.resolve() == dest.with_suffix(".json"):
                    raise ValueError("Wanted input collides with report")
                changes = wanted.edits(json.loads(args.wanted.read_text()))
                common = changes.keys() & edits.keys()
                if common:
                    raise ValueError(f"Wanted and source edits both change procedure {min(common)}")
                edits.update(changes)
            scenes = {}
            for path in args.scene:
                scene = json.loads(path.read_text())
                if path.resolve() == dest.with_suffix(".json") or scene["id"] in scenes:
                    raise ValueError("duplicate scene or input collides with report")
                scenes[scene["id"]] = scene
            rom = args.rom.read_bytes() if args.rom else None
            image, report = project.rebuild(edits, rom, layout=args.layout, allow_new=args.allow_new,
                                            free_start=args.free_start, save_signature_utc=args.save_signature_utc)
            if args.save_signature_utc != project.structure.U33J_SIGNATURE_UTC:
                print("Warning: this image requires a separate save. Existing U33J main saves will fail validation.")
            if scenes:
                layout = "redirect" if args.layout == "redirect" else "auto"
                image, extra = director.rebuild(scenes, image, layout=layout, script_report=report)
                report["director"] = extra
                report["ranges"].extend(extra["ranges"])
                report["ranges"].sort(key=lambda r: r["start"] < project.FREE)
                if extra["freeUsed"]:
                    report["freeUsed"] = extra["freeStart"] + extra["freeUsed"] - report["freeStart"]
            if args.missions:
                if args.missions.resolve() == dest.with_suffix(".json"):
                    raise ValueError("mission input collides with report")
                image, extra = missions.rebuild(json.loads(args.missions.read_text()), image)
                report["missions"] = extra
                report["ranges"].extend(extra["ranges"])
            if args.course:
                records = {}
                for path in args.course:
                    source = json.loads(path.read_text())
                    if path.resolve() == dest.with_suffix(".json") or source["id"] in records:
                        raise ValueError("duplicate course or input collides with report")
                    records[source["id"]] = source
                free = (report["freeStart"] + report["freeUsed"] + 3) & ~3
                layout = "redirect" if args.layout == "redirect" else "auto"
                image, extra = courses.rebuild(records, image, layout=layout, free_start=free)
                report["courses"] = extra
                report["ranges"].extend(extra["ranges"])
                report["ranges"].sort(key=lambda r: r["start"] < project.FREE)
                if extra["freeUsed"]:
                    report["freeUsed"] = free + extra["freeUsed"] - report["freeStart"]
                for key, notes in extra["warnings"].items():
                    for warning in notes:
                        print(f"Course {key}  {warning}")
            workspace.save(dest, image)
            workspace.save(dest.with_suffix(".json"), workspace.json_bytes(report))
            tables = " and mission tables" if args.missions else ""
            if args.course:
                tables += " and 1 course" if len(args.course) == 1 else f" and {len(args.course)} courses"
            print(f"{dest.name} ({report['layout']}) with {len(edits)} GCL and {len(scenes)} scene edits{tables}, "
                  f"{report['freeUsed']:,} bytes allocated in the tail")
            for span in report["ranges"]:
                print(f"  {span['start']:08X}..{span['end']:08X}  {span['what']}")
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()

"""Open, edit and rebuild the fan translation of Boktai 3."""
import argparse
import json
from pathlib import Path

from . import project as p, strings


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", type=Path, default=p.DEFAULT, help="Local source folder (default build/english)")
    sub = parser.add_subparsers(dest="command", required=True)
    extract = sub.add_parser("extract", help="recover strings, translations, artwork and C modules")
    extract.add_argument("patch", type=Path, help="path to latest_translation.ips")
    build = sub.add_parser("build", help="link selected components into a new IPS")
    build.add_argument("-o", "--output", type=Path, help="output IPS (default project/english.ips)")
    build.add_argument("--rom", type=Path, help="also save a local image")
    build.add_argument("--archive", action="store_true", help="keep the 43-byte original hook instead of compiling C")
    build.add_argument("--revised", action="store_true",
                       help="apply the reviewed text changes, pause labels and on-screen button hints")
    build.add_argument("--only", nargs="+", choices=list(p.LAYER_IMAGES), help="include specific components")
    build.add_argument("--edits", type=Path, help="optional JSON list of text replacements")
    view = sub.add_parser("show", help="compare Japanese with a current English line")
    view.add_argument("id", type=int, nargs="+")
    args = parser.parse_args()
    try:
        if args.command == "extract":
            report = p.extract(args.patch, args.project)
        elif args.command == "show":
            stock = p.load_rom()
            rows = strings.load(args.project)
            for key in args.id:
                print(key, strings.read(stock, key).text, rows[key].text, sep="\n")
            return
        else:
            edits = strings.edits_from_file(args.edits) if args.edits else {}
            report = p.write_patch(args.project, args.output or args.project / "english.ips",
                                   rom=args.rom, archive=args.archive, layers=args.only, edits=edits,
                                   revised=args.revised)
    except (OSError, ValueError, KeyError, TypeError) as e:
        parser.error(str(e))
    print(json.dumps(report, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()

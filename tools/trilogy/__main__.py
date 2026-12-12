"""Inspect script and actor tables in local GBA images and single-image ZIPs."""
import argparse
from pathlib import Path

from . import layout
from ..assets.registry_time import utc


def summary(data):
    code, revision = layout.identity(data)
    actors = layout.registry(data)
    bank = layout.scripts(data)
    print(f"{code} rev {revision:<3}  {layout.ROM + actors.at:08X}  {utc(actors.stamp)}  "
          f"{layout.ROM + bank.image:08X}  {utc(bank.stamp)}  {len(actors.handlers):4}  "
          f"{len(bank.units)-1:5}  {bank.text_count:5}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    subs = parser.add_subparsers(dest="action", required=True)
    scan = subs.add_parser("scan", help="compare the actor registry and script image")
    scan.add_argument("images", type=Path, nargs="+")
    args = parser.parse_args()
    try:
        if args.action == "scan":
            print("Game          After end marker (inferred UTC)   Script header (UTC)             Keys  Procs  Texts")
            for path in args.images:
                summary(layout.read(path))
    except (OSError, ValueError, KeyError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()

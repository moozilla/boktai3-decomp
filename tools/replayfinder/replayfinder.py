"""Offline reverse lookup and suite planning for Boktai 3. Never executes a recipe."""
import argparse
import base64
import gzip
import json
from pathlib import Path
import re
import subprocess
import sys

from catalog import build

HERE = Path(__file__).resolve().parent


def options():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root', type=Path, default=HERE.parents[1], help='repository root')
    p.add_argument('--digest', type=Path, help='optional baseline portcov --digest JSON')
    p.add_argument('--snapshot', type=Path, help='use a previously built offline HTML snapshot instead')
    sub = p.add_subparsers(dest='action', required=True)
    html = sub.add_parser('build', help='generate one self-contained HTML file')
    html.add_argument('output', type=Path)
    for cmd, desc in [('find', 'rank scenarios for one symbol or address'),
                      ('search', 'search names, units, files and RAM references'),
                      ('plan', 'cover symbols or source files with a suite'),
                      ('together', 'intersect runs, optional first-entry order and exclusions'),
                      ('export', 'emit archived recipe or flight recorder movie'),
                      ('compare', 'check an exported plan against a new portcov digest')]:
        c = sub.add_parser(cmd, help=desc)
        if cmd != 'export':
            c.add_argument('--json', action='store_true')
        if cmd in ('find', 'search'):
            c.add_argument('query')
            c.add_argument('--limit', type=int, default=12)
        if cmd == 'find':
            c.add_argument('--sort', choices=['trust','first','length'], default='trust')
            c.add_argument('--recipe', help='inspect a particular hit')
        if cmd == 'together':
            c.add_argument('--avoid', action='append', default=[], help='exclude runs entering these symbols')
            c.add_argument('--ordered', action='store_true', help='strictly increasing measured first ticks')
            c.add_argument('--limit', type=int, default=12)
        if cmd in ('plan', 'together'):
            c.add_argument('targets', nargs='*')
            c.add_argument('--list', type=Path, help='target list, git diff --name-only or unified diff file')
            c.add_argument('--policy', choices=['ledger','paired','linked','entry'], default='paired' if cmd == 'plan' else 'entry')
            c.add_argument('--play', action='store_true', help='restrict to ordinary play')
            c.add_argument('--timed', action='store_true', help='require measured first ticks')
            c.add_argument('--clean', action='store_true', help='exclude stub stall/desync flags')
        if cmd == 'plan':
            c.add_argument('--objective', choices=['runs','polls'], default='polls')
            c.add_argument('--budget', type=int, default=0, help='poll limit, 0 for no limit')
        if cmd == 'export':
            c.add_argument('recipe')
            c.add_argument('--recorder', action='store_true')
        if cmd == 'compare':
            c.add_argument('manifest', type=Path)
            c.add_argument('result', type=Path)
    a = p.parse_args()
    if a.snapshot and a.digest:
        p.error('A snapshot already fixes the digest. Rebuild to change it.')
    if getattr(a, 'budget', 0) < 0 or getattr(a, 'limit', 1) < 1:
        p.error('Use a positive limit and nonnegative budget.')
    return a


def generate(payload, output):
    def source(file):
        return (HERE / file).read_text(encoding='utf8')
    packed = gzip.compress(payload, compresslevel=6, mtime=0)
    html = source('template.html').replace('/*STYLE*/', source('app.css')).replace(
        '/*ENGINE*/', source('engine.js')).replace('/*APP*/', source('app.js')).replace(
        '/*DATA*/', base64.b64encode(packed).decode('ascii'))
    if output.is_symlink() or (output.exists() and not output.is_file()):
        raise ValueError('Choose a regular file for the Replayfinder page')
    if output.exists():
        with output.open('rb') as previous:
            if b'<title>Replayfinder ' not in previous.read(1024):
                raise ValueError('Refusing to replace an unrelated file')
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(html, encoding='utf8')


def main():
    a = options()
    if a.snapshot:
        match = re.search(rb'<script id="catalog" type="application/octet-stream">([A-Za-z0-9+/=]+)</script>',
                          a.snapshot.read_bytes())
        if not match:
            raise ValueError('Missing snapshot catalog')
        payload = gzip.decompress(base64.b64decode(match[1], validate=True))
    else:
        payload = json.dumps(build(a.root.resolve(), a.digest), separators=(',', ':')).encode()
    # The shared engine validates imported measurements and ledger witnesses
    # before a build can overwrite the last working offline page.
    result = subprocess.run(['node', str(HERE / 'cli.js'), json.dumps(vars(a), default=str)],
                            input=payload)
    if a.action == 'build' and result.returncode == 0:
        generate(payload, a.output)
        print(f'{a.output.name} • {a.output.stat().st_size:,} bytes')
    return result.returncode


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (ValueError, KeyError, OSError) as error:
        sys.exit(f'replayfinder: {error}')

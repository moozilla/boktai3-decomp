#!/usr/bin/env python3
"""Rebuild the browser port after an edit to a few game C files, in about a second.

port/build_game.py takes 18 s even when nothing changed: 2 s to hash 5,991 units,
11 s for the whole-program ABI pass, 3 s of setup, 0.3 s to link. Only the ABI pass
needs every unit, and only for facts that a body edit does not change (who defines
what, call signatures, code addresses, synthetic addresses of static code). The full
build saves those facts (build/port/game/hot-context.pickle). This builder compiles
just the edited units against them (stage 1 and 2 of build_game.py for one unit),
optimizes them (stage 3) and relinks every cached object with --import-memory, so
the running page can instantiate the result on the game's existing memory
(port/web/worker.js, hot swap).

The edits never touch src/: each edited file is compiled from text in memory, and its
intermediate files go under build/port/hot/VERSION/. A result reports whether the
new module can take over the running game's memory (port/core/wasm_layout.py):
data, BSS, globals and the function-pointer table must be identical, so a change to
a struct, a global or a string literal is refused as "needs a full reload".

    python3 port/hot_build.py src/player/movement/Player_GetMovementSpeed.c EDITED.c
"""
import hashlib
import json
import os
import pickle
from pathlib import Path
import re
import subprocess
import sys
import threading
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'port'))
sys.path.insert(0, str(ROOT / 'port/core'))
import build_game  # noqa: E402
import abi  # noqa: E402
import wasm_layout  # noqa: E402
from link_slice import find_linker  # noqa: E402

GAME = ROOT / 'build/port/game'
HOT = ROOT / 'build/port/hot'
VERSION = re.compile(r'[0-9a-f]{16}')
KEEP = 24  # built versions kept on disk (each is one 6 MB module plus a few unit files)


class NeedsFullBuild(ValueError):
    """The edit changes something other units or the memory layout depend on."""


class HotBuilder:
    def __init__(self):
        self._lock = threading.Lock()
        self._context = None
        self._stamp = None

    def context(self):
        """The whole-program view of the last full build, reloaded when that build changes."""
        path = GAME / 'hot-context.pickle'
        wasm = GAME / 'game.wasm'
        if not path.is_file() or not wasm.is_file():
            raise NeedsFullBuild('Prepare the game first (port/build_game.py)')
        stamp = (path.stat().st_mtime_ns, wasm.stat().st_mtime_ns)
        if stamp != self._stamp:
            t0 = time.monotonic()
            with path.open('rb') as stream:
                context = pickle.load(stream)
            base = wasm.read_bytes()
            if hashlib.sha256(base).hexdigest() != context['wasm_sha256']:
                raise NeedsFullBuild('build/port/game/game.wasm is newer than its hot-reload context: '
                                     'run port/build_game.py once')
            context['base'] = base
            context['index'] = {name: i for i, (name, _game) in enumerate(context['units'])}
            context['game'] = dict(context['units'])
            context['load_seconds'] = time.monotonic() - t0
            self._context, self._stamp = context, stamp
        return self._context

    def build(self, edits):
        """edits: {repo-relative C path under src/: full source text}. Returns a record with
        the module path, its version (a content hash), stage timings and layout verdict."""
        with self._lock:
            return self._build(dict(sorted(edits.items())))

    def version(self, ctx, edits):
        tools = [hashlib.sha256(Path(m.__file__).read_bytes()).hexdigest() for m in (sys.modules[__name__], wasm_layout)]
        return hashlib.sha256(json.dumps([ctx['wasm_sha256'], tools, dict(sorted(edits.items()))]).encode()).hexdigest()[:16]

    def _build(self, edits):
        timings = {}
        t0 = time.monotonic()
        ctx = self.context()
        timings['context'] = round(time.monotonic() - t0, 3)
        for name in edits:
            if ctx['game'].get(name) is not True or not name.startswith('src/'):
                raise ValueError(f'{name} is not a game C file of this build')
        version = self.version(ctx, edits)
        public = version if edits else 'base'
        out = HOT / version
        wasm = out / 'game.wasm'
        record_path = out / 'build.json'
        if wasm.is_file() and record_path.is_file():
            record = json.loads(record_path.read_text())
            record['version'] = public
            record['cached'] = True
            os.utime(out)  # recently used: prune() keeps it
            record['timings'] = {'total': round(time.monotonic() - t0, 3)}
            return record
        out.mkdir(parents=True, exist_ok=True)
        for name, source in edits.items():
            kept = out / 'edits' / name
            kept.parent.mkdir(parents=True, exist_ok=True)
            kept.write_text(source)
        whole = build_game.WholeProgram(**{**ctx['whole'], 'synthetic': dict(ctx['whole']['synthetic'])})
        objects = list(ctx['objects'])
        abi_dir = GAME / 'abi'
        changed = {}
        compile_seconds = {'ir': 0.0, 'abi': 0.0, 'wasm': 0.0}
        for name, source in edits.items():
            index = ctx['index'][name]
            t = time.monotonic()
            ll = out / 'ir' / (name + '.ll')
            prepared = out / 'prepared' / name
            ll.parent.mkdir(parents=True, exist_ok=True)
            prepared.parent.mkdir(parents=True, exist_ok=True)
            error = build_game.emit_ir(ctx['cc'], ctx['flags'], name, source, prepared, ll, ctx['address_map'])
            if error:
                raise ValueError('The C does not compile:\n' + error)
            text = ll.read_text()
            compile_seconds['ir'] += time.monotonic() - t
            t = time.monotonic()
            changed[name] = check_signatures(whole, name, text)
            text, extra, entries, padded, failed, _counts = build_game.rewrite_unit(
                whole, name, True, index, text, None)
            if padded:
                raise ValueError('Calls pass fewer arguments than the callee takes:\n  ' + '\n  '.join(padded))
            owned = {fn for fn, owner in whole.owner.items() if owner == name}
            base_entries = sorted(e for e in ctx['table']
                                  if e[1].startswith(f'__icall.{index}.') or e[1][len('__icall.'):] in owned)
            if sorted(entries) != base_entries:
                raise NeedsFullBuild(f'{name}: its code addresses changed (a function was added, removed '
                                     'or made static); the code-address table needs a full rebuild')
            trace = {('base', i): None for i in range(ctx['trace_before'][name])}
            text = build_game.add_hooks(text, whole.addresses, whole.owner, name, whole.original_units, trace, False)
            text = build_game.finish_unit(text, extra)
            compile_seconds['abi'] += time.monotonic() - t
            t = time.monotonic()
            rewritten = out / 'abi' / (name + '.ll')
            rewritten.parent.mkdir(parents=True, exist_ok=True)
            rewritten.write_text(text)
            obj = rewritten.with_suffix('.o')
            r = subprocess.run([ctx['cc'], '--target=wasm32', '-O2', '-Wno-override-module', '-c',
                                str(rewritten), '-o', str(obj)], text=True, capture_output=True)
            if r.returncode:
                raise ValueError('The rewritten IR does not compile:\n' + r.stderr[-2000:])
            compile_seconds['wasm'] += time.monotonic() - t
            base_obj = str(abi_dir / (name + '.o'))
            objects[objects.index(base_obj)] = str(obj)
        timings.update({'compile_c_to_ir': round(compile_seconds['ir'], 3),
                        'abi_rewrite': round(compile_seconds['abi'], 3),
                        'compile_ir_to_wasm': round(compile_seconds['wasm'], 3)})
        t = time.monotonic()
        link = list(ctx['link'])
        link.insert(link.index('--export-memory'), '--import-memory')
        rsp = out / 'link.rsp'
        link_map = out / 'link.map'
        rsp.write_text('\n'.join([*link, *objects, '-Map=' + str(link_map), '-o', str(wasm)]) + '\n')
        r = subprocess.run([find_linker(), '@' + str(rsp)], text=True, capture_output=True)
        if r.returncode:
            raise ValueError('Link failed:\n' + r.stderr[-2000:])
        timings['link'] = round(time.monotonic() - t, 3)
        t = time.monotonic()
        layout = wasm_layout.data_symbols(link_map.read_text())
        link_map.unlink()
        (out / 'layout.json').write_text(json.dumps(layout) + '\n')
        data = wasm.read_bytes()
        reasons = wasm_layout.differences(ctx['base'], data)
        if edits:
            # The data section holds only initialized bytes. A BSS variable added or resized
            # shifts every later one while the sections stay byte-identical, so compare
            # each data and BSS symbol's address and size with the unedited relink.
            base = self._build({})
            reasons += wasm_layout.layout_differences(
                json.loads((ROOT / base['wasm']).with_name('layout.json').read_text()), layout)
        # With imported memory wasm-ld adds a start function that zeroes BSS and
        # writes the data segments; hot-swap.mjs puts the live bytes back.
        if wasm_layout.start_function(data) not in (None, '__wasm_init_memory'):
            reasons.append('the module has a start function')
        timings['layout_check'] = round(time.monotonic() - t, 3)
        timings['total'] = round(time.monotonic() - t0, 3)
        record = {'version': public, 'wasm': str(wasm.relative_to(ROOT)), 'bytes': len(data),
                  'files': list(edits), 'functions': sorted(f for c in changed.values() for f in c['functions']),
                  'compatible': not reasons, 'reasons': reasons, 'timings': timings, 'cached': False}
        record_path.write_text(json.dumps(record, indent=1) + '\n')
        prune(version)
        return record


def edits_of(version):
    """The edited sources a built version was made from ({} for the unedited game)."""
    if version == 'base':
        return {}
    if not VERSION.fullmatch(version):
        raise ValueError('Unknown code version')
    record = HOT / version / 'build.json'
    if not record.is_file():
        raise ValueError('That code version is no longer on disk. Apply the edit again.')
    files = json.loads(record.read_text())['files']
    return {name: (HOT / version / 'edits' / name).read_text() for name in files}


def signature(sig):
    return (sig.ret, tuple(map(tuple, sig.params)), sig.varargs, sig.cc, sig.ret_signed)


def check_signatures(whole, name, text):
    """Refuse edits that change what other units were compiled against."""
    defs, _decls, internals = abi.scan_module(text)
    functions = set()
    for fn, sig in defs.items():
        owner = whole.owner.get(fn)
        if owner is None:
            raise NeedsFullBuild(f'{fn} is a new external function; other units were not built with it')
        if owner != name:
            if owner.startswith('port/'):
                continue  # the port replaces this definition (build_game.py "replaced")
            raise NeedsFullBuild(f'{fn} is already defined in {owner}')
        if fn not in whole.defs_global or signature(sig) != signature(whole.defs_global[fn]):
            raise NeedsFullBuild(f'{fn} changed its signature; its callers need a full rebuild')
        functions.add(fn)
    missing = sorted(fn for fn, owner in whole.owner.items() if owner == name and fn not in defs)
    if missing:
        raise NeedsFullBuild('removed functions need a full rebuild: ' + ', '.join(missing[:5]))
    return {'functions': functions | set(internals)}


def prune(keep):
    if not HOT.is_dir():
        return
    versions = sorted((p for p in HOT.iterdir() if p.is_dir() and p.name != keep and VERSION.fullmatch(p.name)),
                      key=lambda p: p.stat().st_mtime, reverse=True)
    for old in versions[KEEP - 1:]:
        for path in sorted(old.rglob('*'), key=lambda p: len(p.parts), reverse=True):
            path.rmdir() if path.is_dir() else path.unlink()
        old.rmdir()


def serve():
    """Builds for one Studio, one JSON line in ({"edits": {...}}) and one out
    ({"record": ...} or {"error": text, "full": bool}). A process of its own keeps the
    build off the Studio's interpreter lock, which its startup indexing holds for a
    while (a build there took 9 s instead of 0.6 s)."""
    builder = HotBuilder()
    for line in sys.stdin:
        try:
            reply = {'record': builder.build(json.loads(line)['edits'])}
        except NeedsFullBuild as exc:
            reply = {'error': str(exc), 'full': True}
        except (ValueError, KeyError, TypeError, OSError) as exc:
            reply = {'error': str(exc), 'full': False}
        print(json.dumps(reply), flush=True)


def main():
    import argparse
    if sys.argv[1:] == ['--serve']:
        return serve()
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', help='a src/ C file of the game')
    ap.add_argument('edited', type=Path, help='the edited copy to build in its place')
    args = ap.parse_args()
    try:
        record = HotBuilder().build({args.unit: args.edited.read_text()})
    except ValueError as exc:
        sys.exit(str(exc))
    print(json.dumps(record, indent=1))


if __name__ == '__main__':
    main()

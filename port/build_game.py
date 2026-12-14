#!/usr/bin/env python3
"""Build the full game for the browser: every game C unit plus the port runtime,
linked into build/port/game/game.wasm (no ROM bytes inside; the page loads
baserom.gba at run time).

Stages (cached by content hash under build/port/game/):
  1. prepare + clang -emit-llvm, bind GBA data addresses, route volatile MMIO
  2. whole-program ABI pass (port/core/abi.py): call signatures, code pointers
  3. compile the rewritten IR, generate the code-address table, link with LLD
"""
import argparse
import concurrent.futures
import csv
import hashlib
import json
import os
from pathlib import Path
import pickle
import re
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
LLVM = Path('/opt/homebrew/opt/llvm/bin')
sys.path.insert(0, str(ROOT / 'port/core'))
sys.path.insert(0, str(ROOT / 'tools'))
from source_layout import source_paths
import header_cache
from prepare import prepare_headers, prepare_source  # noqa: E402
from addresses import read_addresses, bind_ir  # noqa: E402
from mmio import instrument_mmio  # noqa: E402
from align import gba_align  # noqa: E402
from armops import arm_arith, arm_float  # noqa: E402
from link_slice import find_linker  # noqa: E402
import abi  # noqa: E402
import block_coverage  # noqa: E402

OUT = ROOT / 'build/port/game'
# Port runtime. "game" marks units whose indirect calls take GBA code addresses.
PORT_UNITS = {
    'port/core/memory.c': False, 'port/core/timing.c': False, 'port/core/bus.c': False,
    'port/core/devices.c': False, 'port/core/video.c': False, 'port/core/callback.c': True,
    'port/core/veneers.c': False, 'port/game/icall.c': False, 'port/game/game.c': False,
    'port/game/m4a_seq.c': True, 'port/game/libgcc.c': True, 'port/ppu/ppu.c': False,
    'port/hw/bios.c': False, 'port/hw/bios_runtime.c': False, 'port/hw/cartridge.c': False,
    'port/hw/devices.c': False, 'port/hw/mixer.c': True, 'port/hw/psg.c': False,
    'port/game/hooks.c': False,
}
# Port C functions standing in for ROM assembly without a symbol in the ELF
# (MP2K jump-table targets, see port/game/m4a_seq.c). Thumb code words.
PORT_CODE = {
    'SoundMainBTM': 0x0822F5ED, 'RealClearChain': 0x0822F605, 'ply_fine': 0x0822F625,
    'ply_goto': 0x0822F69D, 'ply_patt': 0x0822F6BD, 'ply_pend': 0x0822F6D9,
    'ply_rept': 0x0822F6ED, 'ply_prio': 0x0822F71D, 'ply_tempo': 0x0822F729,
    'ply_keysh': 0x0822F73D, 'ply_voice': 0x0822F751, 'ply_vol': 0x0822F781,
    'ply_pan': 0x0822F795, 'ply_bend': 0x0822F7A9, 'ply_bendr': 0x0822F7BD,
    'ply_lfodl': 0x0822F7D1, 'ply_modt': 0x0822F7DD, 'ply_tune': 0x0822F7F5,
    'ply_port': 0x0822F809,
}
# Interrupt handlers whose interrupt the port replays from a recorded schedule and that the
# ROM shows taking their own interrupt while they run (IntrMain lets them nest). The CPU takes an
# interrupt between two instructions; for the handler's own result what matters is how many of
# its data accesses came before. Each gets a preemption point at entry and after every data
# access (port/game/game.c port_preempt_point, movie "solarIrqs" "nested"). The other solar
# functions the schedule syncs at take the interrupt too, outside any handler call (depth 0).
PREEMPTIBLE = {'Solar_OnTimerInterrupt', 'Solar_InitTimer', 'Solar_ShutdownTimer', 'Solar_Enable',
               'Solar_Disable', 'Solar_StartMeasurement', 'Solar_StopMeasurement', 'Solar_GetMeasurement',
               'Solar_IsEnabled', 'Solar_GetMeasurementPhase', 'Solar_GetInterruptCounter'}
# Units the recorder build leaves alone: its own runtime, the agent hooks (their ring
# is not game memory), the picture processor (reads game memory, writes only its own).
RECORD_SKIP = {'tools/recorder/rec_rt.c', 'port/hw/psg.c', 'port/game/hooks.c', 'port/ppu/ppu.c', 'port/game/code_table'}
EXPORTS = ['port_trace_map', 'port_memory_init', 'port_load_rom', 'port_game_run', 'port_game_set_solar',
           'port_game_attach_bike_lobby_peer', 'port_game_attach_bike_race_peer',
           'port_game_attach_distribution_peer', 'port_game_attach_rfu_adapter',
           'port_game_attach_rfu_crossover', 'port_game_attach_rfu_crossover_fruit',
           'port_game_attach_rfu_crossover_signal_loss',
           'port_game_attach_rfu_crossover_recovery',
           'port_game_attach_rfu_crossover_request_error',
           'port_game_attach_rfu_crossover_wrong_serial',
           'port_game_attach_rfu_crossover_oversize_status',
           'port_game_set_rtc_fault',
           'port_game_reset_pending', 'port_game_resume', 'port_game_continue',
           'port_game_set_time', 'port_frame_count', 'port_game_save_stage', 'port_game_save_dirty',
           'port_game_save_data', 'port_game_save_size', 'port_video_set_enabled', 'port_video_set_rgb888',
           'port_bios_latch', 'port_bios_latch_changes',
           # recorded lag VBlanks and solar interrupts (port/game/game.c, movies "vblanks", "solarIrqs")
           'port_lag_schedule', 'port_lag_stats', 'port_solar_schedule', 'port_solar_playback', 'port_solar_stats', 'port_solar_deltas', 'port_solar_trace',
           # agent harness (port/agent/): hooks, calls into the game, C snippets
           'port_hook_state', 'port_hook_flags', 'port_hook_ring', 'port_hook_sample', 'port_icall', 'port_code_known',
           'port_bus_load_i8', 'port_bus_load_i16', 'port_bus_load_i32', 'port_bus_load_ptr',
           'port_bus_store_i8', 'port_bus_store_i16', 'port_bus_store_i32', 'port_bus_store_ptr',
           # snapshots (port/agent/session.mjs): the live shadow stack and the data's end
           '__stack_pointer', '__heap_base']


def game_sources():
    return source_paths(ROOT)



def source_patches(directory, units):
    """Read one-source unified diffs supplied for the generated port build."""
    result = {}
    for patch in sorted(directory.glob('*.patch')):
        data = patch.read_bytes()
        old = re.findall(rb'^--- a/(\S+)$', data, re.M)
        new = re.findall(rb'^\+\+\+ b/(\S+)$', data, re.M)
        if len(old) != 1 or old != new or old[0].decode() not in units:
            raise ValueError(f'{patch}: expected a patch to one existing game source')
        result.setdefault(old[0].decode(), []).append(data)
    if not result:
        raise ValueError(f'{directory}: no source patches found')
    return result


def code_addresses():
    """Function name -> the code word the ROM build uses (Thumb bit set)."""
    out = subprocess.run(['arm-none-eabi-readelf', '-sW', str(ROOT / 'build/boktai3.elf')],
                         text=True, capture_output=True, check=True).stdout
    result = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) < 8 or parts[1] == '00000000' or not re.fullmatch(r'[0-9a-f]{8}', parts[1]):
            continue
        value = int(parts[1], 16)
        # Linker-script code labels (e.g. MPlayMain = gUnk_0822F820 + 1) are
        # NOTYPE; a Thumb bit in ROM marks them as code.
        if parts[3] == 'FUNC' or (parts[3] == 'NOTYPE' and parts[4] == 'GLOBAL' and
                                  value & 1 and 0x08000000 <= value < 0x0a000000):
            result.setdefault(parts[7], value)
    # A worker checkout can inherit an exact ELF from before a source rename.
    # Keep its local function labels, but take public names and modes from the
    # current symbol manifest so callbacks resolve under both names.
    with (ROOT / 'symbols/functions.csv').open() as stream:
        for row in csv.DictReader(stream):
            result[row['name']] = int(row['addr'], 16) | (row['mode'] == 'thumb')
    for name, value in PORT_CODE.items():
        if result.get(name, value) != value:
            sys.exit(f'PORT_CODE {name} disagrees with the ELF')
        result[name] = value
    # Worktrees can start from an ELF compiled before the latest naming pass.
    # Current names are authoritative for source definitions and ROM callbacks.
    with (ROOT / 'symbols/functions.csv').open(newline='') as source:
        canonical = list(csv.DictReader(source))
    for row in canonical:
        address = int(row['addr'], 16)
        result[row['name']] = address | int(row['mode'] == 'thumb')
    with (ROOT / 'PROGRESS.json').open() as source:
        progress = json.load(source)
    modes = {value & ~1: value & 1 for value in result.values()}
    for category in progress['categories']:
        for unit in category['units']:
            for name, addr, *details in unit['functions']:
                address = int(addr, 16)
                code_word = address | modes.get(address, 1)
                result.setdefault(name, code_word)
                if len(details) > 4:
                    result.setdefault(details[4], code_word)
    # The agent's name() reports the last name listed at an address: keep the
    # symbols/functions.csv name last, after ELF labels and subsystem aliases.
    for row in canonical:
        result[row['name']] = result.pop(row['name'])
    return result


def run(cmd):
    return subprocess.run(cmd, text=True, capture_output=True)


def emit_ir(cc, flags, name, source, prepared, ll, address_map, deps=None):
    """Stage 1 for one unit: prepare the C (port/core/prepare.py), emit unoptimized IR,
    bind GBA data addresses and route volatile MMIO. Returns an error text or None."""
    prepared.write_text('#line 1 "' + name + '"\n' + prepare_source(ROOT / name, 'wasm32', source))
    r = run([cc, *flags, *(['-MD', '-MT', 'unit', '-MF', deps] if deps else []),
             '-S', '-emit-llvm', str(prepared), '-o', str(ll)])
    if r.returncode:
        return r.stderr[-2000:]
    text, _resolved, _unresolved = bind_ir(ll.read_text(), address_map)
    if name.startswith('src/'):
        text, _metrics = instrument_mmio(text)
    ll.write_text(text)
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('-j', '--jobs', type=int, default=os.cpu_count() or 4)
    ap.add_argument('--cc', default=str(LLVM / 'clang') if (LLVM / 'clang').exists() else 'clang')
    ap.add_argument('--force', action='store_true')
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument('--trace', action='store_true',
                    help='record each GBA function\'s first call (build/port/game-trace/)')
    mode.add_argument('--record', action='store_true',
                    help='flight recorder build: -g, every memory access and block instrumented '
                         '(tools/recorder/, build/port/game-rec/)')
    mode.add_argument('--watch', metavar='FUNC[,FUNC]',
                    help='log these functions\' first three arguments at every entry (build/port/game-watch/)')
    mode.add_argument('--wild-scan', action='store_true',
                      help='record game loads and stores through BIOS, unmapped or misaligned addresses '
                           '(port/game/wild.c, build/port/game-wild/)')
    mode.add_argument('--stub', action='store_true',
                      help='mutation-test build: any one hooked function can be replaced at run time by a stub '
                           'that returns at once (port/game/stub.c, tools/portcov/stubtest.py, build/port/game-stub/)')
    mode.add_argument('--blocks', action='store_true',
                      help='record addressable LLVM blocks (build/port/game/game-blocks.wasm)')
    ap.add_argument('--source-patches', type=Path, metavar='DIR',
                    help='apply temporary unified diffs to generated game sources only')
    args = ap.parse_args()
    os.chdir(ROOT)
    global OUT
    if args.trace:
        OUT = ROOT / 'build/port/game-trace'
    elif args.watch:
        OUT = ROOT / 'build/port/game-watch'
    elif args.wild_scan:
        OUT = ROOT / 'build/port/game-wild'
        PORT_UNITS['port/game/wild.c'] = False
        EXPORTS.extend(['port_wild_sites', 'port_wild_hits'])
    elif args.stub:
        OUT = ROOT / 'build/port/game-stub'
        PORT_UNITS['port/game/stub.c'] = False
        EXPORTS.extend(['port_stub_arm', 'port_stub_hits'])
    elif args.record:
        OUT = ROOT / 'build/port/game-rec'
        PORT_UNITS['tools/recorder/rec_rt.c'] = False
        EXPORTS.extend(['rec_state', 'rec_static_units', '__heap_base', '__data_end'])
    if not (ROOT / 'build/boktai3.elf').exists():
        sys.exit('build/boktai3.elf is missing: run make (or tools/worktree.sh --here) first')
    OUT.mkdir(parents=True, exist_ok=True)
    headers = OUT / 'include'
    prepare_headers(ROOT, headers, 'wasm32')
    # This private include mirror must not resurrect a deleted header.
    for generated in headers.rglob('*.h'):
        if not (ROOT / 'include' / generated.relative_to(headers)).is_file():
            generated.unlink()
    # Stage 1 emits unoptimized IR (-disable-llvm-passes keeps -O2's attributes):
    # the hooks go in before inlining, so inlined copies keep them; stage 3 optimizes.
    flags = ['--target=wasm32', '-ffreestanding', '-std=gnu89', '-O2', '-Xclang', '-disable-llvm-passes',
             '-funsigned-char', '-fno-strict-aliasing',
             # Address 0 is memory on the GBA (the BIOS, read as open bus: core/memory.c).
             # The original loads through NULL in rare paths (Path_GetPointData of a route
             # id past the room's table); without this, clang treats such a load as
             # unreachable and hoists the other branch's load (the definition past the
             # table) instead of reading address 0.
             '-fno-delete-null-pointer-checks',
             # GBA addresses wrap at 32 bits: a member of a pointer near FFFFFFFF is at a
             # low address (the BIOS, where stores are dropped). wasm adds a load's constant
             # offset without wrapping and traps past 4 GiB, so the offset must be added to
             # the pointer first (ProximityVolume_TranslateBounds on a Crow's route FFFFFFFF).
             '-fwrapv-pointer',
             '-fwrapv', '-fno-builtin', '-Wno-everything', '-DUBFIX', '-Iport/include', '-Iport/core',
             '-Iport/game', '-Iport/hw', '-I' + str(headers), '-iquote', '.',
             '-include', 'port/core/compat.h']
    if args.trace:
        flags.append('-fno-inline')
    if args.record:
        flags.append('-g')
    search = ('.', 'port/include', 'port/core', 'port/game', 'port/hw', headers)
    includes = header_cache.Headers(ROOT, search, forced=('port/core/compat.h',))
    hasher = hashlib.sha256(Path(header_cache.__file__).read_bytes())
    for helper in ('prepare.py', 'returns.py', 'addresses.py', 'mmio.py'):
        hasher.update((ROOT / 'port/core' / helper).read_bytes())
    address_map = read_addresses(ROOT)
    hasher.update(json.dumps(address_map, sort_keys=True).encode())
    hasher.update(subprocess.check_output([args.cc, '--version']) + repr(flags).encode())
    context = hasher.digest()

    units = [(str(p.relative_to(ROOT)), True) for p in game_sources()]
    overlays = source_patches(args.source_patches, {name for name, _ in units}) if args.source_patches else {}
    # agbcc's soft-float doubles keep the high word first (the FPA layout), so the port can't
    # read a double table from the ROM image: the libm units define theirs in C (compiled native).
    rom_doubles = sorted({m for p in game_sources()
                          for m in re.findall(r'extern const double (\w+)\s*\[', p.read_text())})
    if rom_doubles:
        sys.exit('double tables read from the ROM (FPA word order; define them in their C unit): '
                 + ', '.join(rom_doubles))
    units += list(PORT_UNITS.items())

    def stage1(item):
        name, _game = item
        src = ROOT / name
        ll = OUT / 'ir' / (name + '.ll')
        stamp = ll.with_suffix('.key')
        patches = overlays.get(name, [])
        source = src.read_bytes()
        prepared = OUT / 'prepared' / name
        # A patch can add dependencies outside the tracked file. Compile those
        # few overlays every time. Quote search begins beside the prepared C.
        inputs = None if patches else includes.inputs(prepared, source)
        key = includes.key(inputs, context)
        if key and not args.force and ll.exists() and stamp.exists() and stamp.read_text() == key:
            return name, None
        stamp.unlink(missing_ok=True)
        ll.parent.mkdir(parents=True, exist_ok=True)
        prepared.parent.mkdir(parents=True, exist_ok=True)
        # Pending diffs are against the tracked source. Apply them before
        # prepare_source rewrites declarations or lifts prototypes.
        for patch in patches:
            prepared.write_bytes(source)
            result = subprocess.run(['patch', '-s', '-t', '-N', '-F', '0',
                                     '-r', '-', '-o', '-', str(prepared)],
                                    input=patch, capture_output=True)
            if result.returncode:
                raise RuntimeError(f'{name}: source patch failed\n{result.stderr.decode()}'
                                   f'{result.stdout.decode()}')
            source = result.stdout
        with tempfile.NamedTemporaryFile() as deps:
            error = emit_ir(args.cc, flags, name, source.decode(), prepared, ll, address_map, deps.name)
            if not includes.verified(inputs, deps.name):
                key = 'uncached'
        if error:
            return name, error
        stamp.write_text(key)
        return name, None

    t0 = time.monotonic()
    failures = []
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for i, (name, err) in enumerate(pool.map(stage1, units), 1):
            if err:
                failures.append(name)
                print('FAIL', name, '\n  ' + '\n  '.join(l for l in err.splitlines() if 'error:' in l), flush=True)
            if i % 2000 == 0:
                print(f'  stage 1: {i}/{len(units)}', flush=True)
    if failures:
        sys.exit(f'{len(failures)} units failed to compile')
    print(f'stage 1 (C -> IR): {len(units)} units, {time.monotonic() - t0:.0f}s', flush=True)

    # Whole-program view: external definitions; port definitions replace game ones.
    t0 = time.monotonic()
    texts = {name: (OUT / 'ir' / (name + '.ll')).read_text() for name, _ in units}
    defs_global, owner = {}, {}
    replaced = {}
    for name, _ in units:
        defs, _decls, _internals = abi.scan_module(texts[name])
        for fn, sig in defs.items():
            if fn in owner:
                port, game = (name, owner[fn]) if name.startswith('port/') else (owner[fn], name)
                if not port.startswith('port/'):
                    sys.exit(f'{fn} defined in both {owner[fn]} and {name}')
                replaced.setdefault(game, set()).add(fn)
                owner[fn] = port
                defs_global[fn] = defs[fn] if name == port else defs_global[fn]
            else:
                owner[fn] = name
                defs_global[fn] = sig
    addresses = code_addresses()
    # ROM symbols sharing an address are one function (#define aliases in C,
    # ram.ld aliases); resolve references to the defined name.
    by_address = {}
    for fn in defs_global:
        if fn in addresses:
            by_address.setdefault(addresses[fn] & ~1, fn)
    aliases = {}
    for fn, address in addresses.items():
        target = by_address.get(address & ~1)
        if target and fn != target and fn not in defs_global:
            aliases[fn] = target
    synthetic = {}
    table = []  # (address, adapter symbol)
    rewritten = {}
    adapter_failures = []
    padded_report = []
    block_ranges = []
    block_count = 0
    align_count = 0
    shift_count = division_count = conversion_count = 0
    wild_sites = [] if args.wild_scan else None
    trace_entries = {}
    unit_digests = {}
    progress = json.loads((ROOT / 'PROGRESS.json').read_text())
    original_units = {
        int(row[1], 16): progress['files'][row[5]]
        for category in progress['categories'] for unit in category['units']
        for row in unit['functions'] if row[5] >= 0
    }
    whole = WholeProgram(defs_global, owner, replaced, addresses, aliases, synthetic, original_units)
    trace_before = {}
    for index, (name, game) in enumerate(units):
        trace_before[name] = len(trace_entries)
        text, extra, entries, padded, failed, counts = rewrite_unit(
            whole, name, game, index, texts[name], wild_sites)
        padded_report.extend(padded)
        adapter_failures.extend(failed)
        table.extend(entries)
        shift_count += counts[0]
        division_count += counts[1]
        conversion_count += counts[2]
        align_count += counts[3]
        unit_digests[name] = ir_digests(text + ''.join(extra))
        if args.trace and name.startswith('src/'):
            text = add_trace(text, addresses)
        if name.startswith(('src/', 'port/')) and name not in UNHOOKED:
            text = add_hooks(text, addresses, owner, name, original_units, trace_entries, name in overlays,
                             stub=args.stub and name.startswith('src/'))
            if args.blocks and name.startswith('src/') and name not in overlays:
                text, ranges, block_count = block_coverage.instrument(text, addresses, owner, name, block_count)
                block_ranges.extend(ranges)
        if args.watch and name.startswith('src/'):
            text = add_watch(text, set(args.watch.split(',')), addresses)
        rewritten[name] = finish_unit(text, extra)
    (OUT / 'padded_calls.txt').write_text('\n'.join(padded_report) + '\n')
    if padded_report:
        sys.exit('calls passing fewer arguments than the callee takes (they read leftover registers on '
                 'the GBA; state the value in src/, plainly or under UBFIX, see port/README.md):\n  ' +
                 '\n  '.join(padded_report))
    if adapter_failures:
        print('no adapter (aggregate signature):', ', '.join(sorted(adapter_failures)[:20]))
    table.sort()
    lines = ['target triple = "wasm32"']
    lines += [f'declare hidden i64 @"{s}"(' + ', '.join(['i32'] * abi.CANON_SLOTS) + ')' for _, s in table]
    entries = ', '.join(f'{{ i32, ptr }} {{ i32 {a}, ptr @"{s}" }}' for a, s in table)
    lines.append(f'@port_code_table = hidden constant [{len(table)} x {{ i32, ptr }}] [{entries}]')
    lines.append(f'@port_code_count = hidden constant i32 {len(table)}')
    rewritten['port/game/code_table'] = '\n'.join(lines) + '\n'
    if wild_sites is not None:
        if len(wild_sites) >= 200000:
            sys.exit('wild scan: more sites than port/game/wild.c records')
        (OUT / 'wild_sites.json').write_text(json.dumps(wild_sites))
    print(f'stage 2 (ABI pass): {len(table)} code addresses, '
          f'{sum(len(v) for v in replaced.values())} game functions replaced by port code, '
          f'{align_count} game accesses GBA-aligned or BIOS-store checked, '
          f'{shift_count} variable shifts, {division_count} divisions and {conversion_count} float-to-unsigned '
          f'conversions given ARM results, '
          f'{time.monotonic() - t0:.0f}s', flush=True)

    order = list(rewritten)
    if args.record:
        sys.path.insert(0, str(ROOT / 'tools/recorder'))
        import instrument
        (OUT / 'rec').mkdir(parents=True, exist_ok=True)
        (OUT / 'rec' / 'units.json').write_text(json.dumps(order))
        record_key = (ROOT / 'tools/recorder/instrument.py').read_bytes()

    abi_dir = OUT / ('abi-blocks' if args.blocks else 'abi')
    def stage3(name):
        text = rewritten[name]
        if args.record:
            text = record_unit(name, text)
            if text is None:
                return name, 'instrumentation failed (see ' + str(OUT / 'rec') + ')'
        ll = abi_dir / (name + '.ll')
        obj = ll.with_suffix('.o')
        key = hashlib.sha256(text.encode()).hexdigest()
        stamp = ll.with_suffix('.key')
        if not args.force and obj.exists() and stamp.exists() and stamp.read_text() == key:
            return name, None
        ll.parent.mkdir(parents=True, exist_ok=True)
        ll.write_text(text)
        r = run([args.cc, '--target=wasm32', '-O2', *(['-fno-inline'] if args.trace else []),
                 '-Wno-override-module', '-c', str(ll), '-o', str(obj)])
        if r.returncode:
            return name, r.stderr[-3000:]
        stamp.write_text(key)
        return name, None

    def record_unit(name, text):
        # Recorder build: SSA-promote locals, then instrument (tools/recorder/instrument.py).
        # Only the facts are kept beside stage 3's own copy of the IR (disk space).
        if name in RECORD_SKIP or 'define ' not in text:
            return text
        base = OUT / 'rec' / name
        key = hashlib.sha256(text.encode() + record_key).hexdigest()
        facts, stamp = base.with_suffix('.facts.json'), base.with_suffix('.rec.key')
        cached = OUT / 'abi' / (name + '.ll')
        if not args.force and cached.exists() and facts.exists() and stamp.exists() and stamp.read_text() == key:
            return cached.read_text()
        base.parent.mkdir(parents=True, exist_ok=True)
        src, promoted = base.with_suffix('.abi.ll'), base.with_suffix('.sroa.ll')
        src.write_text(text)
        r = run([str(LLVM / 'opt'), '-passes=sroa', '-S', str(src), '-o', str(promoted)])
        src.unlink()
        if r.returncode:
            base.with_suffix('.err').write_text(r.stderr)
            return None
        out, info = instrument.instrument(promoted.read_text(), order.index(name), name)
        promoted.unlink()
        instrument.write_facts(facts, info)
        stamp.write_text(key)
        return out

    t0 = time.monotonic()
    failures = []
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for name, err in pool.map(stage3, list(rewritten)):
            if err:
                failures.append(name)
                print('FAIL', name, '\n', err, flush=True)
                if len(failures) > 10:
                    break
    if failures:
        sys.exit(f'{len(failures)} rewritten units failed to compile')
    print(f'stage 3 (IR -> wasm objects): {time.monotonic() - t0:.0f}s', flush=True)

    objects = [str(abi_dir / (n + '.o')) for n in rewritten]
    wasm = OUT / ('game-blocks.wasm' if args.blocks else 'game.wasm')
    # The whole 32-bit space (4 GiB): a wild GBA address that the original reads
    # (a pointer loaded through null, notes/ledger-rebuild_2026-12-06.md) reads
    # zero instead of trapping. Untouched pages cost no resident memory.
    cmd = ['--no-entry', '--gc-sections', '--export-memory',
           '--initial-memory=4294967296', '--max-memory=4294967296',
           '-z', 'stack-size=4194304', '--stack-first', '--error-limit=0',
           *[f'--export={e}' for e in EXPORTS], *objects, '-o', str(wasm)]
    rsp = abi_dir / 'link.rsp'
    rsp.write_text('\n'.join(cmd) + '\n')
    r = run([find_linker(), '@' + str(rsp)])
    link_log = OUT / ('link-blocks.log' if args.blocks else 'link.log')
    link_log.write_text(r.stdout + r.stderr)
    undefined = sorted(set(re.findall(r'undefined symbol: (\S+)', r.stderr)))
    mismatches = sorted(set(re.findall(r'function signature mismatch: (\S+)', r.stderr)))
    print(f'link: {"OK" if r.returncode == 0 else "FAILED"}; {len(undefined)} undefined, '
          f'{len(mismatches)} signature mismatches (see {link_log})')
    if undefined:
        print('  undefined:', ' '.join(undefined[:40]))
    if mismatches:
        print('  mismatched:', ' '.join(mismatches[:40]))
    if r.returncode == 0:
        trace_file = OUT / ('trace-blocks.json' if args.blocks else 'trace.json')
        trace_file.write_text(json.dumps({
            'wasm_sha256': hashlib.sha256(wasm.read_bytes()).hexdigest(),
            'entries': [trace_entries[k] for k in sorted(trace_entries)],
            # [code, data] digests of each unit's IR before instrumentation, and of
            # everything else that shapes the module (the ledger's reuse key).
            'units': unit_digests,
            'module': hashlib.sha256(json.dumps([
                rewritten['port/game/code_table'], cmd[:-2 - len(objects)],
                *(hashlib.sha256(p.read_bytes()).hexdigest()
                  for p in [Path(__file__), *sorted((ROOT / 'port/core').glob('*.py'))]),
                str(Path(args.cc).resolve()), str(Path(find_linker()).resolve())]).encode()).hexdigest(),
        }) + '\n')
        if args.blocks:
            (OUT / 'blocks.json').write_text(json.dumps({
                'base': block_coverage.BASE, 'count': block_count, 'ranges': block_ranges,
            }) + '\n')
        plain = not (args.trace or args.record or args.watch or args.wild_scan or args.stub or args.blocks)
        if plain and not overlays:
            # port/hot_build.py rebuilds one edited unit against this whole-program view.
            with (OUT / 'hot-context.pickle').open('wb') as stream:
                pickle.dump({'wasm_sha256': hashlib.sha256(wasm.read_bytes()).hexdigest(),
                             'whole': vars(whole), 'units': units, 'trace_before': trace_before,
                             'flags': flags, 'cc': args.cc, 'address_map': address_map,
                             'table': table, 'link': cmd[:-2 - len(objects)], 'objects': objects,
                             'headers': str(headers)}, stream)
        imports = check_imports(wasm)
        print('imports:', ', '.join(imports))
        print(f'{wasm}: {wasm.stat().st_size // 1024} KiB')
    return r.returncode


UNHOOKED = {'port/game/hooks.c', 'port/game/icall.c'}


class WholeProgram:
    """What stage 2 knows about every unit at once. port/hot_build.py keeps a copy
    (pickled beside the build) to rewrite one edited unit without the other 5,990."""

    def __init__(self, defs_global, owner, replaced, addresses, aliases, synthetic, original_units):
        self.defs_global, self.owner, self.replaced = defs_global, owner, replaced
        self.addresses, self.aliases, self.synthetic = addresses, aliases, synthetic
        self.original_units = original_units


def rewrite_unit(whole, name, game, index, text, wild_sites):
    """Stage 2 for one unit: the ABI rewrite, its code-table adapters and the ARM
    arithmetic and alignment passes. Returns (text, adapter code, code-table entries,
    padded-call reports, functions without an adapter, (shifts, divisions,
    conversions, aligned accesses))."""
    defs_global, addresses, synthetic = whole.defs_global, whole.addresses, whole.synthetic
    if whole.aliases:
        text = apply_aliases(text, whole.aliases)
    # Sorted: set order follows the string hash seed, and the declarations it appends
    # enter the unit's digest and the wasm (notes/ledger14_2026-12-09.md).
    for fn in sorted(whole.replaced.get(name, ())):
        text = re.sub(r'^(define [^\n]*?)@' + re.escape(fn) + r'\(',
                      lambda m: m[1] + '@' + fn + '.__replaced_by_port(', text, flags=re.M)
        if not re.search(r'^declare [^\n]*@' + re.escape(fn) + r'\(', text, re.M):
            text += abi.render_declare(fn, defs_global[fn]) + '\n'
    text, values, internals, padded, _, _ = abi.rewrite_module(
        text, defs_global, addresses, index, game, synthetic)
    padded = [f'{name}: {callee} called with {given} of {wanted} arguments' for callee, given, wanted in padded]
    extra, entries, failed = [], [], []
    defs, _decls, _ = abi.scan_module(text)
    for fn, sig in defs.items():
        if fn.endswith('.__replaced_by_port') or fn not in addresses or whole.owner.get(fn) != name:
            continue
        symbol = '__icall.' + fn
        code = abi.adapter(fn, sig, symbol)
        if code is None:
            failed.append(fn)
            continue
        extra.append(code)
        entries.append((addresses[fn] & ~1, symbol))
    for fn in internals:
        key = (index, fn)
        if key in synthetic:
            symbol = f'__icall.{index}.{fn}'
            code = abi.adapter(fn, internals[fn], symbol)
            if code is None:
                failed.append(fn)
                continue
            extra.append(code)
            entries.append((synthetic[key], symbol))
    counts = (0, 0, 0, 0)
    if name.startswith('src/'):
        # ARM7 register shifts and the ROM's libgcc division (core/armops.py).
        text, shifts, divisions = arm_arith(text)
        text, conversions = arm_float(text)
        text, aligned = gba_align(text, wild_sites, name)
        text = add_preempt(text, PREEMPTIBLE)
        counts = (shifts, divisions, conversions, aligned)
    return text, extra, entries, padded, failed, counts


def finish_unit(text, extra):
    text = text + ''.join(extra)
    if '@port_regs' in text and not re.search(r'^@port_regs\b', text, re.M):
        text += abi.PORT_REGS_DECL + '\n'
    return text


IR_PATH_LINES = ('; ModuleID = ', 'source_filename = ')


def ir_digests(text):
    """SHA-256 of a unit's function definitions and of the rest (globals, declarations).

    Units compile separately (no LTO), so a function's code depends only on its
    unit's definitions; the rest can be read by any unit and is module-wide.
    The module header names the prepared source by its absolute path (`; ModuleID`,
    `source_filename`); it does not shape the code, and keying on it made every reuse
    record of one checkout miss in another (notes/ledger14_2026-12-09.md).
    """
    code, data = hashlib.sha256(), hashlib.sha256()
    inside = False
    for line in text.splitlines(keepends=True):
        if not inside and line.startswith(IR_PATH_LINES):
            continue
        inside = inside or line.startswith('define ')
        (code if inside else data).update(line.encode())
        if inside and line.startswith('}'):
            inside = False
    return [code.hexdigest(), data.hexdigest()]


_HOOK_ARG = {'ptr': 'ptrtoint ptr {v} to i32', 'i8': 'zext i8 {v} to i32', 'i16': 'zext i16 {v} to i32',
             'i1': 'zext i1 {v} to i32', 'i64': 'trunc i64 {v} to i32', 'float': 'bitcast float {v} to i32',
             'double': 'fptosi double {v} to i32'}


_STUB_ZERO = {'ptr': 'null', 'float': '0.0', 'double': '0.0'}


def stub_wrapper(line, symbol, address, params):
    """The stub build's entry for one hooked function (port/game/stub.c).

    The original body is renamed `SYMBOL.__stub_orig` (internal) and SYMBOL becomes a
    wrapper with the same signature. Unarmed, it calls the body; armed for this address
    (port_stub_arm), it returns at once: mode 1 returns zero, mode 2 the first argument
    when its type is the return type, else 1 (integers) or zero. Inlined copies keep the
    test, since the wrapper is what callers and the code table name. Returns the renamed
    define line and the wrapper, or None for a variadic function (it cannot forward)."""
    if params and params[-1].strip() == '...':
        return None
    prefix = line.split('@', 1)[0]
    words = prefix.split()
    ret = words[-1]
    head = prefix.replace(' hidden ', ' ').replace(' dso_local ', ' ')
    renamed = head.replace('define ', 'define internal ', 1) + line[len(prefix):].replace(
        f'@{symbol}(', f'@{symbol}.__stub_orig(', 1)
    # The wrapper takes no attribute group: the body's may say noreturn.
    signature = re.sub(r'\)[^()]*\{$', ') {', line)
    call_attrs = ' '.join(w for w in words[1:-1] if w in ('zeroext', 'signext', 'noundef'))
    args = ', '.join(params)
    call = f'call {call_attrs + " " if call_attrs else ""}{ret} @{symbol}.__stub_orig({args})'
    body = [signature,
            f'  %__stub_mode = call i32 @port_stub_enter(i32 {address})',
            '  %__stub_on = icmp ne i32 %__stub_mode, 0',
            '  br i1 %__stub_on, label %__stub, label %__run',
            '__run:']
    if ret == 'void':
        body += [f'  {call}', '  ret void', '__stub:', '  ret void', '}']
    else:
        zero = _STUB_ZERO.get(ret, '0')
        first = params[0].split() if params else []
        alt = first[-1] if first and first[0] == ret else ('1' if ret.startswith('i') else zero)
        body += [f'  %__stub_result = {call}', f'  ret {ret} %__stub_result', '__stub:',
                 '  %__stub_two = icmp eq i32 %__stub_mode, 2',
                 f'  %__stub_value = select i1 %__stub_two, {ret} {alt}, {ret} {zero}',
                 f'  ret {ret} %__stub_value', '}']
    return renamed, '\n'.join(body)


def add_hooks(text, addresses, owner, unit, original_units, trace_entries, patched, stub=False):
    """port_hook_enter(address, r0..r3) at entry, port_hook_exit(address, r0)
    before every return, in each function with a GBA address (port/game/hooks.c).
    With `stub`, each such function also gets a run-time stub switch (stub_wrapper)."""
    out = []
    current = None
    n = 0
    has_replacements = False
    wrappers = []

    def as_i32(kind, value):
        nonlocal n
        if kind == 'i32':
            return value
        if kind not in _HOOK_ARG:
            return '0'
        n += 1
        out.append(f'  %__hook{n} = ' + _HOOK_ARG[kind].format(v=value))
        return f'%__hook{n}'

    for line in text.splitlines():
        if line.startswith('define '):
            out.append(line)
            m = re.match(r'define [^@]*@([-\w.$]+)\((.*)\)[^(]*\{$', line)
            current = None
            if m and m[1] in addresses and owner.get(m[1]) == unit and ' internal ' not in line.split('@')[0] + ' ':
                symbol = m[1]
                word = addresses[symbol]
                current = word & ~1
                if stub:
                    wrapped = stub_wrapper(line, symbol, current, abi.split_top(m[2]) if m[2].strip() else [])
                    if wrapped:
                        out[-1] = wrapped[0]
                        wrappers.append(wrapped[1])
                original = original_units.get(current) == unit and not patched
                # Coverage IDs are distinct from the addresses used for the debugger.
                # Some shims and original C definitions share a debugger address.
                trace = current if original else 0x083F0000 + 2 * len(trace_entries)
                if trace in trace_entries or trace >= 0x08400000:
                    raise ValueError(f'duplicate or out-of-range trace ID: {symbol} in {unit}')
                trace_entries[trace] = dict(trace=trace, rom=current, thumb=bool(word & 1),
                                            source=unit, symbol=symbol, original=original)
                values = []
                for param in (abi.split_top(m[2]) if m[2].strip() else []):
                    words = param.split()
                    if words and words[-1].startswith('%'):
                        values.append(as_i32(words[0], words[-1]))
                values = (values + ['0'] * 4)[:4]
                target, extra = 'port_hook_enter', ''
                if not original:
                    has_replacements = True
                    target, extra = 'port_hook_enter_replacement', f'i32 {trace}, '
                out.append(f'  call void @{target}(i32 {current}, {extra}' +
                           ', '.join(f'i32 {v}' for v in values) + ')')
            continue
        if line == '}':
            current = None
        elif current is not None:
            m = re.match(r'\s+ret (void|\S+) ?(.*)$', line)
            if m:
                # a -g build attaches metadata (", !dbg !N") after the value
                value = '0' if m[1] == 'void' else as_i32(m[1], re.sub(r',\s*!.*$', '', m[2]).strip())
                out.append(f'  call void @port_hook_exit(i32 {current}, i32 {value})')
        out.append(line)
    if has_replacements:
        out.append('declare void @port_hook_enter_replacement(i32, i32, i32, i32, i32, i32)')
    if wrappers:
        out.extend(wrappers)
        out.append('declare i32 @port_stub_enter(i32)')
    return ('\n'.join(out) + '\ndeclare void @port_hook_enter(i32, i32, i32, i32, i32)\n'
            'declare void @port_hook_exit(i32, i32)\n')


_PREEMPT_ACCESS = re.compile(
    r'\s+(?:%[-\w.$]+ = load (?:volatile )?[^,]+, ptr (?P<load>.+?)'
    r'|store (?:volatile )?\S+ [^,]+, ptr (?P<store>.+?)'
    r'|(?:%[-\w.$]+ = )?call \S+ @port_bus_(?:load|store)_\w+\(ptr (?P<bus>inttoptr \(i32 -?\d+ to ptr\)|%[-\w.$]+)[,)].*?)'
    r'(?:, align \d+)?(?:, !.*)?$')


def add_preempt(text, names):
    """port_preempt_point(0) at the entry of each named function and port_preempt_point(address)
    after each of its data accesses (loads and stores not to its own locals, and bus calls).
    The calls also keep the optimizer from reusing a load across them or moving a store past
    them, so the accesses stay in source order, as agbcc emits them for these handlers."""
    out = []
    current = False
    locals_ = set()
    n = 0
    used = False
    for line in text.splitlines():
        out.append(line)
        if line.startswith('define '):
            m = re.match(r'define [^@]*@([-\w.$]+)\(', line)
            current = bool(m and m[1] in names)
            locals_ = set()
            if current:
                out.append('  call void @port_preempt_point(i32 0)')
                used = True
            continue
        if line == '}':
            current = False
            continue
        if not current:
            continue
        m = re.match(r'\s+(%[-\w.$]+) = alloca ', line)
        if m:
            locals_.add(m[1])
            continue
        m = _PREEMPT_ACCESS.match(line)
        if not m:
            continue
        pointer = (m['load'] or m['store'] or m['bus']).strip()
        if pointer in locals_:
            continue
        constant = re.fullmatch(r'inttoptr \(i32 (-?\d+) to ptr\)', pointer)
        if constant:
            value = constant[1]
        else:
            n += 1
            out.append(f'  %__preempt{n} = ptrtoint ptr {pointer} to i32')
            value = f'%__preempt{n}'
        out.append(f'  call void @port_preempt_point(i32 {value})')
    if not used:
        return text
    return '\n'.join(out) + '\ndeclare void @port_preempt_point(i32)\n'


def add_watch(text, names, addresses):
    """Call port_watch(address, a0, a1, a2) at the entry of each named function."""
    out = []
    used = False
    for line in text.splitlines():
        out.append(line)
        m = re.match(r'define [^@]*@([-\w.$]+)\((.*)\)[^(]*\{$', line)
        if not m or m[1] not in names:
            continue
        values = []
        for param in abi.split_top(m[2]) if m[2].strip() else []:
            words = param.split()
            kind, reg = words[0], words[-1]
            if kind == 'ptr':
                out.append(f'  %__watch{len(values)} = ptrtoint ptr {reg} to i32')
                values.append(f'%__watch{len(values)}')
            elif kind in ('i8', 'i16'):
                out.append(f'  %__watch{len(values)} = zext {kind} {reg} to i32')
                values.append(f'%__watch{len(values)}')
            elif kind == 'i32':
                values.append(reg)
        values = (values + ['0', '0', '0'])[:3]
        address = addresses.get(m[1], 0) & ~1
        out.append(f'  call void @port_watch(i32 {address}, ' + ', '.join(f'i32 {v}' for v in values) + ')')
        used = True
    return '\n'.join(out) + ('\ndeclare void @port_watch(i32, i32, i32, i32)\n' if used else '\n')


def add_trace(text, addresses):
    out = []
    for line in text.splitlines():
        out.append(line)
        m = re.match(r'define [^@]*@([-\w.$]+)\(', line)
        if m and m[1] in addresses and 'internal' not in line.split('@')[0]:
            out.append(f'  call void @port_trace(i32 {addresses[m[1]] & ~1})')
    return '\n'.join(out) + '\ndeclare void @port_trace(i32)\n'


def apply_aliases(text, aliases):
    names = set(re.findall(r'^declare [^\n]*?@([-\w.$]+)\(', text, re.M)) & set(aliases)
    if not names:
        return text
    defined = set(re.findall(r'^declare [^\n]*?@([-\w.$]+)\(', text, re.M))
    out = []
    for line in text.splitlines():
        if line.startswith('declare '):
            m = re.search(r'@([-\w.$]+)\(', line)
            if m and m[1] in names:
                if aliases[m[1]] in defined:
                    continue  # already declared under its defined name
                defined.add(aliases[m[1]])
        out.append(re.sub(r'@([-\w.$]+)(?![-\w.$])', lambda m: '@' + aliases[m[1]] if m[1] in names else m[0], line))
    return '\n'.join(out) + '\n'


def check_imports(path):
    data = path.read_bytes()
    names = []
    i = 8
    def leb(i):
        result = shift = 0
        while True:
            b = data[i]; i += 1
            result |= (b & 0x7f) << shift; shift += 7
            if not b & 0x80:
                return result, i
    while i < len(data):
        sid = data[i]; size, j = leb(i + 1)
        if sid == 2:
            count, k = leb(j)
            for _ in range(count):
                n, k = leb(k); mod = data[k:k + n].decode(); k += n
                n, k = leb(k); field = data[k:k + n].decode(); k += n
                kind = data[k]; k += 1
                if kind == 0:
                    _, k = leb(k)
                else:
                    raise RuntimeError('unexpected import kind')
                names.append(mod + '.' + field)
            break
        i = j + size
    return names


if __name__ == '__main__':
    sys.exit(main())

"""Check the two compressed map streams on the falling-object reference path."""

import struct

import cutscene_steps as script
import dead_code

MAP = 0xC091
MAP_KEYS = {0x3334, 0x5524}  # 3334's compressed bytes include a window into 5524.
DIRECT_MAP_OPTIONS = {0x7806: 'Bg_LoadMapFromScript', 0xCFD2: 'PaletteFade_CreateFromScript'}
PILE_DRIVER = 0xCBB0
FIXED_ID_LOADS = {'NumericOverlay_Initialize', 'StatusScreen_Initialize'}
REVIEWED_DYNAMIC_LOADS = FIXED_ID_LOADS | {
    'BgGfx_LoadMapCached', 'Bg_LoadMapFromScript', 'PaletteFade_SetupBackground', 'PileDriver_InitBackground',
}


class MapOptions(script.Audit):
    def __init__(self):
        super().__init__()
        self.ids = {}

    def command(self, ins, env, proc):
        key = script.target_key(ins)
        if key in DIRECT_MAP_OPTIONS or key == PILE_DRIVER:
            option = ins.option('b')
            value = self.value(option[0], env, proc, ins.address, False) if option else script.constant(0)
            self.ids.setdefault((proc, ins.address, key), set()).add(value)
        super().command(ins, env, proc)


def option_failures(procedures, bindings):
    failures, owners = [], {}
    checked = DIRECT_MAP_OPTIONS | {PILE_DRIVER: 'PileDriver_Create'}
    for key, handler in checked.items():
        if bindings.get(key) != handler:
            failures.append(f'map registry {key:04X}: expected {handler}, got {bindings.get(key)}')
    for proc, block in procedures.items():
        for ins, option, position, operand in script.packet_operands(block):
            if option is not None or position != 0 or operand is not ins.args[0]:
                continue
            key = script.target_key(ins)
            if key in checked:
                owners[proc] = block
            if ins.code in (dead_code.COMMAND, dead_code.CHARA) and key is None:
                failures.append(f'{script.location(proc, ins.address)}: computed map registry key')
    audit = MapOptions()
    for proc, block in owners.items():
        audit.block(block, {}, proc)
    for (proc, address, key), values in audit.ids.items():
        for value in values:
            if key == PILE_DRIVER:
                unsafe = value.lo < 0 or value.hi > 5
            else:
                value = script.cast(value, 16, unsigned=True)
                unsafe = any(value.within(map_id, map_id) for map_id in MAP_KEYS)
            if unsafe:
                failures.append(f'{script.location(proc, address)}: map source {key:04X} '
                                f'has -b {script.values_text(value)}')
    return failures


def native_reader_failures(code, rom, names):
    failures = []
    caller = 'ScriptProc_Start'
    for lookup in ('Script_LookupArchive', 'Script_LookupResource'):
        if dead_code._callers(code, lookup) != {caller}:
            failures.append(f'{lookup}: new archive lookup path')
    # A direct call is a separate input to the two-argument lookup. The fact
    # tracker gives conservative register values at each call, including joins.
    readers = {name: code[name] for name in sorted(dead_code._callers(code, caller))}
    types = [row for row in dead_code.field_accesses(readers, 0, 0, (caller,), argument='r0')
             if row[2] == 'call']
    ids = [row for row in dead_code.field_accesses(readers, 0, 0, (caller,), argument='r1')
           if row[2] == 'call']
    if [(row[0], row[1]) for row in types] != [(row[0], row[1]) for row in ids] or not readers:
        return failures + ['cannot pair types with map lookup ids']
    mapped = {row[0] for row in types}
    if mapped != set(readers):
        failures.append(f'unmodeled lookup readers: {sorted(set(readers) - mapped)}')
    for reader, lines in readers.items():
        if lines.count(f'bl {caller}') != sum(row[0] == reader for row in types):
            failures.append(f'{reader}: unmodeled resource lookup call sites')
    dynamic = set()
    for kind, name in zip(types, ids):
        reader, _, _, _, _, type_values = kind
        id_values = name[-1]
        if type_values is None:
            failures.append(f'{reader}: unknown archive type')
        elif MAP in type_values:
            if id_values is None:
                dynamic.add(reader)
            elif id_values & MAP_KEYS:
                failures.append(f'{reader}: direct use of compressed map {sorted(id_values & MAP_KEYS)}')
    if dynamic != REVIEWED_DYNAMIC_LOADS:
        failures.append(f'unexpected set of dynamic map readers: {sorted(dynamic ^ REVIEWED_DYNAMIC_LOADS)}')
    for name in FIXED_ID_LOADS:
        lines = code.get(name, ())
        stores = [i for i, line in enumerate(lines) if line == 'strh r0, [r6, #0x1c]']
        loads = [i for i, line in enumerate(lines) if line == 'ldrh r1, [r6, #0x1c]']
        if (len(stores) != 1 or len(loads) != 1 or stores[0] >= loads[0]
                or not lines[stores[0] - 1].endswith('=0x00005AF3') or lines[loads[0] + 1] != f'bl {caller}'):
            failures.append(f'{name}: cannot verify map id 5AF3')
    for name, a, key in [
            ('Bg_LoadMapFromScript', 'Bg_LoadMapFromScript', 0x7806),
            ('PaletteFade_SetupBackground', 'PaletteFade_CreateFromScript', 0xCFD2),
            ('PileDriver_InitBackground', 'PileDriver_Create', PILE_DRIVER)]:
        # These routes read script inputs in known constructors. Bind the
        # constructor to its registry row and to the reviewed native callers.
        address = names.get(a)
        rows = [loc + 4 for loc, k, callback in dead_code.registry_rows(rom)
                if k == key and callback & ~1 == address]
        if not rows or address is None or sorted(w for value in (address, address | 1)
                for w in dead_code._words(rom, value)) != rows:
            failures.append(f'{name}: unreviewed constructor address reference')
    for name, expected in {
        'Bg_LoadMapFromScript': set(),
        'PaletteFade_CreateFromScript': set(),
        'PaletteFade_InitFromScript': {'PaletteFade_CreateFromScript'},
        'PaletteFade_SetupBackground': {'PaletteFade_InitFromScript'},
        'PileDriver_Create': set(),
        'PileDriver_InitializeLifecycle': {'PileDriver_Create'},
        'PileDriver_InitializeInteraction': {'PileDriver_InitializeLifecycle'},
        'PileDriver_InitResourceConfiguration': {'PileDriver_InitializeInteraction'},
        'PileDriver_InitBackground': {'PileDriver_InitializeInteraction'},
    }.items():
        if dead_code._callers(code, name) != expected:
            failures.append(f'{name}: unexpected map loader callers')
    for name, callee in (('Bg_LoadMapFromScript', 'Script_GetKeywordValue'),
                         ('PaletteFade_InitFromScript', 'Script_SeekToKeyword'),
                         ('PileDriver_InitResourceConfiguration', 'Script_SeekToKeyword')):
        lines = code.get(name, ())
        read = lines.index(f'bl {callee}') if f'bl {callee}' in lines else 0
        if 'movs r0, #0x62' not in lines[max(0, read - 3):read]:
            failures.append(f'{name}: map source no longer reads the first -b operand')
    table = 0x08605A88
    if (set(struct.unpack_from('<6H', rom, table - script.ROM)) & MAP_KEYS
            or not any(line.endswith('=0x08605A88') for line in code.get('PileDriver_InitBackground', ()))):
        failures.append('pile driver map table changed')
    cached = code.get('BgGfx_LoadMapCached', ())
    if [line for line in cached if line.startswith(('bl ', 'blx '))] != [
            'bl ScriptProc_Start', 'bl LZ77UnCompWram']:
        failures.append('cached map loader changed its decoder calls')
    for name in (caller, 'Script_LookupArchive', 'Script_LookupResource'):
        address = names.get(name)
        if address is None or any(dead_code._words(rom, value) for value in (address, address | 1)):
            failures.append(f'{name}: unreviewed resource loader address reference')
    return failures


def exclusions(rom, entries, code, names):
    """Only exclude the compressed input; the decoded outputs remain closure roots."""
    import numpy as np

    spans = [(address, address + used, f'map entry {key:04X} (LZ77)')
             for kind, key, address, size, data, used in entries
             if kind == MAP and key in MAP_KEYS and data and data[4:8] == b'MP\0\0' and used <= size]
    if len(spans) != len(MAP_KEYS):
        return [], ['cannot identify both reviewed LZ77 map streams']
    kept, failures = dead_code.checked_exclusions(rom, spans)
    if sorted(kept) != sorted(spans):
        return [], failures + ['new aligned pointer into the reviewed compressed maps']
    procedures = script.Decoder(rom).image()
    bindings = script.native_bindings(rom, {address: name for name, address in names.items()})
    failures += option_failures(procedures, bindings)
    failures += native_reader_failures(code, rom, names)
    for proc, block in procedures.items():
        for ins, _, _, operand in script.packet_operands(block):
            if operand.kind in ('int', 'proc') and any(start <= operand.value < end for start, end, _ in spans):
                failures.append(f'{script.location(proc, ins.address)}: operand points into a compressed map')
    for _, _, address, _, data, _ in entries:
        if not data:
            continue
        for offset in range(4):
            words = np.frombuffer(data, dtype='<u4', count=max(0, (len(data) - offset) // 4),
                                  offset=min(offset, len(data)))
            for start, end, reason in spans:
                if np.any((start <= words) & (words < end)):
                    failures.append(f'decompressed entry {address:08X} refers into {reason}')
    return ([] if failures else spans), failures

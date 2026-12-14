"""Compare two linked game modules for a live code swap (port/hot_build.py).

A new module can take over a running game's linear memory only if everything
that lives in that memory is laid out the same way: the static data and BSS
(port runtime state, the code-address table), the wasm globals, and the
indirect-function table, whose slot numbers port C code keeps in memory as
function pointers. Code may differ freely.

    python3 port/core/wasm_layout.py OLD.wasm NEW.wasm
"""
import sys

SECTION_NAMES = {1: 'type', 2: 'import', 3: 'function', 4: 'table', 5: 'memory', 6: 'global',
                 7: 'export', 8: 'start', 9: 'element', 10: 'code', 11: 'data', 12: 'data count'}


def leb(data, i):
    result = shift = 0
    while True:
        b = data[i]
        i += 1
        result |= (b & 0x7f) << shift
        shift += 7
        if not b & 0x80:
            return result, i


def sections(data):
    """{id: bytes} for standard sections, {'name': bytes, ...} for custom ones."""
    if data[:4] != b'\0asm':
        raise ValueError('not a wasm module')
    out = {}
    i = 8
    while i < len(data):
        sid = data[i]
        size, j = leb(data, i + 1)
        body = data[j:j + size]
        if sid == 0:
            n, k = leb(body, 0)
            out[body[k:k + n].decode()] = body[k + n:]
        else:
            out[sid] = body
        i = j + size
    return out


def imported_functions(body):
    count, k = leb(body, 0)
    functions = 0
    for _ in range(count):
        for _part in range(2):
            n, k = leb(body, k)
            k += n
        kind = body[k]
        k += 1
        if kind == 0:
            _, k = leb(body, k)
            functions += 1
        elif kind == 1:  # table: reftype, limits
            k += 1
            flag = body[k]
            _, k = leb(body, k + 1)
            if flag & 1:
                _, k = leb(body, k)
        elif kind == 2:  # memory: limits
            flag = body[k]
            _, k = leb(body, k + 1)
            if flag & 1:
                _, k = leb(body, k)
        elif kind == 3:  # global: valtype, mutability
            k += 2
        else:
            raise ValueError('unknown import kind')
    return functions


def function_names(custom_name):
    """Function index -> name from the name section (subsection 1)."""
    names = {}
    i = 0
    while i < len(custom_name):
        sub = custom_name[i]
        size, j = leb(custom_name, i + 1)
        if sub == 1:
            count, k = leb(custom_name, j)
            for _ in range(count):
                index, k = leb(custom_name, k)
                n, k = leb(custom_name, k)
                names[index] = custom_name[k:k + n].decode()
                k += n
        i = j + size
    return names


def element_names(body, names):
    """The function names in table order, for the element segments wasm-ld writes
    (flags 0: an i32.const offset expression, then function indices)."""
    count, k = leb(body, 0)
    slots = []
    for _ in range(count):
        flags, k = leb(body, k)
        if flags != 0:
            raise ValueError(f'element segment kind {flags} is not handled')
        if body[k] != 0x41:
            raise ValueError('element offset is not i32.const')
        offset, k = leb(body, k + 1)
        if body[k] != 0x0b:
            raise ValueError('element offset is not a constant')
        k += 1
        n, k = leb(body, k)
        entries = []
        for _ in range(n):
            index, k = leb(body, k)
            entries.append(names.get(index, f'#{index}'))
        slots.append((offset, entries))
    return slots


def data_symbols(link_map):
    """[address, size, name] of every data, BSS and read-only symbol in a wasm-ld -Map
    listing (the lines with an address: code lines have '-' there)."""
    out = []
    for line in link_map.splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[0] != '-' and not parts[3].endswith(')'):
            try:
                out.append([int(parts[0], 16), int(parts[2], 16), parts[3]])
            except ValueError:
                continue
    return out


def layout_differences(old, new):
    """Reasons from two data_symbols lists: a variable that moved, grew or appeared."""
    if old == new:
        return []
    for a, b in zip(old, new):
        if a != b:
            return [f'data layout: {b[2]} at {b[0]:#x} ({b[1]} bytes) where {a[2]} was at {a[0]:#x} ({a[1]} bytes)']
    extra = (new if len(new) > len(old) else old)[min(len(old), len(new))]
    return [f'data layout: {extra[2]} added or removed']


def start_function(data):
    """The name of the module's start function, or None."""
    found = sections(data)
    if 8 not in found:
        return None
    index, _ = leb(found[8], 0)
    return function_names(found.get('name', b'')).get(index, f'#{index}')


def differences(old, new):
    """Reasons the new module cannot adopt the old one's memory (empty when it can)."""
    a, b = sections(old), sections(new)
    reasons = []
    for sid in (6, 11, 12):
        if a.get(sid) != b.get(sid):
            reasons.append(SECTION_NAMES[sid] + ' section')
    if 11 in a and 11 in b and a[11] != b[11]:
        reasons[-1] = f'data section (static data or BSS: {len(a[11])} vs {len(b[11])} bytes)'
    if a.get(4) != b.get(4):
        reasons.append('table size')
    try:
        ea = element_names(a.get(9, b'\0'), function_names(a.get('name', b'')))
        eb = element_names(b.get(9, b'\0'), function_names(b.get('name', b'')))
        if ea != eb:
            changed = [x for x, y in zip(ea[0][1] if ea else [], eb[0][1] if eb else []) if x != y][:3]
            reasons.append('function-pointer table' + (': ' + ', '.join(changed) if changed else ''))
    except ValueError as exc:
        reasons.append(str(exc))
    return reasons


if __name__ == '__main__':
    old, new = (open(p, 'rb').read() for p in sys.argv[1:3])
    found = differences(old, new)
    print('\n'.join(found) if found else 'compatible: only code differs')
    sys.exit(1 if found else 0)

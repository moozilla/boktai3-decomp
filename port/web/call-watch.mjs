// Record one call in the running port, including changes made by its
// children. The host never enters the game or writes to a game field here.
// The trace ring and hook state are the same ones used by port/agent/.
const CHANGE = 0xfffffffc;
const BANKS = [[0x02000000, 0x40000], [0x03000000, 0x8000], [0x04000000, 1024],
  [0x05000000, 1024], [0x06000000, 0x18000], [0x07000000, 1024]];
const RAM = ['EWRAM', 'IWRAM', 'I/O', 'Palette', 'VRAM', 'OAM'];
const HS = { tracing: 1, root: 3, inside: 4, count: 5, capacity: 6, overflow: 7 };

function readBanks(memory) {
  return BANKS.map(([start, n]) => new Uint8Array(memory.buffer, start, n).slice());
}
function word(bank, offset, size, signed) {
  let n = 0;
  for (let i = size - 1; i >= 0; --i) n = 256 * n + bank[offset + i];
  return signed && n >= 2 ** (size * 8 - 1) ? n - 2 ** (size * 8) : n;
}

// Map changed bytes back to C fields, starting with the function argument.
// An alias never earns a second row. Do not pick a union arm, interpret
// freed objects as new ones, or follow a pointer that changed in the call.
export function changes(g, before, after, fn, args) {
  const marked = before.map(b => new Uint8Array(b.length));
  const totals = {}, fields = [], runs = [];
  let bytes = 0, named = 0;
  for (const [bank, a] of before.entries()) {
    const b = after[bank];
    let total = 0;
    for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) {
      marked[bank][i] = 1;
      total++;
    }
    if (total) totals[RAM[bank]] = total;
    bytes += total;
  }
  if (!bytes) return { bytes, totals, fields, named, runs };
  let budget = 48000;
  function visit(t, path, address, depth = 0) {
    if (depth > 10 || --budget < 0 || named >= bytes || fields.length >= 128) return;
    const bank = (address >>> 24) - 2;
    if (bank < 0 || bank > 1 || !totals[RAM[bank]]) return;
    const offset = address - BANKS[bank][0];
    const size = g.sizeof(t), r = g.resolve(t);
    if (!Number.isInteger(size) || size < 1 || offset + size > BANKS[bank][1]) return;
    if (!marked[bank].subarray(offset, offset + size).includes(1)) return;
    if (r.k === 'struct') {
      for (const f of r.fields || []) {
        if (f.bits || /^(pad|reserved|unused)/i.test(f.name)) continue;
        visit(f.type, f.name ? path + '.' + f.name : path, address + f.off, depth + 1);
      }
    } else if (r.k === 'array') {
      const stride = g.sizeof(r.of);
      for (let i = 0; i < r.n && budget > 0 && fields.length < 128 && named < bytes; i++)
        visit(r.of, path + '[' + i + ']', address + stride * i, depth + 1);
    } else if (['int', 'enum', 'ptr'].includes(r.k) && [1, 2, 4].includes(size)) {
      const signed = r.k === 'enum' ? r.signed !== false : !!r.signed;
      const a = word(before[bank], offset, size, signed), b = word(after[bank], offset, size, signed);
      const field = { path, address, size, type: g.typeName(t), before: a, after: b };
      if (r.k === 'ptr' && g.resolve(r.to).k === 'fn') {
        if (a) field.from = g.name(a);
        if (b) field.to = g.name(b);
      }
      fields.push(field);
      for (let i = offset; i < offset + size; i++) {
        named += marked[bank][i];
        marked[bank][i] = 0;
      }
    }
  }
  function indirect(t, path, address) {
    const bank = (address >>> 24) - 2;
    if (bank < 0 || bank > 1) return;
    const off = address - BANKS[bank][0];
    if (off + 4 > BANKS[bank][1]) return;
    const a = word(before[bank], off, 4);
    if (a && a === word(after[bank], off, 4)) visit(t, path, a);
  }
  const globals = g.types.globals;
  const argType = g.types.params[fn];
  if (argType) visit(argType, 'arg0', args[0]);
  if (globals.gPlayers) indirect('struct Player', 'gPlayers[0]', globals.gPlayers.addr);
  for (const [name, { addr, type }] of Object.entries(globals)) {
    if (named >= bytes) break;
    visit(type, name, addr);
  }
  for (const [name, { addr, type }] of Object.entries(globals)) {
    if (named >= bytes) break;
    const ptr = g.resolve(type);
    if (ptr.k === 'ptr' && g.resolve(ptr.to).k === 'struct') indirect(ptr.to, name, addr);
  }
  // Preserve an explanation even for an untyped field. These are samples
  // of changes, not a memory export or a count of individual stores.
  for (const [bank, marks] of marked.entries()) {
    if (runs.length >= 16 || bytes === named) break;
    for (let i = 0; i < marks.length && runs.length < 16; i++) {
      if (!marks[i]) continue;
      const start = i;
      while (marks[i + 1] && i - start < 15) i++;
      runs.push({ address: BANKS[bank][0] + start, before: [...before[bank].subarray(start, i + 1)],
        after: [...after[bank].subarray(start, i + 1)] });
    }
  }
  return { bytes, totals, fields, named, runs };
}

export function children(g, ring, dropped = 0) {
  let depth = 0, count = 0, direct = 0, current;
  const ordinals = new Map(), calls = [];
  for (let i = 0; i + 5 < ring.length; i += 6) {
    const tag = ring[i];
    if (tag === 0xfffffffe || tag === CHANGE) continue;
    if (tag & 1) {
      if (depth === 0) break; // exit of the selected function
      if (!--depth && current) current.result = ring[i + 2];
    } else {
      count++;
      if (!depth++) {
        direct++;
        const nth = (ordinals.get(tag) || 0) + 1;
        ordinals.set(tag, nth);
        if (calls.length < 128) {
          current = { name: g.name(tag), address: tag, nth, args: [...ring.subarray(i + 2, i + 6)], nested: 0 };
          calls.push(current);
        } else current = null;
      } else if (current) current.nested++;
    }
  }
  return { count, direct, calls, dropped };
}

export function callPath(g, input) {
  if (!Array.isArray(input) || input.length < 1 || input.length > 12)
    throw new Error('Choose a C function and up to eleven nested calls');
  return input.map(item => {
    const { name, nth = 1 } = typeof item === 'string' ? { name: item } : item || {};
    const address = typeof name === 'string' && Object.hasOwn(g.types.functions, name) ? g.types.functions[name] & ~1 : 0;
    if (!((address >= 0x08000000 && address < 0x08400000) || (address >= 0x03000000 && address < 0x0300110c)))
      throw new Error('Choose a named function in the current game build');
    if (!Number.isInteger(nth) || nth < 1 || nth > 1000000)
      throw new Error('Choose a positive call number up to 1000000');
    return { name, address, nth };
  });
}

// Each nth counts only direct siblings with this address. A replay that
// takes another branch therefore reports a miss rather than an unrelated
// later call of the same function.
export function watchCall(g, ex, input, context = () => undefined) {
  const path = callPath(g, input);
  const memory = ex.memory;
  const state = () => new Uint32Array(memory.buffer, ex.port_hook_state(), 18);
  if (state()[HS.tracing]) throw new Error('Another trace is already running');
  const hooks = [], start = g.frameNo;
  let active, answer, matched = 0, nth = 0, atDepth;
  function stopRing() {
    if (!active) return;
    const hs = state();
    hs[HS.tracing] = 0;
    hs[HS.root] = hs[HS.inside] = hs[HS.count] = hs[HS.overflow] = 0;
    active = null;
  }
  function enter(args, info) {
    if (answer || active) return;
    const item = path[matched];
    if (info.addr !== item.address || (matched && info.depth !== atDepth + 1)) return;
    if (++nth !== item.nth) return;
    nth = 0;
    atDepth = info.depth;
    if (++matched < path.length) return;
    const hs = state();
    active = { args, frame: info.frame, context: context(), before: readBanks(memory) };
    hs[HS.root] = hs[HS.inside] = hs[HS.count] = hs[HS.overflow] = 0;
    hs[HS.tracing] = 1;
  }
  function exit([result], info) {
    if (answer || !matched || info.depth + 1 !== atDepth || info.addr !== path[matched - 1].address) return;
    if (!active) {
      answer = { hit: false, reason: 'The parent returned without taking this branch' };
      return;
    }
    try {
      const item = path.at(-1), hs = state();
      hs[HS.tracing] = 0;
      const ring = new Uint32Array(memory.buffer, ex.port_hook_ring(), Math.min(hs[HS.count], hs[HS.capacity]) * 6);
      answer = { hit: true, name: item.name, address: item.address, args: active.args, result,
        type: g.types.params[item.name], context: active.context, frame: active.frame, returned: info.frame,
        changes: changes(g, active.before, readBanks(memory), item.name, active.args),
        children: children(g, ring, hs[HS.overflow]) };
    } catch (e) {
      answer = { hit: false, reason: 'Cannot decode this call: ' + e.message };
    } finally {
      stopRing();
    }
  }
  for (const address of new Set(path.map(p => p.address))) {
    hooks.push(g.on(address, enter), g.on(address, exit, { exit: true }));
  }
  return {
    get done() { return !!answer; },
    finish() {
      const reason = active ? 'The call has not returned' : 'No matching call in this interval';
      stopRing();
      for (const hook of hooks.splice(0)) g.off(hook);
      return { path, start, end: g.frameNo, ...answer || { hit: false, reason } };
    },
  };
}

// Reconstruct the open call stack *before* the next boundary. Keep the
// occurrence among direct siblings so replay can select this invocation.
export function transitions(g, ring, signed) {
  const stack = [], roots = new Map(), result = [];
  for (let i = 0; i + 5 < ring.length; i += 6) {
    const tag = ring[i];
    if (tag === 0xfffffffe) continue;
    if (tag === CHANGE) {
      const size = ring[i + 5];
      const toNumber = n => signed && n >= 2 ** (size * 8 - 1) ? n - 2 ** (size * 8) : n;
      const path = stack.map(({ address, nth }) => ({ name: g.name(address), address, nth }));
      result.push({ before: toNumber(ring[i + 3]), after: toNumber(ring[i + 4]), path });
      if (result.length === 32) break;
    } else if (tag & 1) {
      const item = stack.pop();
      if (item && item.address !== (tag & ~1)) stack.length = 0;
    } else {
      const siblings = stack.length ? stack.at(-1).calls : roots;
      const nth = (siblings.get(tag) || 0) + 1;
      siblings.set(tag, nth);
      stack.push({ address: tag, nth, calls: new Map() });
    }
  }
  return result;
}

// The ring holds one input frame at a time. Stop only on changes that
// persist to the next VBlank. A transient load/store pair inside a single
// leaf call can be invisible here, so report a call interval, never a PC.
export function followField(g, ex, field) {
  const { address, size, actor, path, type, value: before } = field;
  const start = g.frameNo;
  const state = () => new Uint32Array(ex.memory.buffer, ex.port_hook_state(), 18);
  const hs = state();
  if (hs[HS.tracing]) throw new Error('Another trace is already running');
  if (!ex.port_hook_sample) throw new Error('Rebuild the port to trace a field change');
  if (!ex.port_hook_sample(address, size)) throw new Error('Cannot observe this field');
  const saved = hs[0];
  hs[HS.root] = hs[HS.inside] = hs[HS.count] = hs[HS.overflow] = 0;
  hs[0] = hs[HS.tracing] = 1;
  let found;
  return {
    get done() { return !!found || field.current() !== before; },
    tick() {
      const hs = state();
      const after = field.current();
      if (!field.valid()) found = { hit: false, reason: 'The actor left the scene or changed identity' };
      else if (after !== before) {
        const ring = new Uint32Array(ex.memory.buffer, ex.port_hook_ring(), Math.min(hs[HS.count], hs[HS.capacity]) * 6);
        const edits = transitions(g, ring, field.min < 0);
        found = { hit: true, frame: g.frameNo - 1, after, transitions: edits, dropped: hs[HS.overflow] };
      }
      hs[HS.count] = hs[HS.overflow] = 0;
    },
    finish() {
      const hs = state();
      hs[HS.tracing] = hs[HS.inside] = hs[HS.count] = hs[HS.overflow] = 0;
      hs[0] = saved;
      ex.port_hook_sample(0, 0);
      return { field: { actor, path, address, type, size }, start, end: g.frameNo, before,
        ...found || { hit: false, reason: 'The field stayed the same at each frame boundary' } };
    },
  };
}

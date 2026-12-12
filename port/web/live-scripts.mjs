// Track the exact native GCL command on the stack when an object is born.
// New procedures live in unused cartridge space. Each installed version gets
// fresh storage, so an old callback can finish even after a script changes.
import { roomEvents } from './room-events.mjs';

const DIRECTORY = 0x08d5a860;
const BODY = 0x08dd6ba0;
const FREE = 0x08e88144;
const LIMIT = 0x09000000;
const SLOTS = 16992;
const slot = id => DIRECTORY + (id - 1) * 4;
const align = addr => (addr + 3) & ~3;

export function liveScripts(g, memory, start = FREE) {
  if (!Number.isInteger(start) || start < FREE || start > LIMIT || start % 4)
    throw new Error('Invalid start of free script space');
  let free = start;
  let installed = new Map(), recent = new Map(), origins = new Map();
  let visited = new Map();
  const stack = [];
  const original = new Map();
  const trace = (fn, entry) => {
    g.on(fn, args => stack.push(entry(args)));
    g.on(fn, () => { stack.pop(); }, { exit: true });
  };

  trace('Script_Call', ([arg]) => ({ id: arg & 0x7fffffff }));
  // Script_ExecuteBlock passes the first payload byte, past the variable
  // length packet header, to each of these two functions.
  function seen(p) {
    p >>>= 0;
    visited.delete(p);
    visited.set(p, { frame: g.frameNo, caller: stack.findLast(item => item.id)?.id });
    if (visited.size > 768) visited.delete(visited.keys().next().value);
    return p;
  }
  trace('Script_CallInlineProcedure', ([p]) => ({ site: seen(p) }));
  trace('Script_ExecuteNativeCommand', ([p]) => ({ command: seen(p) }));
  roomEvents(g, event => {
    for (const { site, command } of stack) {
      const payload = site || command;
      const previous = visited.get(payload);
      if (!previous) continue;
      const effects = [...(previous.effects || []), event].slice(-8);
      visited.set(payload, { ...previous, effects });
    }
  });
  function visit(address) {
    if (!Number.isInteger(address) || address < BODY || address >= LIMIT) return null;
    const tag = g.u8(address);
    if (![6, 7].includes(tag >> 4)) return null;
    const payload = address + Math.max(1, (tag & 15) - 11);
    return { payload, ...visited.get(payload) };
  }
  function changes() {
    return [...installed.values()].map(({ id, source, address, size }) => ({ id, source, address, size }));
  }
  g.on('Script_GetProcedure', ([arg]) => {
    const id = arg & 0x7fffffff;
    if (!id || id > SLOTS) return;
    const prev = recent.get(id);
    recent.delete(id);
    recent.set(id, { id, count: (prev?.count || 0) + 1, frame: g.frameNo });
    if (recent.size > 192) recent.delete(recent.keys().next().value);
  });
  function allocated([address]) {
    address >>>= 0;
    if (!address) return;
    origins.delete(address);
    const command = stack.findLast(item => item.command)?.command;
    if (!command) return;
    const chain = [], sites = [];
    for (let i = 0; i < stack.length; i++) {
      if (!stack[i].id) continue;
      if (chain.length) sites.push(stack[i - 1]?.site || null);
      chain.push(stack[i].id);
    }
    sites.push(command);
    const origin = { actorId: g.u16(address + 16), command, chain, sites, frame: g.frameNo };
    // Proc 904 copies the spawn point into GameState before creating
    // the player. The first visible frame can already include knockback.
    if (chain.at(-1) === 904) {
      const gs = g.u32(0x02000710), scene = g.u32(0x02000708);
      if (gs >= 0x02000000 && gs + 0x5a8 <= 0x02040000 && scene >= 0x02000000 && scene + 0x72 <= 0x02040000) {
        origin.spawn = { x: g.s16(gs + 0x30), y: g.s16(gs + 0x32), z: g.s16(gs + 0x34),
          entrance: g.s16(scene + 0x70), scene: g.u32(gs + 0x5a4) };
      }
    }
    origins.set(address, origin);
    if (origins.size > 1024) origins.delete(origins.keys().next().value);
  }
  for (const fn of ['Task_Create', 'Task_CreateFromHeapEnd']) g.on(fn, allocated, { exit: true });

  function origin(address, id) {
    const found = origins.get(address);
    return found?.actorId === id ? found : undefined;
  }
  function snapshot() {
    return { recent: new Map(recent), origins: new Map(origins), visited: new Map(visited), installed };
  }
  function restore(state, keepEdits) {
    stack.length = 0;
    recent = new Map(state.recent);
    visited = new Map(state.visited);
    origins = new Map(state.origins);
    if (!keepEdits) {
      for (const [id, word] of original) g.u32(slot(id), state.installed.get(id)?.entry ?? word);
      installed = state.installed;
    }
  }
  function list() {
    return { free, recent: [...recent.values()].reverse(), edits: [...installed.values()].map(
      ({ id, name, address, size }) => ({ id, name, address, size })) };
  }
  function active(id) {
    return installed.get(id);
  }

  // Resolve variables against the current pointer, even after a room change.
  function read(fields) {
    if (!Array.isArray(fields) || fields.length > 512) throw new Error('Invalid variable list');
    return fields.map(f => {
      if (![0x02000700, 0x02000708, 0x02000710].includes(f.pointer) ||
          !Number.isInteger(f.offset) || ![1, 2, 4].includes(f.width)) throw new Error('Invalid script field');
      const a = g.u32(f.pointer) + f.offset + ((f.bit ?? 0) >> 3);
      if (a < 0x02000000 || a + f.width > 0x02040000) return null;
      if (f.bit != null) return (g.u8(a) >> (f.bit & 7)) & 1;
      const prefix = f.signed ? 's' : 'u';
      return g[prefix + (f.width * 8)](a);
    });
  }
  function prepare(edit, start) {
    const { id, address, size, entry, source, remove } = edit;
    if (!Number.isInteger(id) || id < 2 || id > SLOTS) throw new Error('Invalid procedure');
    if (remove) {
      if (!installed.has(id)) throw new Error('This procedure has no live edit');
      return () => {
        installed.delete(id);
        g.u32(slot(id), original.get(id));
      };
    }
    if (typeof source !== 'string' || typeof edit.data !== 'string' || !Number.isInteger(entry)
        || entry < 0 || entry > 0xffffffff || address !== start || BODY + (entry & 0xffffff) !== address
        || !Number.isInteger(size) || size < 1 || size > 65535 || address + size > LIMIT)
      throw new Error('Stale or invalid procedure. Compile it again.');
    const data = Uint8Array.from(atob(edit.data), c => c.charCodeAt(0));
    const dest = new Uint8Array(memory.buffer, address, size);
    if (data.length !== size || dest.some(b => b)) throw new Error('The procedure does not fit in free space');
    return () => {
      if (!original.has(id)) original.set(id, g.u32(slot(id)));
      dest.set(data);
      g.u32(slot(id), entry);
      free = align(address + size);
      installed.set(id, { ...edit, data: undefined });
    };
  }
  // Text and GCL grow into the same append-only arena. Rewinding
  // restores pointers, never reuses the bytes from a different timeline.
  function planData(bytes, limit) {
    const address = free;
    if (!(bytes instanceof Uint8Array) || !bytes.length || !Number.isInteger(limit) ||
        align(address + bytes.length) > Math.min(limit, LIMIT)) throw new Error('No free space for the new line');
    const dest = new Uint8Array(memory.buffer, address, bytes.length);
    if (dest.some(b => b)) throw new Error('The text would overlap existing cartridge data');
    return () => {
      if (free !== address) throw new Error('The cartridge layout has changed');
      dest.set(bytes);
      free = align(address + bytes.length);
      return address;
    };
  }
  function planMany(edits) {
    // Check each destination, entry and source before saving an undo frame.
    // No directory entry is visible until the entire group is ready.
    if (!Array.isArray(edits) || !edits.length || edits.length > 256) throw new Error('Invalid script set');
    const seen = new Set(), apply = [];
    let start = free, count = installed.size;
    for (const edit of edits) {
      if (seen.has(edit.id)) throw new Error('One edit per procedure');
      seen.add(edit.id);
      apply.push(prepare(edit, start));
      if (edit.remove) count--;
      else {
        if (!installed.has(edit.id)) count++;
        start = align(edit.address + edit.size);
      }
    }
    if (count > 128) throw new Error('Export these edits and start another session');
    return () => {
      installed = new Map(installed);
      for (const install of apply) install();
    };
  }
  const plan = edit => planMany([edit]);
  function context() {
    const chain = stack.filter(entry => entry.id).map(entry => entry.id);
    const command = stack.findLast(entry => entry.command)?.command;
    return chain.length || command ? { chain, command } : undefined;
  }
  return { context, list, plan, planMany, planData, snapshot, restore, origin, read, active, visit, changes };
}

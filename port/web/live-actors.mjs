// Declarative edits shared by the Studio controls and the agent bridge.
// Derive the address from a fresh task list and debug types on every edit.
// No user-supplied addresses, pointer chasing or JS expressions cross here.
export function liveActors(g, tools, scripts) {
  const session = globalThis.crypto.randomUUID();
  let generation = 1;
  const cache = new Map();
  const byPath = new Map();
  const position = /^(?:(?:base|body|actor|common|object)\.)*(?:pos|position)\.x$/i;
  const minOffset = g.sizeof('struct Task');

  function fields(type) {
    if (cache.has(type)) return cache.get(type);
    const list = [];
    let budget = 8192;
    function visit(t, path, off, depth) {
      if (depth > 8 || list.length >= 2000 || --budget <= 0) return;
      const r = g.resolve(t);
      if (r.k === 'struct') {
        for (const f of r.fields || []) {
          if (f.bits || /^(pad|unk|reserved|unused|_)/i.test(f.name)) continue;
          const key = !f.name ? path : path ? path + '.' + f.name : f.name;
          visit(f.type, key, off + f.off, depth + 1);
        }
      } else if (r.k === 'array') {
        for (let i = 0; i < Math.min(r.n, 32); i++)
          visit(r.of, path + '[' + i + ']', off + i * g.sizeof(r.of), depth + 1);
      } else if (off >= minOffset && (r.k === 'int' || r.k === 'enum') && [1, 2, 4].includes(r.size)) {
        const signed = r.k === 'enum' ? r.signed !== false : !!r.signed;
        const range = 2 ** (r.size * 8 - (signed ? 1 : 0));
        list.push({ path, type: g.typeName(t), offset: off, size: r.size,
          min: signed ? -range : 0, max: range - 1, choices: r.values });
      }
    }
    visit(type, '', 0, 0);
    cache.set(type, list);
    return list;
  }

  function allocation(base) {
    // Heap_Alloc returns the word after the 16-byte block header. Exclude
    // static tasks, free blocks and padding outside the allocated payload.
    if (base < 0x02000724 || base >= 0x0201f400) return 0;
    const flags = g.u32(base - 8);
    const size = (flags & 0xfffff) - 16;
    if (flags & 0x80000000 || size < minOffset || base + size > 0x0201f400) return 0;
    return size;
  }

  function value(base, f) {
    const read = f.size === 4 ? g.u32 : f.size === 2 ? g.u16 : g.u8;
    const n = read(base + f.offset);
    return f.min < 0 && n > f.max ? n - 2 ** (8 * f.size) : n;
  }
  function list() {
    const visible = new Map(tools.owned().map(b => [Number(b.task), b]));
    const player = g.$.gPlayers?.[0]?.$addr;
    return g.lib.tasks().filter(t => !t.dead).map(t => {
      const base = Number(t.task);
      const type = g.types.params[t.update] || null;
      const box = visible.get(base);
      const actor = { ref: [session + '-' + generation, t.id, t.task, t.update].join('/'), name: t.update,
        address: g.types.functions[t.update], type, player: base === player, id: t.id, origin: scripts?.origin(base, t.id),
        box: box && [box.x, box.y, box.w, box.h], pieces: box?.pieces };
      if (!type) return actor;
      const capacity = allocation(base);
      const layout = fields(type);
      actor.editable = layout.some(f => f.offset + f.size <= capacity);
      const x = layout.find(f => position.test(f.path));
      if (x) {
        const prefix = x.path.slice(0, -1);
        const axes = ['x', 'y', 'z'].map(axis => layout.find(f => f.path === prefix + axis));
        if (axes.every(f => f && f.offset + f.size <= capacity)) {
          const [x, y, z] = axes.map(f => value(base, f));
          actor.position = { x, y, z, path: prefix.slice(0, -1) };
          actor.anchor = g.lib.project(x, y, z);
        }
      }
      return actor;
    });
  }

  function inspect(ref, actors = list()) {
    const a = actors.find(t => t.ref === ref);
    if (!a) throw new Error('That actor is gone or has changed. Select it again.');
    const base = Number(a.ref.split('/')[2]);
    const capacity = allocation(base);
    const entries = a.type ? fields(a.type).filter(f => f.offset + f.size <= capacity)
      .map(f => ({ ...f, value: value(base, f) })) : [];
    return { ...a, fields: entries };
  }

  // A live script normally reads or writes only a few of a player's
  // hundreds of fields. Recheck the allocation, but reuse the type lookup.
  function field(actor, path) {
    if (!actor) throw new Error('That actor is gone or has changed. Select it again.');
    if (!actor.type) return;
    if (!byPath.has(actor.type))
      byPath.set(actor.type, new Map(fields(actor.type).map(f => [f.path, f])));
    const f = byPath.get(actor.type).get(path);
    const base = Number(actor.ref.split('/')[2]);
    if (f && f.offset + f.size <= allocation(base)) return { ...f, value: value(base, f) };
  }

  function prepare(changes, actors = list()) {
    if (!Array.isArray(changes) || !changes.length || changes.length > 64)
      throw new Error('Provide 1 to 64 changes');
    const plan = [], touched = new Set();
    for (const { ref, path, value, expect } of changes) {
      const a = actors.find(t => t.ref === ref);
      const f = field(a, path);
      if (!f) throw new Error('No editable integer field ' + path + ' on ' + a.name);
      if (!Number.isInteger(value) || value < f.min || value > f.max)
        throw new Error(`${path} needs an integer from ${f.min} to ${f.max}`);
      if (expect !== undefined && expect !== f.value)
        throw new Error(`${path} changed since you read it (now ${f.value})`);
      const addr = Number(a.ref.split('/')[2]) + f.offset;
      for (let i = addr; i < addr + f.size; i++) {
        if (touched.has(i)) throw new Error('Two changes overlap. Set each field once.');
        touched.add(i);
      }
      plan.push({ actor: a.name, ref, path, from: f.value, to: value, addr, size: f.size });
    }
    return {
      apply() {
        for (const { addr, size, to } of plan) {
          const write = size === 4 ? g.u32 : size === 2 ? g.u16 : g.u8;
          write(addr, to);
        }
      },
      changes: plan.map(({ addr, size, ...change }) => change),
    };
  }
  function move({ ref, x, y, dx, dy }) {
    const actor = inspect(ref);
    const p = actor.position;
    if (!p) throw new Error('No editable position for that actor');
    let target;
    if (Number.isInteger(dx) && Number.isInteger(dy) && Math.abs(dx) < 240 && Math.abs(dy) < 160) {
      // Preserve subpixel offsets, including when the sprite is grabbed
      // away from its feet. The isometric transform is in core.js.
      const start = g.lib.unproject(0, 0, p.y);
      const end = g.lib.unproject(dx, dy, p.y);
      target = { x: p.x + end.x - start.x, z: p.z + end.z - start.z };
    } else if (Number.isInteger(x) && Number.isInteger(y) && x >= 0 && y >= 0 && x < 240 && y < 160) {
      target = g.lib.unproject(x, y, p.y);
    } else throw new Error('Supply a screen point or pixel displacement');
    return prepare(['x', 'z'].map(axis => ({ ref, path: p.path + '.' + axis, value: target[axis] })));
  }
  function target(ref, path) {
    const actor = list().find(a => a.ref === ref);
    const f = field(actor, path);
    if (!f) throw new Error('Choose a named integer field of the selected actor');
    const base = Number(actor.ref.split('/')[2]);
    const task = g.at(base, 'struct Task');
    const update = task.update;
    return { ...f, address: base + f.offset, actor: actor.name, current: () => value(base, f),
      valid: () => !(task.flags & 1) && task.id === actor.id && task.update === update &&
        f.offset + f.size <= allocation(base) };
  }
  return { list, inspect, field, prepare, move, target, invalidate: () => generation++ };
}

import { drawEffects, validateEffects } from './mod-layer.mjs';

// A mod gets a fresh QuickJS context for each input frame. Only the small
// JSON state it returns survives. Both source and state travel with rewind.
const KEYS = ['a', 'b', 'select', 'start', 'right', 'left', 'up', 'down', 'r', 'l'];
const buttons = bits => Object.fromEntries(KEYS.map((name, i) => [name, !!(bits & (1 << i))]));
const record = value => value && typeof value === 'object' && !Array.isArray(value);

function definition(cmd) {
  const source = cmd.source, name = cmd.name || 'Live edit', watch = cmd.watch ?? {};
  if (typeof source !== 'string' || !source.trim() || source.length > 16384)
    throw new Error('Write a mod up to 16,384 characters long');
  if (typeof name !== 'string' || name.length > 60) throw new Error('Use a short name');
  if (!record(watch) || Object.keys(watch).length > 20) throw new Error('Watch at most 20 actor types');
  for (const [type, fields] of Object.entries(watch)) {
    if (!/^[A-Za-z_]\w{0,100}$/.test(type) || !Array.isArray(fields) || fields.length > 20 ||
        fields.some(k => typeof k !== 'string' || !k.length || k.length > 180))
      throw new Error('List up to 20 field paths per actor type');
  }
  const options = cmd.options ?? {};
  if (!record(options) || JSON.stringify(options).length > 2048) throw new Error('Use a small object for options');
  return { source, name, watch, options };
}

// This string only goes into the separate guest VM. No host functions,
// workers, file handles, DOM, HTTP objects or raw addresses cross into it.
function program(source, frame) {
  return `(function () {
    "use strict";
    const {game, state, options, seed} = JSON.parse(${JSON.stringify(JSON.stringify(frame))});
    const changes = [], effects = [], keys = [], consumed = [];
    let status = "", rng = seed;
    Math.random = function () {
      rng = (Math.imul(rng, 1664525) + 1013904223) >>> 0;
      return rng / 4294967296;
    };
    const api = {
      set(a, path, value) { changes.push({ index: a.index, path, value }); },
      move(a, x, z, y) {
        if (!a.position) throw new Error("Choose an actor with a position");
        api.set(a, a.position.path + ".x", x);
        api.set(a, a.position.path + ".z", z);
        if (y !== undefined) api.set(a, a.position.path + ".y", y);
      },
      press(key) { keys.push(key); },
      consume(key) { consumed.push(key); },
      note(text) { status = String(text); },
      ghost(actor, position, color = "#70ebff", opacity = 0.6) {
        effects.push({ kind: "ghost", index: actor.index, position, color, opacity });
      },
      tint(color, opacity) { effects.push({ kind: "tint", color, opacity }); },
      sprite(rows, palette, x, y, opacity) { effects.push({ kind: "sprite", rows, palette, x, y, opacity }); }
    };
    (function update(game, state, api, options) {
${source}
    })(game, state, api, options);
    return JSON.stringify({state, changes, effects, keys, consumed, status, seed: rng});
  })()`;
}

export function liveMods({ g, actors, tools, run }) {
  let active = null;
  const initial = spec => ({ spec, state: {}, age: 0, held: 0, seed: 123456789, effects: [], status: '' });

  function step(previous, keys) {
    if (!run) throw new Error('Build the optional JavaScript runtime and open a new tab');
    const { spec, state, age, held, seed } = previous;
    const list = actors.list().filter(a => a.player || a.position || a.box || Object.hasOwn(spec.watch, a.name));
    const items = list.map((a, index) => {
      const paths = a.player ? (spec.watch.player ?? spec.watch[a.name]) : spec.watch[a.name];
      const fields = Object.fromEntries((paths || []).map(path => [path, actors.field(a, path)?.value ?? null]));
      return { index, id: a.id, name: a.name, box: a.box, anchor: a.anchor, position: a.position, fields };
    });
    const game = { ...g.lib.where(), age, keys: buttons(keys), pressed: buttons(keys & ~held),
      actors: items, player: items[list.findIndex(a => a.player)] ?? null };
    const result = run(program(spec.source, { game, state, seed, options: spec.options }));
    if (!record(result) || !record(result.state) || JSON.stringify(result.state).length > 16384 ||
        !Number.isInteger(result.seed) || !Array.isArray(result.changes) || result.changes.length > 64 ||
        !Array.isArray(result.keys) || !Array.isArray(result.consumed) ||
        result.keys.length + result.consumed.length > KEYS.length * 2 || typeof result.status !== 'string')
      throw new Error('Invalid mod output. Keep state under 16 KiB and write up to 64 fields.');
    function mask(names) {
      let value = 0;
      for (const key of names) {
        if (typeof key !== 'string' || key.length > 80) throw new Error('Use button names for press and consume');
        value |= g.keyMask(key);
      }
      return value;
    }
    const extra = mask(result.keys), consumed = mask(result.consumed);
    const changes = result.changes.map(({ index, path, value }) => {
      if (!Number.isInteger(index) || !list[index] || typeof path !== 'string')
        throw new Error('Use an actor and field from this frame');
      return { ref: list[index].ref, path, value };
    });
    const effects = validateEffects(result.effects, list);
    const edits = changes.length ? actors.prepare(changes, list) : null;
    return { extra, consumed, edits, next: { spec, age: age + 1, held: keys, seed: result.seed >>> 0,
      state: result.state, effects, status: result.status.slice(0, 120) } };
  }

  function plan(cmd) {
    if (cmd.remove) {
      if (!active) throw new Error('No live mod to remove');
      return { install() { active = null; }, info: { removed: active.spec.name } };
    }
    const spec = definition(cmd);
    const start = cmd.keepState && active ? { ...active, spec, effects: [], status: '' } : initial(spec);
    const { edits, next, extra, consumed } = step(start, 0);
    return { install() { active = start; }, info: { name: spec.name, writes: edits?.changes ?? [],
      status: next.status, drawings: next.effects.length, pressed: extra, consumed } };
  }
  function update(keys) {
    if (!active || active.error) return keys;
    try {
      const { extra, consumed, edits, next } = step(active, keys);
      edits?.apply();
      active = next;
      return (keys & ~consumed) | extra;
    } catch (e) {
      // Commit a frame only after every write and drawing command passed.
      active = { ...active, effects: [], status: '', error: String(e.message || e).slice(0, 300) };
      return keys;
    }
  }
  function info(full = false) {
    if (!active) return null;
    const { age, spec, status, state, error } = active;
    return { name: spec.name, age, status, error, ...(full ? { ...spec, state } : {}) };
  }
  function draw(surface) {
    if (active?.effects.length) drawEffects(surface, active.effects, g, tools, actors);
  }
  return { plan, update, info, draw, restart() { if (active) active = initial(active.spec); },
    ready: !!run, snapshot: () => active, restore(saved) { active = saved; } };
}

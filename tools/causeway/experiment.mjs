import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { createHash } from 'node:crypto';
import { bindWatches } from './fields.mjs';
import { validatePlan, pad, chord, checkTime } from './plan.mjs';
import { classify, outcome } from './analysis.mjs';
import { checkPrefixes, validateReplay } from './validate.mjs';

const sha = bytes => createHash('sha256').update(bytes).digest('hex');
// The generated schema includes symbol addresses. Only the top-level cache
// stamp depends on source mtimes. Object key order is immaterial, array order is not.
function schemaHash({ stamp, ...schema }) {
  return sha(JSON.stringify(schema, (_, v) => v && typeof v === 'object' && !Array.isArray(v)
    ? Object.fromEntries(Object.keys(v).sort().map(k => [k, v[k]])) : v));
}
const identity = obj => sha(JSON.stringify(obj));

export function files({ root, input, save, wasm, types, trace }) {
  const base = path.resolve(root), build = path.resolve(input ?? path.join(base, 'build/port'));
  const module = path.resolve(wasm ?? path.join(build, 'game/game.wasm'));
  return {
    wasm: module, trace: path.resolve(trace ?? path.join(path.dirname(module), 'trace.json')),
    typesPath: path.resolve(types ?? path.join(build, input ? 'types.json' : 'agent/types.json')),
    save: path.resolve(save ?? path.join(base, 'tests/saves/ShinBok2.sav')),
    rom: path.join(base, 'baserom.gba'),
    lib: ['port/agent/lib', 'tools/autopilot/lib'].map(name => path.join(base, name)),
    host: path.join(base, 'port/agent/session.mjs'),
  };
}

function pilotPrefix(file, at, json) {
  if (!file) {
    if (at != null) throw new Error('--at requires --movie');
    return {};
  }
  const m = json(file);
  if (!Array.isArray(m.movie) || ['solarIrqs', 'vblanks', 'rtcFault', 'cablePeer'].some(k => m[k] != null) || (m.clock != null && m.clock !== 'fixed'))
    throw new Error('Expected an ordinary Pilot movie with fixed RTC and no interrupt or link schedule');
  if (m.time !== undefined) checkTime(m.time);
  const n = Number(at ?? m.movie.length);
  if (!Number.isSafeInteger(n) || n < 1 || n > m.movie.length) throw new Error('--at must be a frame within the movie');
  const movie = m.movie.slice(0, n);
  // Pilot can leave an unused first slot empty.
  if (movie[0] == null) movie[0] = 0;
  if (!movie.every(k => Number.isInteger(k) && k >= 0 && k <= 1023)) throw new Error('Invalid movie buttons');
  if (!Array.isArray(m.solar ?? []) || !(m.solar ?? []).every(pair =>
    Array.isArray(pair) && pair.length === 2 && Number.isSafeInteger(pair[0]) && pair[0] >= 0 &&
    Number.isInteger(pair[1]) && pair[1] >= 0 && pair[1] <= 255))
    throw new Error('Expected movie.solar as [frame, threshold] pairs');
  return { movie, solarLog: (m.solar ?? []).filter(([f]) => f < n), time: m.time };
}

// Follow Pilot's menu policy via the existing menu readers. No callback
// registration, code tracing, calls into game functions or state edits.
function* arrive(g, s, plan, replay) {
  if (!replay) {
    let ready = 0;
    while (!g.$.gPlayers[0] && s.frame < 3600) {
      const menu = g.lib.activeMenu();
      if (menu && menu.spec.ready(menu.view)) {
        if (++ready > 2) {
          // GameStart_Init can span several VBlanks with state and selection
          // still zero. A failed load selects New Game (1). Never confirm it.
          if (menu.name === 'GameStart_Update' && !g.$.gGameState?.flag86E) {
            if (menu.view?.selection !== 0)
              throw new Error('Continue unavailable. Check the battery or supply a movie.');
            yield 1;
          } else {
            yield g.press(menu.spec.decide(menu.view, { gameStart: 'continue' }), 1);
          }
          ready = 0;
        }
      } else ready = 0;
      yield 1;
    }
    if (!g.$.gPlayers[0] || typeof g.$.gPlayers[0] !== 'object') throw new Error('Continue did not reach a player in 3600 frames. Check the battery or supply a movie.');
  }
  if (plan.settle) yield plan.settle;
  for (const e of plan.prefix ?? []) yield g.press(chord(e.keys).join('+'), e.frames);
}

function* observe(g, s, watches, masks) {
  const start = s.frame;
  const trace = watches.map(() => []);
  for (let t = 0; t <= masks.length; t++) {
    if (s.frame !== start + t || (t && s.movie[s.frame - 1] !== masks[t - 1]))
      throw new Error('Session and input schedule lost alignment at +' + t);
    for (let i = 0; i < watches.length; i++) {
      const column = trace[i];
      const value = watches[i].read(g.$);
      if (!t || value !== column.at(-1)) column.push(t, value);
    }
    if (t < masks.length) yield g.press(masks[t], 1);
  }
  return trace;
}

function context(s, g) {
  return {
    frame: s.frame, scene: g.$.gGameState?.unk5A4 ?? null,
    prefix: identity([Array.from(s.movie, v => v || 0), s.solarLog]),
  };
}

function assertTrace(expected, got, watch, label) {
  for (const [i, name] of Object.keys(watch).entries()) {
    if (JSON.stringify(expected[i]) !== JSON.stringify(got[i]))
      throw new Error(label + ' mismatch at ' + name + '. Discarding the experiment.');
  }
}

async function sessionFactory(f) {
  const { openSession } = await import(pathToFileURL(f.host));
  return openSession;
}

export async function runExperiment(options, plan, replay = null, host = {}) {
  const design = validatePlan(plan);
  if (replay) validateReplay(plan, replay);
  const input = host.input ?? fs;
  const json = file => JSON.parse(input.readFileSync(file, 'utf8'));
  const f = files(options);
  const wasm = sha(input.readFileSync(f.wasm));
  if (json(f.trace).wasm_sha256 !== wasm) throw new Error('trace.json and Wasm SHA-256 do not match');
  if (input.statSync(f.save).size !== 8192) throw new Error('Expected an 8 KiB .sav battery');
  const cut = options.movie && replay?.info.movieFrames;
  const prefix = pilotPrefix(options.movie, options.at ?? (cut || undefined), json);
  const time = plan.time ?? prefix.time ?? '2025-11-13T12:00:00Z';
  checkTime(time);
  const info = {
    wasm, types: sha(input.readFileSync(f.typesPath)), battery: sha(input.readFileSync(f.save)),
    rom: sha(input.readFileSync(f.rom)), time, solar: plan.solar ?? 232,
    movieFrames: prefix.movie?.length ?? 0,
  };
  if (replay) for (const k of Object.keys(info)) {
    if (k === 'types' && replay.info.typeSchema) continue;
    if (info[k] !== replay.info[k]) throw new Error('Replay input mismatch for ' + k);
  }
  const openSession = host.openSession ?? await sessionFactory(f);
  let callbacks = 0;
  const opts = {
    ...f, ...prefix, time, solar: info.solar, render: false,
    onWrite() { throw new Error('Unexpected game memory write by script'); },
    onCall() { throw new Error('Unexpected game function call by script'); },
    onFrame() {
      if (++callbacks > (options.budget ?? 60000)) throw new Error("Frame budget reached. Narrow the grid or increase --budget.");
      if (!(callbacks % 256)) options.checkStop?.();
    },
  };
  const session = await openSession(opts);
  // Keep the file hash for provenance and legacy certificates. The cache stamp
  // includes local source mtimes even if every type and address is unchanged.
  info.typeSchema = schemaHash(session.types);
  if (replay?.info.typeSchema && replay.info.typeSchema !== info.typeSchema)
    throw new Error('Replay input mismatch for type schema');
  const watches = bindWatches(session.types, plan.watch);
  const book = { version: 1, plan, watchOrder: Object.entries(plan.watch), info, types: watches.map(w => w.type), columns: [], runs: [], grid: [], proofs: [] };
  const pool = new Map(), cache = new Map(), schedules = new Map();
  const intern = column => {
    const key = JSON.stringify(column);
    if (!pool.has(key)) pool.set(key, book.columns.push(column) - 1);
    return pool.get(key);
  };

  const start = function* (g, s) {
    yield* arrive(g, s, plan, !!prefix.movie);
    const fork = context(s, g);
    if (replay) {
      if (Object.keys(fork).some(k => fork[k] !== replay.fork[k])) throw new Error('Fork frame, scene or prefix differs');
      const actual = yield* observe(g, s, watches, pad(replay.events, plan.frames));
      assertTrace(replay.trace, actual, plan.watch, 'Cold replay');
      return fork;
    }
    book.fork = fork;
    const snap = s.snapshot();
    if (snap.sp < 0) throw new Error('No stack depth available for restoring this port');
    const readTrace = id => book.runs[id].trace.map(c => book.columns[c]);
    function* test(events, force = false) {
      const masks = pad(events, plan.frames);
      const key = masks.join(',');
      const schedule = JSON.stringify(events);
      if (!force && schedules.has(schedule)) return schedules.get(schedule);
      if (!force && cache.has(key)) {
        // Overlapping holds can produce identical pad masks. Preserve the
        // requested event list so omission labels and costs remain correct.
        const id = book.runs.push({ events, trace: book.runs[cache.get(key)].trace }) - 1;
        schedules.set(schedule, id);
        return id;
      }
      options.checkStop?.();
      if (book.runs.length) s.restore(snap);
      const data = yield* observe(g, s, watches, masks);
      if (force) {
        assertTrace(readTrace(cache.get(key)), data, plan.watch, 'Repeated control');
        return;
      }
      if (book.runs.length && data.some((col, i) => col[1] !== book.columns[book.runs[0].trace[i]][1]))
        throw new Error('Fork state drifted');
      const id = book.runs.push({ events, trace: data.map(intern) }) - 1;
      cache.set(key, id);
      schedules.set(schedule, id);
      return id;
    }

    book.control = yield* test(design.control);
    for (const events of design.grid) book.grid.push(yield* test(events));

    // Challenge the shortest grid witness for each class. Retain the original
    // time coordinates even when removing earlier steps. Limit extra work.
    const buckets = classify(book).buckets;
    const target = buckets.find(b => b.key === JSON.stringify(plan.target)) ??
      buckets.find(b => b.key !== JSON.stringify(outcome(book, book.control))) ?? buckets[0];
    book.focus = target.best;
    const gridTrials = cache.size;
    for (const b of new Set([target, ...buckets.slice(0, 7)])) {
      const id = book.grid[b.best], events = book.runs[id].events;
      if (!events.length || events.length > 4 || (cache.size - gridTrials + (1 << events.length) - 1) * plan.frames > 4200) continue;
      const variants = [];
      for (let mask = 0; mask < (1 << events.length) - 1; mask++) {
        const keep = events.filter((_, i) => mask & (1 << i));
        variants.push({ mask, id: yield* test(keep) });
      }
      book.proofs.push({ id, variants });
    }
    checkPrefixes(book);
    yield* test(design.control, true);
    return book;
  };
  const result = session.run(start, { atBoundary: true });
  if (replay) return result;

  // Reboot without restoring any snapshot, independent of the branch order.
  const focus = book.grid[book.focus];
  const cold = await openSession(opts);
  cold.run(function* (g, s) {
    yield* arrive(g, s, plan, !!prefix.movie);
    if (identity(context(s, g)) !== identity(book.fork)) throw new Error('Cold fork mismatch');
    const trace = yield* observe(g, s, watches, pad(book.runs[focus].events, plan.frames));
    assertTrace(book.runs[focus].trace.map(i => book.columns[i]), trace, plan.watch, 'Cold replay');
  }, { atBoundary: true });
  book.verified = focus;
  book.distinct = cache.size;
  book.callbacks = callbacks;
  return book;
}

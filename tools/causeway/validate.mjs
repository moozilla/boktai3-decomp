import { isDeepStrictEqual as same } from 'node:util';
import { pad, chord, validatePlan, checkTime } from './plan.mjs';
import { diffColumns } from './analysis.mjs';

function check(ok, name) {
  if (!ok) throw new Error('Invalid Causeway record (' + name + ')');
}

const index = (i, a) => Number.isInteger(i) && i >= 0 && i < a.length;
const count = n => Number.isSafeInteger(n) && n >= 0;

// JSON object order is not portable. Bind positional traces to the measured paths.
function restoreOrder(plan, pairs) {
  if (pairs === undefined) {
    check(Object.keys(plan.watch).length === 1, 'missing watch order, rerun the sweep');
    return;
  }
  check(Array.isArray(pairs) && pairs.length === Object.keys(plan.watch).length &&
    pairs.every(p => Array.isArray(p) && p.length === 2 && typeof p[0] === 'string' &&
      Object.hasOwn(plan.watch, p[0]) && plan.watch[p[0]] === p[1]), 'watch paths');
  const ordered = Object.fromEntries(pairs);
  check(same(Object.entries(ordered), pairs), 'watch order');
  plan.watch = ordered;
}

// In lexical order every shared input prefix is contiguous. Adjacent pairs
// cover all prefixes, including pairs that share more input than the control.
export function checkPrefixes({ plan, runs, columns }) {
  const sorted = runs.map(run => ({ key: pad(run.events, plan.frames).join(','), trace: run.trace }))
    .sort((a, b) => a.key < b.key ? -1 : a.key > b.key ? 1 : 0);
  let previous, distinct = 0;
  for (const { key, trace } of sorted) {
    const masks = key.split(',');
    if (key !== previous?.key) distinct++;
    if (previous) {
      const split = masks.findIndex((v, i) => v !== previous.masks[i]);
      for (const [i, id] of trace.entries()) {
        if (id === previous.trace[i]) continue;
        const { first } = diffColumns(columns[id], columns[previous.trace[i]], plan.frames);
        if (first !== null && (split < 0 || first <= split))
          throw new Error('Watch drift before different inputs could take effect at +' + first +
            ' on ' + Object.keys(plan.watch)[i]);
      }
    }
    previous = { key, masks, trace };
  }
  return distinct;
}

function checkInputs(plan, { watchOrder, info, fork }) {
  restoreOrder(plan, watchOrder);
  check(count(fork?.frame) && (fork.scene === null || count(fork.scene)), 'fork');
  const hashes = [info.wasm, info.types, info.rom, info.battery, fork.prefix];
  if (info.typeSchema !== undefined) hashes.push(info.typeSchema);
  for (const hash of hashes)
    check(typeof hash === 'string' && /^[a-f0-9]{64}$/.test(hash), 'digest');
  checkTime(info.time);
  check((plan.time === undefined || plan.time === info.time) && info.solar === (plan.solar ?? 232) &&
    count(info.movieFrames) && info.movieFrames <= fork.frame, 'input settings');
}

function checkColumn(c, plan) {
  check(Array.isArray(c) && c.length && !(c.length % 2) && c[0] === 0, 'column');
  for (let i = 0; i < c.length; i += 2) {
    check(Number.isInteger(c[i]) && c[i] <= plan.frames && (!i || c[i] > c[i - 2]), 'sample time');
    check((c[i + 1] === null || Number.isFinite(c[i + 1])) && (!i || c[i + 1] !== c[i - 1]), 'change value');
  }
}

function checkEvents(events, plan) {
  check(Array.isArray(events) && events.length <= plan.steps.length, 'event list');
  pad(events, plan.frames);
  for (const e of events)
    check(e.keys.length && same(e, { at: e.at, frames: e.frames, keys: chord(e.keys) }), 'canonical event');
}

export function validateReplay(plan, replay) {
  check(replay.format === 'causeway-replay-1', 'replay format');
  checkInputs(plan, replay);
  checkEvents(replay.events, plan);
  check(Array.isArray(replay.trace) && replay.trace.length === Object.keys(plan.watch).length, 'replay trace');
  replay.trace.forEach(c => checkColumn(c, plan));
}

// Validate the numeric fields that will be used in the file viewer. A local
// result can be re-rendered without trusting an embedded program or HTML.
export function validateBook(book) {
  check(book?.version === 1, 'version');
  const { plan, runs, columns, grid, types, proofs } = book;
  const design = validatePlan(plan);
  checkInputs(plan, book);
  check(count(book.callbacks) && book.callbacks > 0, 'frame callbacks');
  check(Array.isArray(grid) && grid.length === design.grid.length, 'grid');
  check(Array.isArray(types) && types.length === Object.keys(plan.watch).length && types.every(t => typeof t === 'string'), 'types');
  check(Array.isArray(runs) && Array.isArray(columns) && Array.isArray(proofs), 'measurements');
  columns.forEach(c => checkColumn(c, plan));
  for (const r of runs) {
    checkEvents(r.events, plan);
    check(Array.isArray(r.trace) && r.trace.length === types.length && r.trace.every(i => index(i, columns)), 'trace');
  }
  check(index(book.control, runs) && same(runs[book.control].events, design.control), 'control');
  check(grid.every((id, i) => index(id, runs) && same(runs[id].events, design.grid[i])), 'grid inputs');
  check(index(book.focus, grid) && book.verified === grid[book.focus], 'cold replay');
  for (const p of proofs) {
    check(grid.includes(p.id) && Array.isArray(p.variants), 'omission parent');
    const parent = runs[p.id].events;
    check(parent.length > 0 && parent.length <= 4 && p.variants.length === (1 << parent.length) - 1, 'omission count');
    p.variants.forEach(({ mask, id }, i) => {
      check(mask === i && index(id, runs) && same(runs[id].events, parent.filter((_, j) => mask & (1 << j))), 'omission');
    });
  }
  const distinct = checkPrefixes(book);
  check(book.distinct === undefined || book.distinct === distinct, 'distinct input count');
  book.distinct = distinct;
  return book;
}

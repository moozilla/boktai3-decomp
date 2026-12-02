// Compare proximity returns, palette requests and latch state after a controller approach.
// The ledger separately verifies its full gameplay projection and entry maps.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { isDeepStrictEqual } from 'node:util';
import { compare, loadMovie, playPort, playRom, verifySamples } from './movie.mjs';

const ACTIVE = 0x08051bd8;
const QUERY = 0x08051b70;
const PALETTE_REQUEST = 0x08049cb8;
const TETHER = 0x02000488;
const TETHER_POSITION = 0x50;
const RING_POSITION = 0xac;
const RING_LATCH = 0xa8;

function resultKind(value, position) {
  if (value === 0) return 'zero';
  if (value === 1) return 'one';
  assert(position && value === position, 'Unexpected proximity return value');
  return 'position';
}

function eventLog({ from, through }) {
  let seen = null;
  const events = [];
  return {
    watching: tick => tick >= from && tick < through,
    record(tick, ring, data) {
      if (seen === null) seen = ring;
      assert.equal(ring, seen, 'More than one active ring in the observation window');
      events.push({ tick, ...data });
    },
    events,
  };
}

async function observePort(replay, watch, fields, wasm) {
  const log = eventLog(watch);
  let active = null;
  let query = null;
  const samples = await playPort(replay, wasm, fields, (g, tick) => {
    g.on(ACTIVE, ([ring]) => { if (log.watching(tick())) active = ring; });
    g.on(ACTIVE, () => { active = null; }, { exit: true });
    g.on(QUERY, ([ring]) => {
      if (active === null) return;
      assert.equal(ring, active, 'Proximity query used a different ring');
      assert.equal(query, null, 'Nested proximity query');
      const tether = g.u32(TETHER);
      const position = tether && tether + TETHER_POSITION;
      const axes = position ? [0, 4].map(i =>
        Math.abs(g.s16(position + i) - g.s16(ring + RING_POSITION + i))) : null;
      query = { position, axes, latched: Boolean(g.u16(ring + RING_LATCH)) };
    });
    g.on(QUERY, ([value]) => {
      if (query === null) return;
      const { position, ...observation } = query;
      log.record(tick(), active, { ...observation, result: resultKind(value, position) });
      query = null;
    }, { exit: true });
    g.on(PALETTE_REQUEST, ([blend]) => {
      if (active !== null) log.record(tick(), active, { blend });
    });
  });
  assert.equal(query, null, 'Port did not finish a proximity query');
  return { samples, events: log.events };
}

function observeRom(replay, watch, fields, out) {
  const { samples, events } = playRom(replay, out, fields, [
    ['query', QUERY], ['axes', QUERY + 0x3e], ['return', QUERY + 0x5e],
    ['paletteEnter', ACTIVE + 0x3c], ['paletteLeave', ACTIVE + 0x9c],
  ]);
  const log = eventLog(watch);
  let query = null;
  for (const { tick, name, args } of events) {
    if (!log.watching(tick)) continue;
    const [r0, , r2, , r4, r5] = args;
    const lr = args[14];
    if (name === 'query' && (lr === 0x08051bed || lr === 0x08051c5b)) {
      assert.equal(query, null, 'Nested ROM proximity query');
      query = { ring: r0, latched: lr === 0x08051c5b, axes: null, position: 0 };
    } else if (name === 'axes' && query !== null) {
      assert.equal(r5, query.ring);
      query.axes = [r4, r2];
      query.position = r0;
    } else if (name === 'return' && query !== null) {
      assert.equal(r5, query.ring);
      const { ring, position, ...observation } = query;
      log.record(tick, ring, { ...observation, result: resultKind(r0, position) });
      query = null;
    } else if (name === 'paletteEnter' || name === 'paletteLeave') {
      assert.equal(r0, name === 'paletteEnter' ? 1 : 0);
      log.record(tick, r4, { blend: r0 });
    }
  }
  assert.equal(query, null, 'ROM did not finish a proximity query');
  return { samples, events: log.events };
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/tether-ring.mjs RECIPE OUT [WASM]');
  const replay = loadMovie(file);
  const { tetherRingV1: watch } = replay.movie;
  assert(watch && Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.through === replay.keys.length - 1 && watch.from < watch.through, 'Invalid closing poll');
  assert(watch.outcomes?.length && watch.outcomes.every(event =>
    event.tick >= watch.from && event.tick < watch.through), 'Missing reviewed outcomes before the closing poll');
  const fields = watch.equipment ? [[0x50, 2], [0x68, 2]] : [];

  fs.mkdirSync(out, { recursive: true });
  const port = await observePort(replay, watch, fields, wasm);
  fs.writeFileSync(path.join(out, 'port.json'), JSON.stringify(port) + '\n');
  const rom = observeRom(replay, watch, fields, out);
  fs.writeFileSync(path.join(out, 'rom.json'), JSON.stringify(rom) + '\n');
  verifySamples(port.samples, rom.samples, replay.keys, watch.scene);
  for (const { tick, selectedSlot, swordIndex } of watch.equipment ?? []) {
    const [, scene, slot, index] = port.samples[tick] ?? [];
    assert.deepEqual([scene, slot, index], [watch.scene, selectedSlot, swordIndex],
      `Unexpected equipment at poll ${tick}`);
  }
  compare(port.events, rom.events, 'Tether ring outcome differs');
  for (const event of watch.outcomes)
    assert(port.events.some(row => isDeepStrictEqual(row, event)),
      `Missing reviewed ring outcome: ${JSON.stringify(event)}`);
  console.log(`${file}: matched ${watch.outcomes.length} reviewed tether ring outcomes through poll ${watch.through}`);
}

await main();

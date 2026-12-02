// Run an ordinary movie on fresh engines and compare the native ring updates.
// The ledger separately verifies its full gameplay projection and entry maps.
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { isDeepStrictEqual } from 'node:util';
import { openSession } from '../../../port/agent/session.mjs';
import { holdTicks, runRom } from '../../autopilot/lib/rom.mjs';

const INPUT = 0x08219b24;
const ACTIVE = 0x08051bd8;
const QUERY = 0x08051b70;
const PALETTE_REQUEST = 0x08049cb8;
const TETHER = 0x02000488;
const GAME_STATE = 0x02000710;
const TETHER_POSITION = 0x50;
const RING_POSITION = 0xac;
const RING_LATCH = 0xa8;

const readJSON = file => JSON.parse(fs.readFileSync(file));
const expand = runs => runs.flatMap(([mask, count]) => Array(count).fill(mask));

function resultKind(value, position) {
  if (value === 0) return 'zero';
  if (value === 1) return 'one';
  assert(position && value === position, 'Unexpected proximity return value');
  return 'position';
}

function eventLog(from, through) {
  let tick = -1;
  let seen = null;
  const events = [];
  return {
    poll: () => ++tick,
    count: () => tick + 1,
    watching: () => tick >= from && tick < through,
    record(ring, data) {
      if (seen === null) seen = ring;
      assert.equal(ring, seen, 'More than one active ring in the observation window');
      events.push({ tick, ...data });
    },
    events,
  };
}

async function playPort(battery, movie, frames, watch, wasm) {
  const log = eventLog(watch.from, watch.through);
  const samples = [];
  let active = null;
  let query = null;
  let fault = null;
  const session = await openSession({
    save: battery, wasm, movie: frames, time: movie.time, solar: movie.initialSolar,
    print: line => { if (/^\[(?:fatal|hook )/.test(line)) fault ??= line; },
    onBoot(g) {
      const u32 = addr => g.u32(addr);
      g.on(INPUT, () => {
        log.poll();
        const state = u32(GAME_STATE);
        const sample = [~g.u16(0x04000130) & 1023, state ? u32(state + 0x5a4) : 0];
        if (watch.equipment) sample.push(...[0x50, 0x68].map(offset => state ? g.s16(state + offset) : 0));
        samples.push(sample);
      });
      g.on(ACTIVE, ([ring]) => { if (log.watching()) active = ring; });
      g.on(ACTIVE, () => { active = null; }, { exit: true });
      g.on(QUERY, ([ring]) => {
        if (active === null) return;
        assert.equal(ring, active, 'Proximity query used a different ring');
        assert.equal(query, null, 'Nested proximity query');
        const tether = u32(TETHER);
        const position = tether && tether + TETHER_POSITION;
        const axes = position ? [0, 4].map(i =>
          Math.abs(g.s16(position + i) - g.s16(ring + RING_POSITION + i))) : null;
        query = { position, axes, latched: Boolean(g.u16(ring + RING_LATCH)) };
      });
      g.on(QUERY, ([value]) => {
        if (query === null) return;
        const { position, ...observation } = query;
        log.record(active, { ...observation, result: resultKind(value, position) });
        query = null;
      }, { exit: true });
      g.on(PALETTE_REQUEST, ([blend]) => {
        if (active !== null) log.record(active, { blend });
      });
    },
  });
  session.run(function* () {});
  assert.equal(fault, null, 'Port fault or observer hook failure');
  assert.equal(session.frame, frames.length, 'Port movie ended early');
  assert.equal(query, null, 'Port did not finish a proximity query');
  return { events: log.events, samples };
}

function readRomEvents(dump, watch, polls) {
  const log = eventLog(watch.from, watch.through);
  let query = null;
  for (const line of dump.trimEnd().split('\n').slice(1)) {
    const [, , , name, , mode, ...registers] = line.split('\t');
    assert.equal(mode, 'thumb');
    const [r0, , r2, , r4, r5, , , , , , , , , lr] = registers.map(word => Number.parseInt(word, 16));
    if (name === 'poll') log.poll();
    if (!log.watching()) continue;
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
      log.record(ring, { ...observation, result: resultKind(r0, position) });
      query = null;
    } else if (name === 'paletteEnter' || name === 'paletteLeave') {
      assert.equal(r0, name === 'paletteEnter' ? 1 : 0);
      log.record(r4, { blend: r0 });
    }
  }
  assert.equal(log.count(), polls, 'ROM poll count differs from the recipe');
  assert.equal(query, null, 'ROM did not finish a proximity query');
  return log.events;
}

function playRom(battery, movie, keys, watch, out) {
  const script = path.join(out, 'harness.txt');
  const probes = [
    ['poll', INPUT], ['query', QUERY],
    ['axes', QUERY + 0x3e], ['return', QUERY + 0x5e],
    ['paletteEnter', ACTIVE + 0x3c], ['paletteLeave', ACTIVE + 0x9c],
  ];
  const equipment = watch.equipment ? ',02000710+50:2,02000710+68:2' : '';
  fs.writeFileSync(script, [
    'trace off', `rtc ${Date.parse(movie.time) / 1000}`, `lux ${movie.initialSolar}`,
    `fasttick ${INPUT.toString(16)}`,
    `tickdump samples 0:${keys.length} keyinput,02000710+5a4:4${equipment}`,
    ...probes.map(([name, address]) => `probe ${name} ${address.toString(16)}`),
    ...holdTicks(keys), '',
  ].join('\n'));
  runRom(script, out, { save: battery, render: false, timeout: 240_000 });
  const bytes = fs.readFileSync(path.join(out, 'samples.bin'));
  const stride = watch.equipment ? 10 : 6;
  assert.equal(bytes.length, keys.length * stride, 'Incomplete ROM samples');
  const samples = keys.map((_, i) => {
    const start = i * stride;
    const sample = [~bytes.readUInt16LE(start) & 1023, bytes.readUInt32LE(start + 2)];
    if (watch.equipment) sample.push(bytes.readInt16LE(start + 6), bytes.readInt16LE(start + 8));
    return sample;
  });
  const events = readRomEvents(fs.readFileSync(path.join(out, 'probes.tsv'), 'utf8'), watch, keys.length);
  return { events, samples };
}

function compare(actual, expected, label) {
  let index = actual.findIndex((value, i) => !isDeepStrictEqual(value, expected[i]));
  if (index < 0 && actual.length < expected.length) index = actual.length;
  assert(index < 0,
    `${label} at index ${index}: port ${JSON.stringify(actual[index])}, ROM ${JSON.stringify(expected[index])}`);
}

async function main() {
  const [file, out, wasm] = process.argv.slice(2);
  assert(file && out, 'Usage: node tools/portcov/conformance/tether-ring.mjs RECIPE OUT [WASM]');
  const movie = readJSON(file);
  const { save, tetherRingV1: watch } = movie;
  assert(watch && save && /^\d{4}$/.test(save.checkpoint), 'A tether-ring recipe needs a bank battery');
  assert(!('solarBaseline' in save) && !movie.commands?.length && !movie.solar?.length,
    'The ring observer expects an unedited battery, fixed sensor and controller-only play');
  assert(!Number.isNaN(Date.parse(movie.time)) && Number.isInteger(movie.initialSolar) &&
    movie.initialSolar >= 0 && movie.initialSolar <= 255, 'Declare the clock and sensor');
  const battery = path.join('build', 'saves', `${save.checkpoint}.sav`);
  const expected = readJSON('tools/portcov/bank.json').find(row => row.checkpoint === save.checkpoint);
  assert.equal(save.sha256, expected?.sha256, 'Recipe battery is absent from the pinned bank');
  assert.equal(createHash('sha256').update(fs.readFileSync(battery)).digest('hex'), save.sha256, 'Wrong battery');
  const frames = expand(movie.keyRuns), keys = expand(movie.tickKeyRuns);
  assert(Number.isInteger(watch.from) && watch.from >= 0 &&
    watch.through === keys.length - 1 && watch.from < watch.through, 'Invalid closing poll');
  assert(watch.outcomes?.length && watch.outcomes.every(event =>
    event.tick >= watch.from && event.tick < watch.through), 'Missing reviewed outcomes before the closing poll');

  fs.mkdirSync(out, { recursive: true });
  const port = await playPort(battery, movie, frames, watch, wasm);
  fs.writeFileSync(path.join(out, 'port.json'), JSON.stringify(port) + '\n');
  const rom = playRom(battery, movie, keys, watch, out);
  fs.writeFileSync(path.join(out, 'rom.json'), JSON.stringify(rom) + '\n');
  assert.deepEqual(port.samples.map(row => row[0]), keys, 'Port sampled an unexpected controller mask');
  assert.deepEqual(rom.samples.map(row => row[0]), keys, 'ROM sampled an unexpected controller mask');
  compare(port.samples, rom.samples, 'Input, scene or equipment differs at poll');
  assert.equal(port.samples[watch.through][1], watch.scene, 'Wrong scene at the closing observation');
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

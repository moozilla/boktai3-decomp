// Verify the authored observations in a controller-only real-scene recipe.
// The ledger separately validates the full per-poll projection and entry sets.
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { setFlagsFromString } from 'node:v8';
import { cablePeerLine, openSession } from '../../port/agent/session.mjs';
import { holdTicks, runRom } from '../autopilot/lib/rom.mjs';
import { GAME_STATE, INPUT, customRegion, isCustomField, ramSizes, readCustomField, sceneObservers as fields }
  from './scene_observers.mjs';

function expand(runs) {
  assert(Array.isArray(runs) && runs.length, 'Expected controller input runs');
  return runs.flatMap(([key, count]) => {
    assert(Number.isInteger(key) && key >= 0 && key <= 1023, 'Invalid controller mask');
    assert(Number.isSafeInteger(count) && count > 0, 'Invalid controller run length');
    return Array(count).fill(key);
  });
}

const [recipePath, wasm] = process.argv.slice(2);
assert(recipePath, 'Usage: verify-scene-outcome.mjs RECIPE [WASM]');
const recipe = JSON.parse(fs.readFileSync(recipePath));
const { save: spec, outcome, time, initialSolar: solar, solar: solarLog = [] } = recipe;
const layout = fields[outcome?.observer];
assert(Array.isArray(layout), 'The recipe needs a known scene observer');
assert(!recipe.commands?.length, 'This observer expects controller input without script commands');
assert(/^\d{4}$/.test(spec?.checkpoint ?? ''), 'Expected a bank checkpoint');
assert(Number.isFinite(Date.parse(time)) && Number.isInteger(solar) && solar >= 0 && solar <= 255,
  'The recipe must fix the clock and initial raw sensor');
const save = path.join('build/portcov/bank', spec.checkpoint + '.sav');
assert.equal(createHash('sha256').update(fs.readFileSync(save)).digest('hex'), spec.sha256,
  'Battery differs from the recipe digest');

const movie = expand(recipe.keyRuns);
const keys = expand(recipe.tickKeyRuns);
const skipped = new Set(recipe.skipPollFrames);
const pollFrames = movie.flatMap((_, frame) => skipped.has(frame) ? [] : [frame]);
assert.deepEqual(pollFrames.map(frame => movie[frame]), keys, 'Recorded frame and poll inputs disagree');
assert(Array.isArray(solarLog), 'Expected an array of solar sensor changes');
for (let i = 0; i < solarLog.length; i++) {
  const change = solarLog[i];
  assert(Array.isArray(change) && change.length === 2, 'Expected a solar frame and reading');
  const [frame, reading] = change;
  assert(Number.isInteger(frame) && frame > (solarLog[i - 1]?.[0] ?? -1) && frame < movie.length,
    'Solar changes must be ordered within the recorded frames');
  assert(Number.isInteger(reading) && reading >= 0 && reading <= 255, 'Invalid raw sensor reading');
}

const samples = outcome.samples;
assert(Array.isArray(samples) && samples.length >= 2, 'The outcome needs an initial and final state');
// Chained-pointer, task and fixed-address fields (scene_observers.mjs) have a harness region of
// their own and no base pointer; both engines store their raw bytes, zeros when a link is absent.
const bases = [...new Set(layout.filter(field => !field.pointer && !isCustomField(field))
  .map(({ base = GAME_STATE }) => base))];
const width = bases.length * 4 + layout.reduce((size, field) => size + field.bytes, 0);
for (let i = 0; i < samples.length; i++) {
  const { tick, ...values } = samples[i];
  assert(Number.isInteger(tick) && tick > (samples[i - 1]?.tick ?? -1) && tick < keys.length,
    'Outcome samples must be ordered within the recorded polls');
  assert.deepEqual(Object.keys(values).sort(), layout.map(field => field.name).sort(), 'Unknown outcome fields');
  assert(Object.values(values).every(Number.isInteger), 'Expected integer outcome values');
}
const first = samples[0].tick, end = keys.length;
assert.equal(samples.at(-1).tick, end - 1, 'The final outcome must close the interval');

function inRam(pointer, base) {
  return pointer >= 0x02000000 && pointer + ramSizes.get(base) <= 0x02040000;
}

function check(engine, records) {
  assert.equal(records.length, (end - first) * width, `${engine} outcome window ended early`);
  for (const expected of samples) {
    const { tick } = expected;
    let off = (tick - first) * width;
    for (const base of bases) {
      const pointer = records.readUInt32LE(off);
      assert(inRam(pointer, base), `${engine} observer source ${base.toString(16)} is absent at poll ${tick}`);
      off += 4;
    }
    const actual = { tick };
    for (const field of layout) {
      const { name, bytes, read, mask, pointer } = field;
      const value = records[read](off);
      if (pointer && !isCustomField(field)) {
        assert(value === 0 || (value >= 0x02000000 && value <= 0x0203ffe8 && value % 4 === 0),
          `${engine} invalid task pointer at poll ${tick}`);
        actual[name] = Number(value !== 0);
      } else {
        actual[name] = mask === undefined ? value : value & mask;
      }
      off += bytes;
    }
    assert.deepEqual(actual, expected, `${engine} differs from ${outcome.observer} at poll ${tick}`);
  }
}

setFlagsFromString('--wasm-enforce-bounds-checks');
const port = Buffer.alloc((end - first) * width);
let polls = 0;
const session = await openSession({ wasm, save, time, solar, solarLog, movie, cablePeer: recipe.cablePeer,
  solarIrqs: recipe.solarIrqs, vblanks: recipe.vblanks?.waits,
  print(line) {
    assert(!line.startsWith('[fatal]'), line);
  },
  onBoot(g, host) {
    const memory = Buffer.from(host.memory.buffer);
    const view = new DataView(host.memory.buffer);
    g.on(INPUT, () => {
      const tick = polls++;
      assert.equal((~memory.readUInt16LE(0x04000130)) & 1023, keys[tick], `Port input differs at poll ${tick}`);
      if (tick < first) return;
      let off = (tick - first) * width;
      const pointers = new Map();
      for (const base of bases) {
        const pointer = memory.readUInt32LE(base);
        pointers.set(base, pointer);
        port.writeUInt32LE(pointer, off);
        off += 4;
      }
      for (const field of layout) {
        const { base = GAME_STATE, offset, bytes, pointer } = field;
        if (isCustomField(field)) {
          port.writeUIntLE(readCustomField(view, field), off, bytes);
        } else if (pointer) {
          memory.copy(port, off, pointer, pointer + bytes);
        } else {
          const root = pointers.get(base);
          if (inRam(root, base)) memory.copy(port, off, root + offset, root + offset + bytes);
        }
        off += bytes;
      }
    });
  },
});
session.run(function* () {});
assert.equal(session.frame, movie.length, 'Port stopped before completing the movie');
assert.equal(polls, end, 'Port did not complete the input-poll interval');
check('Port', port);

const out = path.join('build/portcov/scene-outcomes', path.basename(recipePath, '.json'));
fs.mkdirSync(out, { recursive: true });
const regions = [
  ...bases.map(base => `${base.toString(16)}:4`),
  ...layout.map(field => {
    const { base = GAME_STATE, offset, bytes, pointer } = field;
    if (isCustomField(field)) return customRegion(field);
    return pointer ? `${pointer.toString(16)}:${bytes.toString(16)}` :
      `${base.toString(16)}+${offset.toString(16)}:${bytes.toString(16)}`;
  }),
];
const lines = [
  'trace off', ...(recipe.cablePeer === undefined ? [] : [cablePeerLine(recipe.cablePeer)]), `rtc ${Math.floor(Date.parse(time) / 1000)}`, `lux ${solar}`,
  `fasttick ${INPUT.toString(16)}`, `tickdump outcome ${first}:${end} ${regions.join(',')}`,
];
let start = 0;
for (const [frame, reading] of solarLog) {
  let stop = start;
  while (stop < keys.length && pollFrames[stop] < frame) stop++;
  if (stop === keys.length) break;
  lines.push(...holdTicks(keys.slice(start, stop)), `lux ${reading}`);
  start = stop;
}
const script = [...lines, ...holdTicks(keys.slice(start)), ''].join('\n');
const scriptPath = path.join(out, 'harness.txt');
fs.writeFileSync(scriptPath, script);
runRom(scriptPath, out, { save, render: false, timeout: Math.max(45_000, movie.length * 20) });
const original = fs.readFileSync(path.join(out, 'outcome.bin'));
check('ROM', original);
if (outcome.observer === 'bike-lobby-v1') {
  // The game allocates the session on each engine. Compare its fields at
  // every poll in the witness, allowing the heap addresses to differ.
  for (let tick = first; tick < end; tick++) {
    const start = (tick - first) * width + 4 * bases.length;
    const stop = (tick - first + 1) * width;
    assert.deepEqual(port.subarray(start, stop), original.subarray(start, stop),
      `Cable session differs at poll ${tick}`);
  }
  console.log(`Cable session matched on all ${end - first} polls from ${first} through ${end - 1}`);
}
console.log(`${outcome.observer}: both engines matched ${samples.length} reviewed observations through poll ${end - 1}`);

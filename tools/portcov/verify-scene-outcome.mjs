// Verify the authored observations in a controller-only real-scene recipe.
// The ledger separately validates the full per-poll projection and entry sets.
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { setFlagsFromString } from 'node:v8';
import { openSession } from '../../port/agent/session.mjs';
import { holdTicks, runRom } from '../autopilot/lib/rom.mjs';

const GAME_STATE = 0x02000710;
const SCRIPT_LOCALS = 0x02000700;
const GAME_VARIABLES = 0x02000708;
const FLOOR_SWITCH_MANAGER = 0x020001a8;
const SCRIPTED_ACTOR_CONTROLLER = 0x020003c8;
const SOLAR_ROOT_MANAGER = 0x02000258;
const PILE_DRIVER = 0x020004a4;
const INPUT = 0x08219b24;
const ramSizes = new Map([
  [GAME_STATE, 0x898], [SCRIPT_LOCALS, 0x400], [GAME_VARIABLES, 0x400], [FLOOR_SWITCH_MANAGER, 0x49c],
  [SOLAR_ROOT_MANAGER, 0x4c0], [PILE_DRIVER, 0x17e4],
]);
const scene = { name: 'scene', offset: 0x5a4, bytes: 4, read: 'readUInt32LE' };
const cutsceneStep = { name: 'cutsceneStep', base: SCRIPT_LOCALS, offset: 0x119, bytes: 1, read: 'readUInt8' };
const entrance = { name: 'entrance', base: GAME_VARIABLES, offset: 0x70, bytes: 1, read: 'readUInt8' };
const story = { name: 'story', base: GAME_VARIABLES, offset: 0x3c, bytes: 2, read: 'readUInt16LE' };
const endingFlags = { name: 'endingFlags', offset: 0x75e, bytes: 1, read: 'readUInt8', mask: 0x0f };
const fields = {
  'solar-bank-v1': [
    scene,
    { name: 'wallet', offset: 0x77c, bytes: 4, read: 'readInt32LE' },
    { name: 'bank', offset: 0x7b0, bytes: 2, read: 'readInt16LE' },
  ],
  'dark-loan-v1': [
    scene,
    { name: 'energy', offset: 0x2c, bytes: 2, read: 'readUInt16LE' },
    { name: 'loanBalance', offset: 0x50c, bytes: 4, read: 'readInt32LE' },
    { name: 'loanTotal', offset: 0x51c, bytes: 4, read: 'readInt32LE' },
  ],
  'lifeless-town-switch-v1': [
    scene,
    { name: 'firstPlate', base: SCRIPT_LOCALS, offset: 0xf0, bytes: 1, read: 'readUInt8' },
    { name: 'secondPlate', base: SCRIPT_LOCALS, offset: 0x2ad, bytes: 1, read: 'readUInt8' },
    { name: 'firstPlateId', base: FLOOR_SWITCH_MANAGER, offset: 0x60, bytes: 4, read: 'readUInt32LE' },
    { name: 'secondPlateId', base: FLOOR_SWITCH_MANAGER, offset: 0xf0, bytes: 4, read: 'readUInt32LE' },
    { name: 'firstPlateFlags', base: FLOOR_SWITCH_MANAGER, offset: 0xa0, bytes: 2, read: 'readUInt16LE' },
    { name: 'secondPlateFlags', base: FLOOR_SWITCH_MANAGER, offset: 0x130, bytes: 2, read: 'readUInt16LE' },
  ],
  'coffin-bike-coach-v1': [
    scene,
    { name: 'pendingChoice', base: SCRIPT_LOCALS, offset: 0x1d4, bytes: 2, read: 'readUInt16LE' },
  ],
  'san-miguel-storage-v1': [
    scene,
    { name: 'carriedSlot0', offset: 0xa0, bytes: 2, read: 'readInt16LE' },
    { name: 'storedSlot23', offset: 0xce, bytes: 2, read: 'readInt16LE' },
  ],
  'san-miguel-storage-equipment-v1': [
    scene,
    { name: 'carriedSlot0', offset: 0x1c0, bytes: 1, read: 'readUInt8' },
    { name: 'carriedSlot1', offset: 0x1d0, bytes: 1, read: 'readUInt8' },
    { name: 'storedSlot0', offset: 0x2c0, bytes: 1, read: 'readUInt8' },
    { name: 'equippedSlot', offset: 0x68, bytes: 2, read: 'readInt16LE' },
  ],
  'san-miguel-kuro-v1': [
    scene,
    { name: 'houseMode', base: GAME_VARIABLES, offset: 0x178, bytes: 1, read: 'readUInt8' },
    { name: 'hasSpoken', base: SCRIPT_LOCALS, offset: 0xff, bytes: 1, read: 'readUInt8', mask: 0x20 },
  ],
  'san-miguel-kuro-return-v1': [
    scene, cutsceneStep,
    { name: 'valuableSlot2', offset: 0x83c, bytes: 2, read: 'readInt16LE' },
  ],
  'san-miguel-first-house-visit-v1': [scene, entrance, cutsceneStep],
  'options-tutorial-otenko-v1': [
    scene,
    { name: 'demoSource', base: GAME_VARIABLES, offset: 0x29e, bytes: 1, read: 'readUInt8' },
    { name: 'chapter', base: GAME_VARIABLES, offset: 0x29f, bytes: 1, read: 'readUInt8' },
    { name: 'controllerPresent', pointer: SCRIPTED_ACTOR_CONTROLLER, bytes: 4, read: 'readUInt32LE' },
  ],
  'lifeless-town-trinity-v1': [
    scene,
    cutsceneStep,
    { name: 'talkFlag', base: SCRIPT_LOCALS, offset: 0xf0, bytes: 1, read: 'readUInt8' },
  ],
  'white-forest-trinity-wall-v1': [
    scene, entrance, story,
    { name: 'frameSlot4', offset: 0x4c8, bytes: 2, read: 'readUInt16LE' },
  ],
  'hresvelgr-lift-arrival-v1': [scene, entrance, story],
  'hresvelgr-solar-roots-v1': [
    scene,
    // SolarRootManager entries start at 0x5c and use a 0x118-byte stride.
    { name: 'westHits', base: SOLAR_ROOT_MANAGER, offset: 0x26c, bytes: 2, read: 'readUInt16LE' },
    { name: 'westState', base: SOLAR_ROOT_MANAGER, offset: 0x276, bytes: 1, read: 'readUInt8' },
    { name: 'centerHits', base: SOLAR_ROOT_MANAGER, offset: 0x384, bytes: 2, read: 'readUInt16LE' },
    { name: 'centerState', base: SOLAR_ROOT_MANAGER, offset: 0x38e, bytes: 1, read: 'readUInt8' },
  ],
  'hresvelgr-trinity-warning-v1': [
    scene,
    { name: 'trinityHits', base: SCRIPT_LOCALS, offset: 0x89, bytes: 1, read: 'readUInt8' },
    { name: 'warningActive', base: SCRIPT_LOCALS, offset: 0x221, bytes: 1, read: 'readUInt8', mask: 0x40 },
  ],
  'ratatosk-pile-driver-v1': [
    scene, story,
    { name: 'resourceIndex', base: PILE_DRIVER, offset: 0x133a, bytes: 1, read: 'readUInt8' },
    { name: 'phase', base: PILE_DRIVER, offset: 0x4fc, bytes: 2, read: 'readUInt16LE' },
    { name: 'activeGenerators', base: PILE_DRIVER, offset: 0x1f, bytes: 1, read: 'readUInt8' },
    { name: 'darkness', offset: 0x618, bytes: 4, read: 'readInt32LE' },
    { name: 'sunLevel', offset: 0x876, bytes: 2, read: 'readInt16LE' },
  ],
  'lost-paradise-carmilla-v1': [scene, cutsceneStep, story],
  'best-ending-otenko-v1': [scene, entrance, story, endingFlags],
  'credits-new-cycle-v1': [
    scene, entrance, story, endingFlags,
    { name: 'clearCount', offset: 0x59e, bytes: 2, read: 'readUInt16LE' },
  ],
  'san-miguel-weapon-shop-v1': [
    scene,
    { name: 'equipmentSlot0', offset: 0x1c0, bytes: 1, read: 'readUInt8' },
    { name: 'equipmentSlot5', offset: 0x210, bytes: 1, read: 'readUInt8' },
    { name: 'equipmentSlot6', offset: 0x220, bytes: 1, read: 'readUInt8' },
    { name: 'shopBalance', offset: 0x7b0, bytes: 2, read: 'readUInt16LE' },
  ],
  'san-miguel-forge-v1': [
    scene,
    { name: 'forgeCount', offset: 0x664, bytes: 2, read: 'readUInt16LE' },
    { name: 'equipmentCondition', offset: 0x1c2, bytes: 2, read: 'readUInt16LE' },
    { name: 'closePresses', base: GAME_VARIABLES, offset: 0x2b4, bytes: 2, read: 'readUInt16LE' },
    { name: 'missedPresses', base: GAME_VARIABLES, offset: 0x2b6, bytes: 2, read: 'readUInt16LE' },
  ],
  'san-miguel-forge-tutorial-v1': [scene, entrance],
  'san-miguel-monster-book-v1': [scene, entrance],
};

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
const bases = [...new Set(layout.filter(field => !field.pointer).map(({ base = GAME_STATE }) => base))];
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
    for (const { name, bytes, read, mask, pointer } of layout) {
      const value = records[read](off);
      if (pointer) {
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
const session = await openSession({ wasm, save, time, solar, solarLog, movie,
  print(line) {
    assert(!line.startsWith('[fatal]'), line);
  },
  onBoot(g, host) {
    const memory = Buffer.from(host.memory.buffer);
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
      for (const { base = GAME_STATE, offset, bytes, pointer } of layout) {
        if (pointer) {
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
  ...layout.map(({ base = GAME_STATE, offset, bytes, pointer }) =>
    pointer ? `${pointer.toString(16)}:${bytes.toString(16)}` :
      `${base.toString(16)}+${offset.toString(16)}:${bytes.toString(16)}`),
];
const lines = [
  'trace off', `rtc ${Math.floor(Date.parse(time) / 1000)}`, `lux ${solar}`,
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
check('ROM', fs.readFileSync(path.join(out, 'outcome.bin')));
console.log(`${outcome.observer}: both engines matched ${samples.length} reviewed observations through poll ${end - 1}`);

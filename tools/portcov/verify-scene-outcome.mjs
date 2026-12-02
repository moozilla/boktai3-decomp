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
const INPUT = 0x08219b24;
const fields = {
  'solar-bank-v1': [
    { name: 'scene', offset: 0x5a4, bytes: 4, read: 'readUInt32LE' },
    { name: 'wallet', offset: 0x77c, bytes: 4, read: 'readInt32LE' },
    { name: 'bank', offset: 0x7b0, bytes: 2, read: 'readInt16LE' },
  ],
  'dark-loan-v1': [
    { name: 'scene', offset: 0x5a4, bytes: 4, read: 'readUInt32LE' },
    { name: 'energy', offset: 0x2c, bytes: 2, read: 'readUInt16LE' },
    { name: 'loanBalance', offset: 0x50c, bytes: 4, read: 'readInt32LE' },
    { name: 'loanTotal', offset: 0x51c, bytes: 4, read: 'readInt32LE' },
  ],
  'nidhoggr-contact-v1': [
    { name: 'scene', offset: 0x5a4, bytes: 4, read: 'readUInt32LE' },
    { name: 'savedLife', offset: 0x28, bytes: 2, read: 'readInt16LE' },
  ],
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
const { save: spec, outcome, time, initialSolar: solar } = recipe;
const layout = fields[outcome?.observer];
assert(Array.isArray(layout), 'The recipe needs a known scene observer');
assert(!recipe.commands?.length && !recipe.solar?.length, 'This observer expects controller input and a fixed sensor');
assert(/^\d{4}$/.test(spec?.checkpoint ?? ''), 'Expected a bank checkpoint');
assert(Number.isFinite(Date.parse(time)) && Number.isInteger(solar) && solar >= 0 && solar <= 255,
  'The recipe must fix the clock and initial raw sensor');
const save = path.join('build/portcov/bank', spec.checkpoint + '.sav');
assert.equal(createHash('sha256').update(fs.readFileSync(save)).digest('hex'), spec.sha256,
  'Battery differs from the recipe digest');

const movie = expand(recipe.keyRuns);
const keys = expand(recipe.tickKeyRuns);
const skipped = new Set(recipe.skipPollFrames);
assert.deepEqual(movie.filter((_, frame) => !skipped.has(frame)), keys, 'Recorded frame and poll inputs disagree');

const samples = outcome.samples;
assert(Array.isArray(samples) && samples.length >= 2, 'The outcome needs an initial and final state');
const width = 4 + layout.reduce((size, field) => size + field.bytes, 0);
for (let i = 0; i < samples.length; i++) {
  const { tick, ...values } = samples[i];
  assert(Number.isInteger(tick) && tick > (samples[i - 1]?.tick ?? -1) && tick < keys.length,
    'Outcome samples must be ordered within the recorded polls');
  assert.deepEqual(Object.keys(values).sort(), layout.map(field => field.name).sort(), 'Unknown outcome fields');
  assert(Object.values(values).every(Number.isInteger), 'Expected integer outcome values');
}
const first = samples[0].tick, end = keys.length;
assert.equal(samples.at(-1).tick, end - 1, 'The final outcome must close the interval');

function check(engine, records) {
  assert.equal(records.length, (end - first) * width, `${engine} outcome window ended early`);
  for (const expected of samples) {
    const { tick } = expected;
    let off = (tick - first) * width;
    const pointer = records.readUInt32LE(off);
    assert(pointer >= 0x02000000 && pointer + 0x858 <= 0x02040000,
      `${engine} game state is absent at poll ${tick}`);
    off += 4;
    const actual = { tick };
    for (const { name, bytes, read } of layout) {
      actual[name] = records[read](off);
      off += bytes;
    }
    assert.deepEqual(actual, expected, `${engine} differs from ${outcome.observer} at poll ${tick}`);
  }
}

setFlagsFromString('--wasm-enforce-bounds-checks');
const port = Buffer.alloc((end - first) * width);
let polls = 0;
const session = await openSession({ wasm, save, time, solar, movie,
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
      const pointer = memory.readUInt32LE(GAME_STATE);
      port.writeUInt32LE(pointer, off);
      if (pointer < 0x02000000 || pointer + 0x858 > 0x02040000) return;
      off += 4;
      for (const { offset, bytes } of layout) {
        memory.copy(port, off, pointer + offset, pointer + offset + bytes);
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
const regions = [`${GAME_STATE.toString(16)}:4`, ...layout.map(({ offset, bytes }) =>
  `${GAME_STATE.toString(16)}+${offset.toString(16)}:${bytes.toString(16)}`)];
const script = [
  'trace off', `rtc ${Math.floor(Date.parse(time) / 1000)}`, `lux ${solar}`,
  `fasttick ${INPUT.toString(16)}`, `tickdump outcome ${first}:${end} ${regions.join(',')}`,
  ...holdTicks(keys), '',
].join('\n');
const scriptPath = path.join(out, 'harness.txt');
fs.writeFileSync(scriptPath, script);
runRom(scriptPath, out, { save, render: false, timeout: Math.max(45_000, movie.length * 20) });
check('ROM', fs.readFileSync(path.join(out, 'outcome.bin')));
console.log(`${outcome.observer}: both engines matched ${samples.length} reviewed observations through poll ${end - 1}`);

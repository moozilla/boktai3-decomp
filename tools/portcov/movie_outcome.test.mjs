import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { test } from 'node:test';
import { movieOutcome } from './movie_outcome.mjs';

const gameSlot = 0x02000710, game = 0x02010000;
const checks = { name: 'Room entered', checks: [{ tick: 1, state: { scene: 3955 } }] };

test('the checked outcome must include the closing poll', () => {
  assert.throws(() => movieOutcome(checks, 3), /closing input poll/);
  assert.throws(() => movieOutcome({ name: 'unknown', checks: [
    { tick: 1, state: { arbitraryAddress: 0 } },
  ] }, 2), /Unknown movie outcome field/);
});

test('each engine must independently reach the expected outcome', t => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'portcov-outcome-'));
  t.after(() => fs.rmSync(dir, { recursive: true, force: true }));
  const dump = path.join(dir, 'movie-outcome.bin');
  const port = new DataView(new ArrayBuffer(game + 0x5a8));
  const rom = Buffer.alloc(8);
  const outcome = movieOutcome(checks, 2);

  assert.equal(outcome.verify(dir).engine, 'port');
  port.setUint32(gameSlot, game, true);
  port.setUint32(game + 0x5a4, 3955, true);
  outcome.capture(port, 1);
  rom.writeUInt32LE(game);
  rom.writeUInt32LE(3955, 4);
  fs.writeFileSync(dump, rom);
  assert.deepEqual(outcome.verify(dir), { outcome: 'Room entered' });

  rom.writeUInt32LE(3938, 4);
  fs.writeFileSync(dump, rom);
  assert.deepEqual(outcome.verify(dir), {
    status: 'outcome-failed', through: -1, outcome: 'Room entered',
    engine: 'ROM', tick: 1, field: 'scene', expected: 3955, observed: 3938,
  });

  rom.writeUInt32LE(0);
  rom.writeUInt32LE(3955, 4);
  fs.writeFileSync(dump, rom);
  assert.equal(outcome.verify(dir).observed, null);
  fs.writeFileSync(dump, rom.subarray(0, 4));
  assert.throws(() => outcome.verify(dir), /Missing ROM movie-outcome/);
  outcome.clearRom(dir);
  assert.equal(fs.existsSync(dump), false);
});

test('sparse outcomes decode one ordered row per selected poll', t => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'portcov-outcome-'));
  t.after(() => fs.rmSync(dir, { recursive: true, force: true }));
  const dump = path.join(dir, 'movie-outcome.bin');
  const port = new DataView(new ArrayBuffer(game + 0x5a8));
  port.setUint32(gameSlot, game, true);
  const selected = [1, 400, 10000].map((tick, i) => ({ tick, state: { scene: 3949 + i } }));
  const outcome = movieOutcome({ name: 'Area traversal', checks: selected }, 10001);
  assert.match(outcome.command, /^tickdump movie-outcome 1,400,10000 /);

  const rom = Buffer.alloc(8 * selected.length);
  for (const [i, { tick, state }] of selected.entries()) {
    port.setUint32(game + 0x5a4, state.scene, true);
    outcome.capture(port, tick);
    rom.writeUInt32LE(game, 8 * i);
    rom.writeUInt32LE(state.scene, 8 * i + 4);
  }
  fs.writeFileSync(dump, rom);
  assert.deepEqual(outcome.verify(dir), { outcome: 'Area traversal' });
  rom.writeUInt32LE(3949, 12);
  fs.writeFileSync(dump, rom);
  assert.equal(outcome.verify(dir).tick, 400);
});

test('large schedules retain the range command', () => {
  const checks = Array.from({ length: 300 }, (_, tick) => ({ tick, state: { scene: 3955 } }));
  const outcome = movieOutcome({ name: 'Area traversal', checks }, checks.length);
  assert.match(outcome.command, /^tickdump movie-outcome 0:300 /);
});

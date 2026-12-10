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

test('a scene observer outcome reads its layout on both engines', t => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'portcov-observer-'));
  t.after(() => fs.rmSync(dir, { recursive: true, force: true }));
  const samples = [{ tick: 0, scene: 2147, wallet: 960, bank: 4137 },
    { tick: 1, scene: 2147, wallet: -4, bank: 4141 }];
  assert.throws(() => movieOutcome({ observer: 'solar-bank-v1', samples: [samples[0], { tick: 1, scene: 2147 }] }, 2),
    /must list exactly/);
  const outcome = movieOutcome({ observer: 'solar-bank-v1', samples }, 2);
  assert.match(outcome.command, /^tickdump movie-outcome 0,1 2000710:4,2000710\+5a4:4,2000710\+77c:4,2000710\+7b0:2$/);
  const port = new DataView(new ArrayBuffer(game + 0x800));
  port.setUint32(gameSlot, game, true);
  port.setUint32(game + 0x5a4, 2147, true);
  for (const [tick, wallet, bank] of [[0, 960, 4137], [1, -4, 4141]]) {
    port.setInt32(game + 0x77c, wallet, true);
    port.setInt16(game + 0x7b0, bank, true);
    outcome.capture(port, tick);
  }
  const rom = Buffer.alloc(28);
  for (const [row, wallet, bank] of [[0, 960, 4137], [1, -4, 4141]]) {
    rom.writeUInt32LE(game, row * 14);
    rom.writeUInt32LE(2147, row * 14 + 4);
    rom.writeInt32LE(wallet, row * 14 + 8);
    rom.writeInt16LE(bank, row * 14 + 12);
  }
  fs.writeFileSync(path.join(dir, 'movie-outcome.bin'), rom);
  assert.deepEqual(outcome.verify(dir), { outcome: 'solar-bank-v1' });
});

test('a dense tickdump line longer than 512 bytes fits the harness line buffer', () => {
  // Ledger 21: a 512-byte guard rejected 15 committed recipes (staged-registry-*, the Count's
  // bats) whose dense commands the harness had always read into its 16384-byte line.
  const recipe = JSON.parse(fs.readFileSync(new URL('./recipes/staged-registry-ghosts.json', import.meta.url)));
  const polls = Math.max(...recipe.outcome.samples.map(s => s.tick)) + 1;
  const outcome = movieOutcome(recipe.outcome, polls);
  assert.ok(outcome.command.length >= 512 && outcome.command.length < 16384);
  const harness = fs.readFileSync(new URL('../emu/harness.c', import.meta.url), 'utf8');
  assert.match(harness, /static char line\[16384\];/);
});

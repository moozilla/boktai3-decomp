import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { comparePolls } from './measure.mjs';

const spec = { size: 2, fields: [{ name: 'scene', size: 1 }, { name: 'keys', size: 1 }], frames: [3, 4, 8] };

test('the agreeing prefix ends before a transient mismatch', () => {
  const port = Buffer.from([1, 0, 1, 0, 2, 1]);
  const rom = Buffer.from([1, 0, 1, 2, 2, 1]);
  assert.deepEqual(comparePolls(port, rom, spec), {
    status: 'different', through: 0, tick: 1, frame: 4, changes: { keys: { port: '00', rom: '02' } },
  });
});

test('the matching cutoff excludes a missing or incomplete poll', () => {
  const port = Buffer.from([1, 0, 1, 0, 2, 1]);
  assert.deepEqual(comparePolls(port, port.subarray(0, 5), spec), { status: 'match', through: 1 });
  assert.deepEqual(comparePolls(port, port.subarray(0, 1), spec), { status: 'unavailable', through: -1 });
  assert.deepEqual(comparePolls(port, port, spec), { status: 'match', through: 2 });
});

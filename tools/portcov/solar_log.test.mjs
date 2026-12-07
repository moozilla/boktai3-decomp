import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { compareSchedule } from './solar_log.mjs';

// The ROM's log as parseLog returns it: cumulative handler counts per sync.
const rom = { syncs: [2, 4, 5], functions: [0, 10, 10], lux: [[3, 120]], nested: [[1, 0x08000000, 4, 0x03000000, 1, undefined]],
  end: { syncs: 3, handlers: 5, polls: 1, nested: 1 } };
const committed = { syncs: [2, 2, 1], lux: [[3, 120]], nested: [[1, 4, 0x03000000, 1, undefined]] };

test('the committed schedule equals the ROM\'s', () => {
  assert.equal(compareSchedule(committed, rom), null);
});

test('a changed handler delta or sensor change is rejected', () => {
  assert.match(compareSchedule({ ...committed, syncs: [2, 3, 1] }, rom), /differs at sync 1/);
  assert.match(compareSchedule({ ...committed, lux: [[3, 121]] }, rom), /sensor change 0 differs/);
});

test('both directions: extra committed syncs, sensor changes or nests are rejected', () => {
  assert.match(compareSchedule({ ...committed, syncs: [2, 2, 1, 0] }, rom), /4 syncs, the ROM ran 3/);
  assert.match(compareSchedule({ ...committed, lux: [[3, 120], [9, 0]] }, rom), /2 sensor changes, the ROM ran 1/);
  assert.match(compareSchedule({ ...committed, nested: [...committed.nested, [7, 1, 2, 1, undefined]] }, rom),
    /2 nested calls, the ROM ran 1/);
  // A prefix run (rebuild.py --through-tick) stops the ROM early; the rest is not compared.
  assert.equal(compareSchedule({ ...committed, syncs: [2, 2, 1, 0] }, rom, { prefix: true }), null);
});

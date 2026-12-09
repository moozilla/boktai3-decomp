// node --test tools/pilot/room.test.mjs  (needs build/assets/stages.json and the ROM's GCL)
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { root } from '../autopilot/lib/rom.mjs';
import { roomInfo, latchSwitches, trapCells } from './room.mjs';

// A fresh worktree has no extracted assets; skip rather than fail there.
const skip = !['baserom.gba', 'build/assets/stages.json'].every(f => fs.existsSync(path.join(root, f)));

test('3141: the weight switch latches its shutter on a tap', { skip }, () => {
  const r = roomInfo(3141, 48);
  assert.equal(r.next.value, 49);
  assert.equal(r.next.scene, 3148);
  assert.deepEqual(r.next.route, ['3141:CD23', '3148']);
  const gate = r.shutters.find(s => s.box === 'CD23' && s.active);
  assert.equal(gate.placed, 'closed');
  assert.ok(gate.actions.some(a => a.does.startsWith('lower')));
  assert.ok(gate.actions.some(a => a.does.startsWith('raise') && a.scheduled));
  const [sw] = latchSwitches(3141, 48);
  assert.deepEqual(sw.cell, [6, 6]);
  assert.equal(r.enemies[0].family, 'ghoul');
  assert.equal(r.enemies[0].kind, 11);
  assert.ok(r.story_values.some(v => v.sets === 48));
});

test('3043: two switches that must be pressed together', { skip }, () => {
  const r = roomInfo(3043, 42);
  assert.equal(r.switches.length, 2);
  assert.ok(r.switches.every(s => s.together && !s.latch));
});

test('3141 after story 49: the shutter is placed open', { skip }, () => {
  const r = roomInfo(3141, 49);
  assert.equal(r.shutters.find(s => s.active).placed, 'open');
});

test('3199: every switch press drops a falling object on its own square', { skip }, () => {
  const r = roomInfo(3199, 52);
  assert.equal(r.switches.length, 6);
  for (const s of r.switches) {
    assert.equal(s.falls.power, 30);
    assert.deepEqual(s.falls.cell, s.cell);
  }
  assert.deepEqual([...trapCells(3199, 52)].sort(), ['4,3', '4,5', '4,7', '7,2', '7,4', '7,6']);
});

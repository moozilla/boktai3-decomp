import assert from 'node:assert/strict';
import test from 'node:test';
import { cellInfo, changes, place, presets, project, resize, resultTime, score, stroke } from './bike-model.mjs';

const course = () => ({
  id: 2193, columns: [...Array(94).fill(0), 22, 1, 2, 3, 0, 1],
  events: [{ x: 80, y: 16, kind: 0 }, { x: 251, y: 12, kind: 3 }],
});

test('long strokes stretch the center of ice, preserve the ends, and repeat whole ramps', () => {
  const a = course();
  const ice = presets('A').find(s => s.name === 'Lower ice');
  const b = stroke(a, 28, 22, ice, 6);
  assert.deepEqual(b.columns.slice(22, 29), [19, 20, 20, 20, 20, 20, 21]);
  const c = stroke(b, 30, 40, presets('A')[1], 6);
  assert.deepEqual(c.columns.slice(30, 41), [6, 7, 8, 9, 10, 6, 7, 8, 9, 10, 0]);
  assert.throws(() => stroke(c, 92, 95, ice, 6), /finish/);
  assert.deepEqual(a, course());
  assert.equal(changes(a, c).pages, 17);
  assert.ok(presets('B').flatMap(s => s.pages).every(i => i < 22));
});

test('object edits keep pool order, respect slot limits and avoid rewriting the input', () => {
  const a = course();
  const b = place(a, 1, { x: 22, y: 16, kind: 4 });
  assert.equal(changes(a, b).objects, 1);
  assert.equal(changes(a, { ...a, events: a.events.slice().reverse() }).reordered, true);
  assert.deepEqual(b.events.map(o => o.kind), [0, 4]);
  assert.deepEqual(a, course());
  let full = a;
  for (let i = 0; i < 15; i++) full = place(full, null, { x: i, y: 16, kind: 2 });
  assert.throws(() => place(full, null, a.events[1]), /16 orbs/);
  assert.equal(place(full, null, a.events[0]).events.length, 18);
});

test('resize protects the exit, warns before loss and can move objects proportionally', () => {
  const a = course();
  assert.throws(() => resize(a, 60, 6, 'keep'), /beyond/);
  const trimmed = resize(a, 60, 6, 'trim'), scaled = resize(a, 60, 6, 'scale');
  assert.deepEqual(trimmed.events, [a.events[0]]);
  assert.deepEqual(scaled.events.map(e => e.x), [45, 144]);
  for (const b of [trimmed, scaled, resize(a, 200, 6, 'keep')])
    assert.deepEqual(b.columns.slice(-6), a.columns.slice(-6));
});

test('height follows cell and clamps the bottom row while preserving actual Z', () => {
  const a = course(), terrain = [Array(32).fill(0)];
  terrain[0][31] = 0x1018;
  const spot = cellInfo(a, terrain, 7, 20);
  assert.deepEqual(spot, { col: 1, page: 0, bits: 0x1018, height: 24, surface: 'Ramp', px: 56, py: 136, z: 64 });
});

test('only a test ride carries a save and entrance overrides', () => {
  const source = course(), scripts = [{ id: 6322, source: 'proc 6322 { @6269(); }' }];
  assert.deepEqual(project(source), { version: 1, courses: [source] });
  assert.deepEqual(project(source, scripts), { version: 1, courses: [source], scripts, save: '0071.sav' });
  assert.equal(project(source, []).scripts, undefined);
});


test('result panel at the Switches boundary and with a recovery flash', () => {
  assert.equal(resultTime(986), '16.439');
  assert.equal(resultTime(1048), '17.473');
  assert.equal(resultTime(60300), '999.999');
  assert.deepEqual(score(2800, 986, 0), { time: 55, bonus: 20, total: 75, rank: 'S' });
  assert.deepEqual(score(2800, 1048, 0), { time: 54, bonus: 20, total: 74, rank: 'A' });
  assert.equal(score(2800, 1000, 0).rank, 'S');
  assert.equal(score(2800, 1001, 0).rank, 'A');
  assert.equal(score(2800, 986, 1).total, 65);
  assert.equal(score(2800, 2801, 0).total, 45);
});

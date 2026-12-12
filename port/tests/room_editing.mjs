import test from 'node:test';
import assert from 'node:assert/strict';
import { createTake } from '../web/input-take.mjs';
import { describeEffect, findRooms } from '../../tools/studio/play/rooms.mjs';
import { point, patrolPoints, nearest, displaced, project } from '../../tools/studio/play/map.mjs';

test('controls compress equal holds and preserve changes in sunlight when branching', () => {
  const t = createTake(4);
  assert.equal(t.available(0), false);
  t.append(1, 45);
  const fork = t.snapshot();
  t.append(1, 45);
  t.append(1, 183);
  t.append(2, 183);
  const first = t.snapshot();
  assert.equal(t.available(4), true);
  assert.deepEqual(t.replay(4), [
    { frames: 2, buttons: 1, solar: 45 }, { frames: 1, buttons: 1, solar: 183 },
    { frames: 1, buttons: 2, solar: 183 },
  ]);
  t.append(0, 45);
  assert.throws(() => t.replay(5), /minute/);
  t.restore(fork);
  t.append(0, 46);
  assert.deepEqual(t.replay(2)[1], { frames: 1, buttons: 0, solar: 46 });
  assert.throws(() => t.replay(1), /complete/);
  t.invalidate('edited directly');
  t.append(0, 46);
  assert.throws(() => t.replay(2), /directly/);
  t.restore(first);
  assert.equal(t.replay(4)[0].frames, 2);
});

test('the selected waypoint, its terrain and the actual spawn are distinct', () => {
  const hp = { width: 2, height: 1, origin: [100, 12], cells: [[0], [1]],
    paths: [[{ x: 0, z: 0 }, { x: 256, z: 0 }], [{ x: 256, z: 0 }]] };
  const s = { args: { path: 0, point: 1 }, kind: 'enemy' };
  assert.deepEqual(point(hp, s), { x: 256, y: 256, z: 0, route: hp.paths[0] });
  const routes = patrolPoints(hp);
  assert.deepEqual(nearest(routes, 124, 12, 1), { x: 124, y: 12, path: 1, point: 0 });
  assert.deepEqual(nearest(routes, 119, 10, 0), { x: 124, y: 12, path: 0, point: 1 });
  s.observed = { effects: [{ position: { x: 201, y: 75, z: 100 } }] };
  assert.equal(point(hp, s).x, 201);
  s.observed = null;
  s.args.point = 255;
  assert.equal(point(hp, s), null);
});

test('a drag on the original plane inverts the isometric map', () => {
  const hp = { origin: [256, 80] };
  const item = { args: { x: 1280, z: 256 } };
  const a = project(hp, 1280, 256, 256);
  const b = project(hp, 512, 256, 2048);
  assert.deepEqual(displaced(item, b.x - a.x + 2, b.y - a.y - 1, 256), { x: 512, z: 2048 });
});

test('room search joins place names, conditional placements and the actual save bank', () => {
  const scenes = [{ id: 4006, objects: { enemy: ['Dog · 331E'], item: ['Solar Fruit'] } }];
  const info = { labels: { 4006: { place: 'White Forest' } }, checkpoints: [{ name: 'arrival', scene: 4006 }] };
  const [hit] = findRooms(scenes, info, { search: 'forest dog' });
  assert.deepEqual(hit.saves, ['arrival']);
  assert.deepEqual(hit.examples, ['Dog · 331E']);
  assert.equal(findRooms(scenes, info, { search: 'fruit', kind: 'enemy' }).length, 0);
  const cause = describeEffect({ kind: 'registry', name: 0x331e, blocked: 'recorded', record: { ticks: 2 } });
  assert.match(cause, /331E.*defeat.*2 ticks/);
});

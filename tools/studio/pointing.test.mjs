import assert from 'node:assert/strict';
import test from 'node:test';
import { describeMarks, pointerMark } from './play/pointing.mjs';

const base = { frame: 1705, scene: 6165, paused: true, revision: 2 };
const player = {
  name: 'Player_Update', ref: 'current', player: true,
  position: { x: 1280, y: 256, z: 1280, path: 'position' },
  origin: { chain: [6165, 6161, 914, 928, 904], sites: [1, 2, 3, 4],
    spawn: { scene: base.scene, x: 1280, z: 1280 } },
};
const view = { ...base, actors: [player] };
const arrow = pointerMark(player, [159, 121], [74, 93]);

test('a tiny wobble stays a point, and pointer capture cannot move outside the game', () => {
  assert.deepEqual(pointerMark(null, [2, 2], [0, 0]), { from: { x: 2, y: 2 } });
  assert.deepEqual(pointerMark(player, [0, 0], [3, 0]),
    { from: { x: 0, y: 0 }, ref: player.ref, to: { x: 3, y: 0 } });
  for (const pos of [[0, -1], [240, 0], [0, 160], [2.5, 3]]) {
    assert.equal(pointerMark(player, [239, 159], pos), null);
    assert.equal(pointerMark(player, pos, [0, 0]), null);
  }
});

test('the inspector and the agent use the same drag, including when grabbed away from the feet', async () => {
  const query = [];
  const spot = pointerMark(null, [1, 1], [2, 2]);
  const pin = pointerMark(player, [158, 110], [158, 110]);
  const result = await describeMarks(base, [spot, arrow, pin], async cmd => {
    query.push(cmd);
    if (cmd.action === 'view') return view;
    return { ...base, changes: [
      { path: 'position.x', from: 1280, to: 677 },
      { path: 'position.z', from: 1280, to: 1584 },
    ] };
  });
  assert.deepEqual(query, [{ action: 'view' }, { action: 'move', ref: player.ref,
    dx: -85, dy: -28, preview: true }]);
  const [floor, move, actor] = result.directions;
  assert.equal(floor.actor, undefined);
  assert.equal(move.number, 2);
  assert.deepEqual(move.atSameHeight, { ...player.position, x: 677, z: 1584 });
  assert.deepEqual(move.changes, [
    { ref: player.ref, path: 'position.x', expect: 1280, value: 677 },
    { ref: player.ref, path: 'position.z', expect: 1280, value: 1584 },
  ]);
  assert.deepEqual(move.entrancePreview, { ref: player.ref, x: 677, z: 1584, preview: true });
  assert.equal(actor.number, 3);
  assert.equal(actor.actor.name, player.name);
  assert.equal(actor.changes, undefined);
  assert.equal(actor.entrancePreview, undefined);
  assert.equal(player.position.x, 1280);
});

test('keep a blocked arrow visible, never propose an unverified move', async () => {
  const { directions: [entry] } = await describeMarks(base, [arrow], async cmd => {
    if (cmd.action === 'view') return view;
    throw new Error('No editable position');
  });
  assert.equal(entry.actor.ref, player.ref);
  assert.equal(entry.unavailable, 'No editable position');
  assert.equal(entry.changes, undefined);
  assert.equal(entry.entrancePreview, undefined);
});

test('discard the whole answer if playback, a restore, or an edit intervenes', async () => {
  for (const stale of [{ frame: 1706 }, { scene: 6160 }, { revision: 3 }, { paused: false }]) {
    await assert.rejects(describeMarks(base, [arrow], () => ({ ...view, ...stale })), /picture changed/);
    await assert.rejects(describeMarks(base, [arrow], cmd => cmd.action === 'view'
      ? view : { ...base, ...stale, changes: [] }), /picture changed/);
  }
  await assert.rejects(describeMarks(base, [arrow], () => ({ ...view,
    actors: [{ ...player, ref: 'reallocated' }] })), /actor has gone/);
});

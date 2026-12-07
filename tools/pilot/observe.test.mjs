import assert from 'node:assert/strict';
import { test } from 'node:test';
import { activeColliders } from './observe.mjs';

// A fake memory view: a list head whose `next` chain holds the given colliders.
function fakeList(flagsList) {
  const xyz = { x: 0, y: 0, z: 0 };
  let next = null;
  for (let i = flagsList.length - 1; i >= 0; i--) {
    next = { $addr: 0x100 + i, owner: 0, callback: 0, flags: flagsList[i], next,
      bounds: xyz, position: xyz, offset: xyz };
  }
  return { at: () => ({ next }), name: () => null };
}

test('flag 4 drops a list-B collider but not a list-A (attack) one', () => {
  const g = fakeList([0, 4, 5]);
  assert.deepEqual(activeColliders(g, 0).map(c => c.flags), [0]);
  assert.deepEqual(activeColliders(g, 0, { listA: true }).map(c => c.flags), [0, 4, 5]);
});

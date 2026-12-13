import test from 'node:test';
import assert from 'node:assert/strict';
import { liveActors } from '../web/live-actors.mjs';

function fakeActor() {
  let id = 23;
  const base = 0x02001000;
  const data = new DataView(new ArrayBuffer(128));
  data.setUint32(8, 80, true);  // heap header, 64 byte payload
  const types = {
    'struct Task': { k: 'struct', size: 24 },
    'struct Puppet': { k: 'struct', size: 84, fields: [
      { name: 'link', off: 0, type: 'u32' },
      { name: 'callback', off: 26, type: { k: 'ptr', to: 'void' } },
      { name: 'flags', off: 30, type: 'u16', bits: 2, bit: 3 },
      { name: 'position', off: 32, type: { k: 'struct', fields: [
        { name: 'x', off: 0, type: 's16' }, { name: 'y', off: 2, type: 's16' },
        { name: 'z', off: 4, type: 's16' },
      ] } },
      { name: 'state', off: 38, type: 'u16' },
      { name: 'items', off: 40, type: { k: 'array', of: 'u16', n: 3 } },
      { name: 'outside', off: 80, type: 'u32' },
    ] },
    u32: { k: 'int', size: 4 }, u16: { k: 'int', size: 2 }, s16: { k: 'int', size: 2, signed: true },
  };
  function accessor(width) {
    return (addr, value) => value === undefined
      ? data['getUint' + width](addr - base + 16, true)
      : data['setUint' + width](addr - base + 16, value, true);
  }
  const g = {
    types: { params: { Puppet_Update: 'struct Puppet' }, functions: { Puppet_Update: 0x08000000 } },
    $: { gPlayers: [{ $addr: base }] }, u16: accessor(16), u32: accessor(32),
    resolve: t => types[t] || t, typeName: t => t, sizeof: t => types[t].size,
    lib: { tasks: () => [{ task: String(base), id, update: 'Puppet_Update' }],
      project: (x, y, z) => ({ x, y: z - y }), unproject: (x, z, y) => ({ x, y, z }) },
  };
  const actors = liveActors(g, { owned: () => [] });
  return { actors, ref: actors.list()[0].ref, recycle: () => id++, g, base };
}

test('typed field access excludes pointers, bitfields, task links and bytes outside the allocation', () => {
  const { actors, ref, g, base } = fakeActor();
  const paths = actors.inspect(ref).fields.map(f => f.path);
  assert.deepEqual(paths, ['position.x', 'position.y', 'position.z', 'state', 'items[0]', 'items[1]', 'items[2]']);
  for (const path of ['callback', 'flags', 'link', 'outside', 'items[-1]', '__proto__', 'position.x.value'])
    assert.throws(() => actors.prepare([{ ref, path, value: 1 }]), /No editable/);
  g.u32(base - 8, 0x80000050);
  assert.equal(actors.inspect(ref).fields.length, 0);
});

test('batch edits validate ranges, overlapping fields and expected values before writing', () => {
  const { actors, ref } = fakeActor();
  const edit = { ref, path: 'position.x', value: -83 };
  assert.throws(() => actors.prepare([edit, { ref, path: 'state', value: 65536 }]), /integer/);
  assert.throws(() => actors.prepare([edit, edit]), /overlap/);
  assert.throws(() => actors.prepare([edit, { ref, path: 'state', value: 1, expect: 4 }]), /changed/);
  assert.equal(actors.list()[0].position.x, 0);
  const plan = actors.prepare([edit, { ref, path: 'items[1]', value: 17 }]);
  assert.equal(plan.changes[0].from, 0);
  assert.equal(actors.list()[0].position.x, 0);
  plan.apply();
  assert.equal(actors.list()[0].position.x, -83);
  assert.equal(actors.inspect(ref).fields.find(f => f.path === 'items[1]').value, 17);
});

test('an actor cannot be edited through a recycled address, a different save or an abandoned future', () => {
  const { actors, ref, recycle } = fakeActor();
  const move = { ref, dx: 7, dy: -2 };
  actors.move(move).apply();
  assert.deepEqual(actors.list()[0].position, { path: 'position', x: 7, y: 0, z: -2 });
  assert.throws(() => fakeActor().actors.move(move), /gone/);
  actors.invalidate();
  assert.throws(() => actors.move(move), /gone/);
  move.ref = actors.list()[0].ref;
  recycle();
  assert.throws(() => actors.move(move), /gone/);
});

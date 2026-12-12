import test from 'node:test';
import assert from 'node:assert/strict';
import { existsSync } from 'node:fs';
import { setFlagsFromString } from 'node:v8';
import { fileURLToPath } from 'node:url';
import { callPath, children, followField, transitions, watchCall } from '../web/call-watch.mjs';
import { liveActors } from '../web/live-actors.mjs';

const game = { types: { functions: { Main: 0x08000001, Helper: 0x08000020 } },
  name: a => a === 0x08000000 ? 'Main' : 'Helper' };
const event = (tag, ...data) => [tag, 0, ...data, ...Array(4 - data.length).fill(0)];

test('select a direct child by occurrence and preserve signed changes', () => {
  const [root, child] = callPath(game, ['Main', { name: 'Helper', nth: 2 }]);
  const ring = new Uint32Array([
    ...event(root.address), ...event(child.address), ...event(child.address | 1, 8),
    ...event(0xfffffffe), ...event(child.address, 7), ...event(0xfffffffc, 22, 65535, 4, 2),
    ...event(child.address | 1, 9), ...event(root.address | 1),
  ]);
  assert.deepEqual(transitions(game, ring, true), [{ before: -1, after: 4, path: [root, child] }]);
  const direct = children(game, ring.subarray(6));
  assert.equal(direct.count, 2);
  assert.deepEqual(direct.calls.map(c => [c.nth, c.args[0], c.result]), [[1, 0, 8], [2, 7, 9]]);
  for (const bad of [[], ['toString'], ['0x08000000'], [{ name: 'Main', nth: 0 }], Array(13).fill('Main')])
    assert.throws(() => callPath(game, bad), /Choose/);
});

test('a reused actor slot cannot be mistaken for a hit and probes leave the hook idle', () => {
  const hs = new Uint32Array(18);
  const ex = { memory: hs, port_hook_state: () => 0, port_hook_sample: () => 1 };
  const field = { address: 0x02000040, size: 2, value: 9, current: () => 12, valid: () => false };
  const handle = followField(game, ex, field);
  assert.throws(() => followField(game, ex, field), /already/);
  handle.tick();
  const result = handle.finish();
  assert.equal(result.hit, false);
  assert.match(result.reason, /identity/);
  assert.ok(hs.every(n => n === 0));
});

const local = file => fileURLToPath(new URL('../../' + file, import.meta.url));
const save = local('build/saves/0070.sav');
const ready = [save, local('build/port/game/game.wasm'), local('build/port/agent/types.json')].every(existsSync);

test('replay the precise call that charged the player for a hit', { skip: !ready && 'build the port and install save 0070' }, async () => {
  setFlagsFromString('--wasm-enforce-bounds-checks');
  const { openSession } = await import('../agent/session.mjs');
  const s = await openSession({ save });
  s.run(function* (g) {
    yield* g.lib.continueSave();
    const actors = liveActors(g, { owned: () => [] });
    const ref = actors.list().find(a => a.player).ref;
    const snap = s.snapshot();
    const start = g.frameNo;
    const steps = [['up', 15], ['b', 3], [0, 15], ['b', 3], [0, 15], ['a', 3], [0, 24]];
    function* chase(path, frame) {
      let probe;
      for (const [keys, n] of steps) for (let i = 0; i < n; ++i) {
        if (g.frameNo === frame) probe = typeof path === 'string'
          ? followField(g, s.exports, actors.target(ref, path))
          : watchCall(g, s.exports, path, () => ({ location: g.lib.where().scene }));
        yield g.press(keys);
        probe?.tick?.();
        if (probe?.done) return probe.finish();
      }
      return probe.finish();
    }
    for (const [field, at, fn, before, after] of [
      ['particleEmissionCount', 43, 'PlayerContact_ApplyResponse', 0, 76],
      ['currentStatA', 44, 'PlayerContact_ApplyTerrainDamage', 460, 384],
    ]) {
      s.restore(snap);
      const hit = yield* chase(field, start);
      assert.deepEqual([hit.hit, hit.dropped, hit.frame, hit.before, hit.after], [true, 0, start + at, before, after]);
      const path = hit.transitions.at(-1).path;
      assert.equal(path.at(-1).name, fn);
      s.restore(snap);
      const again = yield* chase(path, hit.frame);
      assert.equal(again.hit, true);
      assert.equal(again.context.location, 6165);
      const f = again.changes.fields.find(f => f.path === 'arg0.' + field);
      assert.deepEqual([f.before, f.after], [before, after]);
      assert.equal(again.changes.fields.filter(q => q.address === f.address).length, 1);
      if (field === 'currentStatA') assert.ok(again.children.calls.some(c => c.name === 'DamageNumberDisplay_Show'));
    }
    s.restore(snap);
    const missing = yield* chase(['Vanargand_Update', 'Player_Update'], start);
    assert.equal(missing.hit, false);
    assert.match(missing.reason, /without taking/);
  });
});

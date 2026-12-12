import test from 'node:test';
import assert from 'node:assert/strict';
import { existsSync } from 'node:fs';
import { liveMods } from '../web/live-mods.mjs';
import { drawEffects, validateEffects } from '../web/mod-layer.mjs';
import { keyMask } from '../agent/gameapi.mjs';
import { examples } from '../../tools/studio/play/examples.mjs';

const runtime = new URL('../../build/studio/play/js/entry.mjs', import.meta.url);
const run = existsSync(runtime) ? await (await import(runtime)).loadRuntime() : null;
const optional = { skip: !run && 'Run tools/studio/play/runtime/build.py first' };

function exampleVM(run) {
  const p = { ref: 'player', name: 'Player_Update', player: true, id: 11,
    position: { path: 'position', x: 400, z: 247, y: 8 }, anchor: { x: 120, y: 80 }, box: [100, 60, 40, 20] };
  const g = { keyMask, lib: { where: () => ({ scene: 80, frame: 42, life: 256 }) } };
  const actors = {
    list: () => [p],
    field: (actor, key) => key === 'position.x' ? { value: actor.position.x } : undefined,
    prepare(changes) {
      for (const c of changes) assert.ok(c.ref === 'player' && /^position\.[xyz]$/.test(c.path), 'Invalid field');
      return { changes, apply() { for (const c of changes) p.position[c.path.at(-1)] = c.value; } };
    },
  };
  return { p, mods: liveMods({ g, actors, run }) };
}

test('normal inputs remain available without the optional engine', () => {
  const { mods } = exampleVM(null);
  assert.equal(mods.ready, false);
  assert.equal(mods.update(12), 12);
  assert.throws(() => mods.plan(examples[1]), /runtime/);
});

test('only well-formed and bounded drawing requests reach the surface', () => {
  const surface = new Uint32Array(240 * 160);
  surface.fill(0xff000000);
  const sprite = { kind: 'sprite', x: -1, y: 2, rows: ['01.', '10.'], palette: ['#ff0000', '#0000ff'] };
  drawEffects(surface, validateEffects([sprite], []));
  assert.equal(surface[480], 0xffff0000);
  assert.equal(surface[720], 0xff0000ff);
  assert.equal(surface[479], 0xff000000);
  assert.throws(() => validateEffects([{ ...sprite, rows: ['2'] }], []), /Missing/);
  assert.throws(() => validateEffects([{ ...sprite, x: Infinity }], []), /coordinate/);
  assert.throws(() => validateEffects(Array(33).fill(sprite), []), /32/);
});

test('the live mod runs in the guest and cannot keep hidden context across frames', optional, () => {
  const { mods } = exampleVM(run);
  const script = { source: `
    state.counter = (state.counter || 0) + 1
    state.first = typeof globalThis.foo === "undefined"
    globalThis.foo = "old"
    state.names = [typeof Date, typeof fetch, typeof self, typeof document, typeof process, typeof Worker]
    state.x = game.player.fields["position.x"]
    state.random = Math.random()
    api.press("B")
  `, watch: { player: ['position.x'] } };
  const plan = mods.plan(script);
  assert.equal(mods.info(), null);
  plan.install();
  assert.equal(mods.update(1), 3);
  const point = mods.snapshot();
  mods.update(0);
  const state = mods.info(true).state;
  assert.deepEqual(state.names, Array(6).fill('undefined'));
  assert.equal(state.counter, 2);
  assert.equal(state.first, true);
  assert.equal(state.x, 400);
  mods.restore(point);
  mods.update(0);
  assert.deepEqual(mods.info(true).state, state);
});

test('the editable double exchanges positions once per press and keeps its place during a revision', optional, () => {
  const { p, mods } = exampleVM(run);
  const spec = examples[0];
  mods.plan(spec).install();
  const before = mods.snapshot();
  assert.equal(mods.update(4), 0);
  p.position.x = 512;
  mods.update(4);
  assert.equal(p.position.x, 512);
  mods.update(0);
  mods.plan({ ...spec, options: { color: '#ff00ff' }, keepState: true }).install();
  mods.update(4);
  assert.equal(p.position.x, 400);
  assert.equal(mods.info(true).state.double.x, 512);
  mods.plan({ remove: true }).install();
  assert.equal(mods.info(), null);
  mods.restore(before);
  assert.equal(mods.info().age, 0);
  assert.equal(mods.info(true).options.color, spec.options.color);
  for (const sample of examples) {
    mods.plan(sample).install();
    for (let n = 0; n < 18; n++) mods.update(4);
    assert.ok(mods.snapshot().effects.length);
    assert.equal(mods.info().error, undefined);
  }
});

test('failures neither partially apply writes nor prevent running a replacement', optional, () => {
  const { p, mods } = exampleVM(run);
  assert.throws(() => mods.plan({ source: 'while (true) {}' }), /took too long/);
  assert.throws(() => mods.plan({ source: 'state.long = "a".repeat(17000)' }), /16 KiB/);
  assert.throws(() => mods.plan({ source: 'api.set(game.player, "task.update", 1)' }), /Invalid field/);
  mods.plan({ source: `
    if (game.age === 1) {
      api.set(game.player, "position.x", 1)
      api.set(game.player, "task.update", 1)
    }
  ` }).install();
  mods.update(0);
  mods.update(0);
  assert.equal(p.position.x, 400);
  assert.match(mods.info().error, /Invalid field/);
  assert.equal(mods.update(25), 25);
  mods.plan({ source: 'api.note("ok")' }).install();
  mods.update(0);
  assert.equal(mods.info().status, 'ok');
});

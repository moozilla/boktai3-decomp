import test from 'node:test';
import assert from 'node:assert/strict';
import { recording } from '../web/project-input.mjs';
import { keyMask } from '../agent/gameapi.mjs';

const spec = { steps: [{ frames: 2 }, { keys: 'a', frames: 1 }, { keys: 'l+r', frames: 2 }] };
function fakeLog() {
  const rows = [];
  return { rows, pressed: i => rows[i], get length() { return rows.length; } };
}

test('video frames without input reads do not consume recorded buttons', () => {
  const demo = recording(spec, keyMask);
  const log = fakeLog();
  log.rows.push(15, 6, 1);
  demo.arrive(log);
  let take = demo.start(log, 3);
  assert.equal(take.input(), 0);
  assert.equal(take.check(), false);
  assert.equal(take.remaining, 3);
  log.rows.push(0, 0);
  assert.equal(take.input(), 1);
  log.rows.push(1);
  assert.equal(take.check(), true);
  assert.equal(take.result().different, 0);
  take = demo.start(log);
  assert.equal(take.input(), 768);
  log.rows.push(768, 768);
  assert.ok(take.check());
  assert.equal(take.result().position, 5);
  assert.throws(() => demo.start(log), /later/);
  log.rows.length = 5;  // rewind to just before the first tap
  assert.equal(demo.start(log).input(), 1);
});

test('a recording from power-on keeps its cursor at arrival and reports missed taps', () => {
  const demo = recording({ ...spec, stepsFrom: 'power-on', ready: 2 }, keyMask);
  const log = fakeLog();
  let take = demo.start(log, demo.ready);
  log.rows.push(0, 0);
  assert.ok(take.check());
  demo.arrive(log);
  take = demo.start(log);
  assert.equal(take.input(), 1);
  log.rows.push(1, 1, 768);
  assert.ok(take.check());
  assert.deepEqual(take.result(), { begin: 2, until: 5, position: 5, different: 1, first: 3, length: 5 });
});

test('reject impossible durations and keys', () => {
  assert.equal(recording({}, keyMask), null);
  for (const step of [{ frames: 12, keys: 'Q' }, { frames: -1 }, { frames: 10801 }, { frames: 1.1 }])
    assert.throws(() => recording({ steps: [step] }, keyMask));
});
test('solar transitions use the same poll boundary as buttons and resume after a seek', () => {
  const demo = recording({ stepsFrom: 'power-on', steps: [
    { frames: 1 }, { frames: 2, solar: 232 }, { frames: 1 }, { frames: 2, keys: 'a', solar: 0 }
  ] }, keyMask);
  const log = fakeLog();
  log.solar = i => [99, 232, 232, 232, 232, 0][i];
  const play = demo.start(log);
  assert.equal(play.solar(), undefined);
  log.rows.push(0);
  assert.equal(play.solar(), 232);
  log.rows.push(0, 0);
  assert.equal(demo.start(log).solar(), 232);
  log.rows.push(0);
  assert.equal(play.solar(), 0);
  assert.equal(play.input(), 1);
  log.rows.push(1, 1);
  assert.ok(play.check());
  assert.equal(play.result().first, 4);
  assert.equal(play.result().different, 1);
  for (const solar of [-1, 0.5, 256, '232', null])
    assert.throws(() => recording({ steps: [{ frames: 1, solar }] }, keyMask), /solar/);
});

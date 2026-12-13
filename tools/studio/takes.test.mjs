import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readTake, recordedProject, retryPlan } from './play/takes.mjs';
import { boundaries } from './play/trials.mjs';
import { recording } from '../../port/web/project-input.mjs';

function rows(sequence) {
  const bytes = new Uint8Array(sequence.length * 40 + 3).subarray(3);
  const data = new DataView(bytes.buffer, bytes.byteOffset);
  sequence.forEach(([keys, solar = 232, life = 460, scene = 6165], i) => {
    data.setUint16(i * 40, keys, true);
    data.setUint8(i * 40 + 2, solar);
    data.setUint32(i * 40 + 4, scene, true);
    data.setUint16(i * 40 + 8, 999, true); // saved life differs from the live player
    data.setUint16(i * 40 + 16, life, true);
  });
  return bytes;
}

test('a player who leaves the scene has not lost life', () => {
  // Entering the Coffin Bike race removes the player. poll-log.mjs then writes
  // zeros for position and life. A defeat keeps a position.
  const bytes = rows([[0], [0], [0, 232, 0], [0, 232, 0], [0, 232, 55]]);
  const data = new DataView(bytes.buffer, bytes.byteOffset);
  for (const i of [0, 1, 2, 4]) data.setInt16(i * 40 + 10, 640, true);
  const sample = readTake(bytes);
  // Read 3 is a defeat in place, read 4 has no player, read 5 is a new one.
  assert.deepEqual(sample.events, [{ at: 1, scene: 6165 }, { at: 3, scene: 6165, before: 460, after: 0 }]);
  assert.equal(sample.last.life, 55);
  const gone = readTake(rows([[0], [0, 232, 0]]));
  assert.deepEqual(gone.events, [{ at: 1, scene: 6165 }]);
  assert.equal(gone.last.life, null);
});

test('read the controller, sunlight and live player on the input clock', () => {
  const sequence = [[0], [0], [0x310], [0x310, 0], [0x310, 0], [0, 0, 384], [0, 0, 100, 6160]];
  const sample = readTake(rows(sequence));
  assert.deepEqual(sample.steps, [{ frames: 2, solar: 232 }, { frames: 1, keys: 'right+r+l' },
    { frames: 2, keys: 'right+r+l', solar: 0 }, { frames: 2 }]);
  assert.deepEqual(sample.events, [{ at: 1, scene: 6165 }, { at: 6, scene: 6165, before: 460, after: 384 },
    { at: 7, scene: 6160 }]);
  const project = recordedProject(sample, 'example.sav', { title: 'Old', texts: [{ id: 6 }],
    chapters: [{ name: 'Future', at: 2200 }], steps: [{ frames: 3000 }], stepsFrom: 'ready' }, []);
  assert.equal(project.chapters, undefined);
  assert.deepEqual(project.texts, [{ id: 6 }]);
  assert.equal(project.stepsFrom, 'power-on');
  const movie = recording(project, keys => keys === 'right+r+l' ? 0x310 : 0);
  const log = { length: 0, pressed: i => sequence[i][0], solar: i => sequence[i][1] ?? 232 };
  const play = movie.start(log);
  assert.equal(movie.length, 7);
  while (!play.done) {
    assert.equal(play.input(), log.pressed(log.length));
    assert.equal(play.solar(), log.solar(log.length));
    log.length++;
    play.check();
  }
  assert.equal(play.result().different, 0);
});

test('shift just the release and keep the original attempt intact', () => {
  const wait = n => Array(n).fill([0]);
  const sample = readTake(rows([...wait(1711), ...Array(20).fill([16]), ...wait(48)]));
  const edits = [{ id: 6161, source: 'example' }];
  const original = recordedProject(sample, 'example.sav', null, edits);
  const retry = retryPlan(original, { at: 1731, offset: 1 });
  assert.equal(retry.stop, 1780);
  assert.equal(retry.project.steps[1].frames, 21);
  assert.deepEqual(retry.project.scripts, edits);
  assert.equal(original.steps[1].frames, 20);
  assert.deepEqual(boundaries(retry.project).map(r => r.at), [1711, 1732]);
  assert.equal(retryPlan(original, { until: 1711 }).stop, 1711);
  assert.equal(retryPlan(original, { until: 3 }).project.ready, 3);
  assert.equal(original.ready, 1599);
  assert.throws(() => retryPlan(original, { at: 1731 }), /together/);
  assert.throws(() => retryPlan(original, { at: 1732, offset: 1 }), /boundary/);
  assert.throws(() => retryPlan(original, { at: 1731, offset: -20 }), /at least one/);
  assert.throws(() => retryPlan(original, { at: 1731, offset: 10000 }), /minutes/);
  assert.throws(() => retryPlan(original, { until: 1780 }), /inside/);
});

test('malformed or unplayable recordings do not produce projects', () => {
  assert.throws(() => readTake(new Uint8Array(81)), /inputs/);
  assert.throws(() => readTake(rows([[0], [1024]])), /buttons/);
  assert.throws(() => readTake(rows(Array.from({ length: 4097 }, (_, i) => [i & 1]))), /changes/);
  assert.throws(() => recordedProject(readTake(rows([[0], [0]])), null), /checkpoint/);
});

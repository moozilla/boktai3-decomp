import test from 'node:test';
import assert from 'node:assert/strict';
import { pollAt, frameAt, movieLink, requestedPoll, moviePoint } from '../../tools/studio/play/movie.mjs';

const marker = { key: 'gallery', stamp: 'take1', frames: 9, hz: [262144, 4389],
  runs: [[0, 4], [2, 5], [3, 5], [6, 7]], total: 8, ready: 5 };

test('lag maps multiple pictures to the same input', () => {
  const positions = Array.from({ length: 9 }, (_, i) => pollAt(marker, i));
  assert.deepEqual(positions, [4, 5, 5, 5, 6, 7, 7, 8, 9]);
  assert.deepEqual([4, 5, 6, 7, 8, 9].map(p => frameAt(marker, p)), [0, 1, 4, 5, 7, 8]);
  assert.deepEqual(moviePoint(marker, 0.101), { seconds: 0.101, picture: 6, at: 7 });
  for (const time of [0, -1, 42, Infinity, NaN, '0.1', 0.14]) assert.throws(() => moviePoint(marker, time));
});

test('video links discard the startup and tail frames, location params and hash', () => {
  const base = 'http://localhost:8642/play?function=Test&watch=1#wrong';
  assert.equal(movieLink(base, marker, 0), null);
  assert.equal(movieLink(base, marker, 5), 'http://localhost:8642/play?local=gallery&at=7&take=take1');
  assert.equal(movieLink(base, marker, 8), null);
});

test('deep links cannot seek beyond a project, before its arrival or into an old recording', () => {
  const tape = { ready: 5, steps: [{ frames: 5 }, { frames: 3 }] };
  assert.equal(requestedPoll({ at: 5 }, tape), 5);
  assert.equal(requestedPoll({ at: 8, take: 'id' }, tape, 'id'), 8);
  assert.equal(requestedPoll({}, tape), null);
  assert.throws(() => requestedPoll({ at: 5, take: 'id' }, tape));
  assert.throws(() => requestedPoll({ at: 7, take: 'old' }, tape, 'new'));
  for (const at of [0, -1, 4, 5.1, '6', 9, null]) assert.throws(() => requestedPoll({ at }, tape));
});

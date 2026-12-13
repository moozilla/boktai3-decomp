import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { createRewind, createMovieFrames, frameRanges } from '../web/rewind.mjs';
import { openSession } from '../agent/session.mjs';

function fakeGame() {
  return {
    __stack_pointer: { value: 4194304 - 144 },
    __heap_base: { value: 4194304 + 7168 },
    memory: { buffer: new ArrayBuffer(0x07000400) },
  };
}

test('all captured banks restore, unrelated data and popped stack stay untouched', () => {
  const ex = fakeGame();
  const buffer = new Uint8Array(ex.memory.buffer);
  const ring = createRewind(ex);
  const ranges = frameRanges(ex);
  for (const [base, size] of ranges) buffer.fill(12, base, base + size);
  const saved = ring.mark({ frame: 21, scene: 3 }, 'At the gate');
  for (const [base, size] of ranges) buffer.fill(55, base, base + size);
  buffer[0] = 42;
  ring.restore(saved.id);
  for (const [base, size] of ranges) assert(buffer.subarray(base, base + size).every(x => x === 12));
  assert.equal(buffer[0], 42);
  ex.__stack_pointer.value -= 16;
  buffer[ranges[0][0]] = 99;
  assert.throws(() => ring.restore(saved.id), /stack depth/);
  assert.equal(buffer[ranges[0][0]], 99);
});

test('rewind shares pages, evicts old frames and forks without losing named alternatives', () => {
  const ex = fakeGame();
  const buffer = new Uint8Array(ex.memory.buffer);
  const ring = createRewind(ex, { limit: 3, marks: 1 });
  const first = ring.mark({ frame: 1 }, 'Arrival');
  const full = ring.list().bytes;
  ring.remember({ frame: 2 });
  assert.equal(ring.list().bytes, full);
  for (let i = 3; i <= 10; i++) {
    buffer[0x02000420] = i;
    ring.remember({ frame: i });
  }
  assert.equal(ring.list().bytes, full + 3 * 4096);
  const { past } = ring.list();
  assert.deepEqual(past.map(r => r.frame), [8, 9, 10]);
  assert.throws(() => ring.restore(2), /expired/);
  assert.throws(() => ring.mark({ frame: 20 }, 'New'), /make room/);
  ring.restore(past[0].id);
  assert.equal(buffer[0x02000420], 8);
  assert.deepEqual(ring.list().past.map(r => r.frame), [8]);
  ring.restore(first.id);
  assert.equal(buffer[0x02000420], 0);
  assert.equal(ring.list().past.length, 0);
  ring.forget(first.id);
  assert.equal(ring.list().bytes, 0);
});

test('automatic undo slots rotate without evicting manual bookmarks', () => {
  const ring = createRewind(fakeGame(), { marks: 1, undos: 2 });
  const manual = ring.mark({ frame: 0 }, 'Home');
  for (let frame = 1; frame <= 15; frame++) ring.mark({ frame }, 'Before edit', true);
  assert.deepEqual(ring.list().marks.map(m => m.frame), [0, 14, 15]);
  assert.equal(ring.restore(manual.id).frame, 0);
});

test('a failed bookmark consumes no memory or slot', () => {
  const ring = createRewind(fakeGame(), { bytes: 100 });
  assert.throws(() => ring.mark({ frame: 99 }, 'Too large'), /memory full/);
  assert.equal(ring.list().bytes, 0);
  assert.deepEqual(ring.list().marks, []);
});

const built = ['baserom.gba', 'build/port/game/game.wasm', 'build/port/agent/types.json',
  'build/saves/0042.sav'].every(p => fs.existsSync(new URL('../../' + p, import.meta.url)));
test('real save replay after rewind reproduces every pixel and player position', { skip: !built }, async () => {
  const s = await openSession({ save: new URL('../../build/saves/0042.sav', import.meta.url), render: true });
  s.run(function* (g) {
    yield* g.lib.continueSave();
    const ring = createRewind(s.exports);
    const start = g.lib.where();
    assert.ok(start.scene && start.x);
    const mark = ring.mark(start, 'Spawn');
    const before = s.pixels();
    function* move() {
      yield g.press('right', 33);
      yield g.press('down', 19);
      yield 3;
      return { where: g.lib.where(), pixels: s.pixels() };
    }
    const later = yield* move();
    assert.notEqual(later.where.x, start.x);
    assert(!later.pixels.every((v, i) => v === before[i]));
    g.syncFrame(ring.restore(mark.id).frame);
    g.refresh();
    assert.deepEqual(g.lib.where(), start);
    assert.deepEqual(s.pixels(), before);
    const again = yield* move();
    assert.deepEqual(again, later);
  });
});
test('undo keeps only the calling frame, and the next edit can use it again', () => {
  const ex = fakeGame(), ring = createRewind(ex, { limit: 2, undos: 1 });
  const mem = new Uint8Array(ex.memory.buffer);
  const target = 0x03000400;
  mem[target] = 8;
  ring.remember({ frame: 7 });
  ring.remember({ frame: 20 });
  const anchor = ring.list().past[1].id;
  mem[target] = 12;
  const first = ring.mark({ frame: 96 }, 'Before cue', true, anchor);
  const bytes = ring.list().bytes;
  ring.restore(anchor);
  assert.equal(mem[target], 8);
  ring.remember({ frame: 30 });
  ring.remember({ frame: 40 });
  assert.equal(ring.list().past[0].frame, 30);
  assert.equal(ring.restore(first.id).frame, 96);
  assert.equal(mem[target], 12);
  assert.deepEqual(ring.list().past.map(r => r.frame), [20]);
  const second = ring.mark({ frame: 96 }, 'Again', true, anchor);
  assert.equal(ring.list().marks.length, 1);
  assert.equal(ring.list().bytes, bytes);
  assert.equal(ring.restore(anchor).frame, 20);
  ring.forget(second.id);
  assert.equal(mem[target], 8);
  assert(ring.list().bytes < bytes);
  assert.throws(() => ring.mark({}, 'Expired', true, 441), /rewind history/);
});
test('film checkpoints cannot evict the player or select a future input', () => {
  const ex = fakeGame();
  const mem = new Uint8Array(ex.memory.buffer);
  const p = 0x02001234;
  const history = createRewind(ex);
  mem[p] = 4;
  const user = history.mark({ frame: 18 }, 'Keep');
  mem[p] = 5;
  const film = createMovieFrames(ex, 250, { frame: 271 });
  mem[p] = 6;
  film.sample(489, () => assert.fail('too early'));
  film.sample(490, () => ({ frame: 512 }));
  mem[p] = 9;
  film.sample(753, () => ({ frame: 780 }));
  assert.equal(film.count, 3);
  assert.throws(() => film.nearest(249));
  assert.equal(film.nearest(489), film.start);
  assert.equal(film.restore(film.nearest(752).id).frame, 512);
  assert.equal(mem[p], 6);
  assert.equal(film.restore(film.start.id).frame, 271);
  assert.equal(mem[p], 5);
  history.restore(user.id);
  assert.equal(mem[p], 4);
  assert.equal(history.list().marks.length, 1);
});

test('a film at capacity falls back to playing from an earlier checkpoint', () => {
  const ex = fakeGame();
  const bytes = frameRanges(ex).reduce((sum, [, size]) => sum + size, 0);
  const film = createMovieFrames(ex, 0, { frame: 1 }, { bytes });
  new Uint8Array(ex.memory.buffer)[0x02001111] = 1;
  film.sample(240, () => ({ frame: 260 }));
  film.sample(480, () => assert.fail('the first page already exceeded the cap'));
  assert.equal(film.count, 1);
  assert.equal(film.bytes, bytes);
  assert.equal(film.nearest(500), film.start);
});

import assert from 'node:assert/strict';
import fs from 'node:fs';
import test from 'node:test';

// A long cell: the player creeps 1 unit a frame toward a cell 2 cells away, so the
// walk would take ~500 frames; stopIf turns true at frame 20 and must end it there.
function world() {
  const player = { position: { x: 128, y: 0, z: 128 } };
  const g = {
    frameNo: 0,
    press(key, n) {
      for (let i = 0; i < n; i++) { this.frameNo++; if (key) player.position.x += 1; }
      return null;
    },
    until(stop, frames) { for (let i = 0; i < frames && !stop(); i++) this.frameNo++; return null; },
  };
  const exports = {};
  const source = fs.readFileSync(new URL('lib/world.js', import.meta.url), 'utf8');
  new Function('g', '$', 'exports', source)(g, { gPlayers: [player] }, exports);
  exports.grid = () => ({ at: () => ({ open: true, level: 0, flags: 0, kind: 0 }) });
  exports.where = () => ({ scene: 1, life: 10 });
  return { g, exports };
}

const run = (gen) => { let r; do r = gen.next(); while (!r.done); return r.value; };

test('safeStep honors stopIf every frame on a long cell', () => {
  const { g, exports } = world();
  const r = run(exports.safeStep(2, 0, { frames: 2000, patience: 2000, stopIf: () => g.frameNo >= 20 }));
  assert.equal(r.reached, false);
  assert.equal(r.reason, 'stopped');
  assert.ok(g.frameNo <= 21, `walked ${g.frameNo} frames past a stop at 20`);
});

test('without stopIf the long cell is walked to its end', () => {
  const { g, exports } = world();
  const r = run(exports.safeStep(2, 0, { frames: 2000, patience: 2000 }));
  assert.equal(r.reached, true);
  assert.ok(g.frameNo > 400);
});

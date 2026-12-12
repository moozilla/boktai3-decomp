// One isolated Continue. A room that never reaches VBlank must not
// prevent the remaining trials from running in separate processes.
import fs from 'node:fs';
import path from 'node:path';
import { setFlagsFromString } from 'node:v8';
import { openSession, png } from '../../../port/agent/session.mjs';
import { record } from './trial-check.mjs';

setFlagsFromString('--wasm-enforce-bounds-checks');
const [, , save, image, target, mode] = process.argv;
let tape;
const session = await openSession({ save, onBoot(g, s) {
  if (mode === 'rom') tape = record(g, s);
} });

// port/game/hooks.c stores the IWRAM routines at their ROM load addresses.
// Keep one first entry per address in each phase, not one per alias.
const addresses = new Set(Object.values(session.types.functions).map(a =>
  (a >= 0x03000000 && a < 0x0300110c ? a - 0x03000000 + 0x08000350 : a) & ~1));
function collect() {
  const ticks = session.coverageTicks(), calls = [];
  for (const address of addresses) {
    const tick = ticks[(address - 0x08000000) >>> 1];
    if (tick) calls.push([address, tick - 1]);
  }
  session.setCoverage(false);
  return calls;
}
function* play(g, keys, frames) {
  for (let i = 0; i < frames; i++) {
    session.setCoverageTick(g.frameNo);
    yield g.press(keys);
  }
}
function* tryMovement(g, start) {
  if ((target !== 'save' && start.scene !== Number(target)) || start.x == null) return {};
  // Compare with the same 15 frames without input to exclude currents
  // and walk-in animations. Keep neither branch in the actual replay.
  session.setRender(false);
  const snap = session.snapshot(), length = tape?.length;
  yield 15;
  const idle = g.lib.where();
  let input;
  if (idle.scene === start.scene && idle.x != null) {
    for (const direction of ['up', 'left', 'right', 'down']) {
      session.restore(snap);
      yield g.press(direction, 15);
      const moved = g.lib.where();
      if (moved.scene === idle.scene && moved.x != null &&
          (idle.x !== moved.x || idle.z !== moved.z)) {
        input = { direction, moved };
        break;
      }
    }
  }
  session.restore(snap);
  tape?.truncate(length);
  session.setRender(true);
  return { idle, input };
}

const result = session.run(function* (g) {
  const steps = [...g.lib.continueSave()];
  const last = steps.pop();
  for (const step of steps) yield step;
  const entrance = g.frameNo;
  session.setCoverage(true, { clear: true, firstTicks: true });
  yield* play(g, 0, last.frames - 3);
  session.setRender(true);
  yield* play(g, 0, 3);
  const load = collect();
  const start = g.lib.where();
  const pixels = session.pixels();
  fs.writeFileSync(image, png(pixels));
  const colors = new Set(pixels).size;
  const { idle, input } = yield* tryMovement(g, start);
  tape?.renderRGB();
  const actions = [[input?.direction || 'up', 15], ['b', 3], ['', 15], ['b', 3], ['', 15], ['a', 3], ['', 24]];
  session.setCoverage(true, { clear: true, firstTicks: true });
  for (const [keys, frames] of actions) yield* play(g, keys || 0, frames);
  return { start, colors, idle, input, entranceFrame: entrance, actions,
    end: g.lib.where(), calls: { load, play: collect() } };
});
if (tape) {
  try { result.check = tape.check(save, path.dirname(image)); }
  catch (e) { result.check = { error: String(e.message).replaceAll(path.dirname(image), '<trial>').slice(0, 200) }; }
}
console.log(JSON.stringify(result));

// One isolated Continue. A room that never reaches VBlank must not
// prevent the remaining trials from running in separate processes.
import fs from 'node:fs';
import { openSession, png } from '../../../port/agent/session.mjs';

const [, , save, image, target] = process.argv;
const session = await openSession({ save });
const result = session.run(function* (g) {
  const steps = [...g.lib.continueSave()];
  const last = steps.pop();
  for (const step of steps) yield step;
  yield last.frames - 3;
  session.setRender(true);
  yield 3;
  const start = g.lib.where();
  const pixels = session.pixels();
  fs.writeFileSync(image, png(pixels));
  const colors = new Set(new Uint32Array(pixels.buffer, pixels.byteOffset, pixels.byteLength / 4)).size;
  const record = { start, colors };
  if (start.scene !== Number(target) || start.x == null) return record;

  // A walk-in animation or a current can move the player without input.
  // Compare with the same 15 frames in a control branch.
  session.setRender(false);
  const snap = session.snapshot();
  yield 15;
  const idle = record.idle = g.lib.where();
  if (idle.scene !== start.scene || idle.x == null) return record;
  for (const direction of ['up', 'left', 'right', 'down']) {
    session.restore(snap);
    yield g.press(direction, 15);
    const moved = g.lib.where();
    if (moved.scene === idle.scene && moved.x != null &&
        (idle.x !== moved.x || idle.z !== moved.z)) {
      record.input = { direction, moved };
      break;
    }
  }
  return record;
});
console.log(JSON.stringify(result));

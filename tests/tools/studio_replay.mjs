// Headless side of tests/tools/test_studio_replay.py. Use the same recorder
// and mGBA color arithmetic as the live Studio page.
import { openSession } from '../../port/agent/session.mjs';
import { createPollLog } from '../../port/web/poll-log.mjs';
import { liveScripts } from '../../port/web/live-scripts.mjs';
const save = process.argv[2];
const control = new Int32Array(new SharedArrayBuffer(32));
control[3] = 232;
let surface, tape, scripts;
const s = await openSession({ save, onBoot(g, session) {
  tape = createPollLog(g, control);
  scripts = liveScripts(g, session.memory);
  surface = session.exports.port_video_set_rgb888(1);
} });
const state = s.run(function* (g) {
  const steps = [...g.lib.continueSave()];
  const last = steps.pop();
  for (const step of steps) yield step;
  yield last.frames - 3;
  s.setRender(true);
  yield 3;
  const player = g.u32(0x02000580);
  return { ...g.lib.where(), origin: scripts.origin(player, g.u16(player + 16)) };
});
const rgb = Buffer.from(s.memory.buffer, surface, 240 * 160 * 4).toString('base64');
console.log(JSON.stringify({ state, tape: tape.encode(), rgb }));

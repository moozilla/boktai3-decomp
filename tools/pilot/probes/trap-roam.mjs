// Probe (port only): replay a recipe's movie to poll START (default 9148: reachability-coffin-
// trap-bounce has just let go of the coffin in 3161), then leave the coffin alone and log its
// state, position, roamFrame, currentValue and interaction target every EVERY frames (default
// 30) and on each state change, for WAIT frames (default 3000). MOVE=dir:frames walks Django
// first (e.g. MOVE=up:40) so he is out of the way.
//   START=9148 node tools/pilot/probes/probe.mjs tools/pilot/probes/trap-roam.mjs
import fs from 'node:fs';
const name = process.env.RECIPE ?? 'reachability-coffin-trap-bounce';
const movie = JSON.parse(fs.readFileSync(new URL(`../../portcov/recipes/${name}.json`, import.meta.url)));
const coffin = p => { const a = p.u32('gTetherActor'); return a ? p.read(a, 'struct TetherActor') : null; };
export default {
  save: `build/saves/${movie.save.checkpoint}.sav`, rawBattery: true,
  *play(p) {
    const start = Number(process.env.START ?? 9148);
    let poll = 0;
    for (const [mask, count] of movie.keyRuns) {
      const n = Math.min(count, start - poll);
      if (n > 0) yield* p.hold(mask, n);
      poll += n;
      if (poll >= start) break;
    }
    for (const step of (process.env.MOVE ?? '').split(',').filter(Boolean)) {
      const [dir, frames] = step.split(':');
      yield* p.hold(dir, Number(frames));
    }
    const wait = Number(process.env.WAIT ?? 3000), every = Number(process.env.EVERY ?? 30);
    let state = -1;
    for (let i = 0; i < wait; i++) {
      const c = coffin(p);
      if (!c) { console.log('no coffin', p.frame, p.scene); break; }
      if (c.state !== state || i % every === 0) {
        state = c.state;
        console.log(JSON.stringify({ f: p.frame, scene: p.scene, player: p.position && [p.position.x, p.position.z],
          state: c.state, pos: [c.position.x, c.position.z], roam: c.roamFrame, value: c.currentValue,
          max: c.maximumValue, enabled: c.interactionEnabled, target: [c.interactionProbe.target.x, c.interactionProbe.target.z],
          goal: [c.interactionTarget.x, c.interactionTarget.z], dy: c.displayOffsetY }));
      }
      yield* p.wait(1);
    }
    return true;
  },
};

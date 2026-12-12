// Probe (port only): replay a recorded recipe's keyRuns (RECIPE=name under tools/portcov/recipes)
// and log every scene change with its poll, plus the RepeatedEffect entries (puddles) while any
// exist (every EVERY polls). UNTIL stops at that poll.
//   RECIPE=pilot-white-forest-carmilla-blend node tools/pilot/probes/probe.mjs tools/pilot/probes/replay-scan.mjs
import fs from 'node:fs';
import { puddles } from './puddles.mjs';
const movie = JSON.parse(fs.readFileSync(new URL(`../../portcov/recipes/${process.env.RECIPE}.json`, import.meta.url)));
export default {
  save: `build/saves/${movie.save.checkpoint}.sav`, rawBattery: true, time: movie.time,
  *play(p) {
    const until = Number(process.env.UNTIL ?? Infinity), every = Number(process.env.EVERY ?? 120);
    let poll = 0, scene = -1, next = 0;
    for (const [mask, count] of movie.keyRuns) {
      for (let i = 0; i < count && poll < until; i++, poll++) {
        if (p.scene !== scene) {
          scene = p.scene;
          console.log(JSON.stringify({ poll, tick: p.tick, frame: p.frame, scene, story: p.story, pos: p.position }));
        }
        const e = puddles(p);
        if (e.length && poll >= next) {
          next = poll + every;
          console.log(JSON.stringify({ poll, tick: p.tick, scene, puddles: e.map(x => [x.state, x.behavior, x.balance, x.x, x.z]) }));
        }
        yield* p.hold(mask, 1);
      }
    }
    // After UNTIL: AFTER="wait:N sun:LUX ..." (sun through setSunWhenIdle), logging the
    // puddles and the sun level (gGameState+0x876) every 30 frames.
    const sunLevel = () => p.$.gGameState?.sunLevel;
    for (const step of (process.env.AFTER ?? '').split(' ').filter(Boolean)) {
      const [kind, v] = step.split(':');
      if (kind === 'sun') { p.setSunWhenIdle(Number(v)); continue; }
      if (kind === 'sunnow') { p.setSun(Number(v)); continue; }
      if (kind === 'tap') { yield* p.tap(v, 4); console.log(JSON.stringify({ tap: v, tick: p.tick, solarEnabled: p.$.gSolarEnabled })); continue; }
      for (let i = 0; i < Number(v); i++) {
        if (i % 30 === 0) console.log(JSON.stringify({ tick: p.tick, scene: p.scene, sun: sunLevel(), lux: p.sun, pending: p.sunPending, base: p.$.gSessionState?.solarBaseline, en: p.$.gSolarEnabled,
          puddles: puddles(p).map(x => [x.state, x.balance, x.stateFrame, x.frame]) }));
        yield* p.wait(1);
      }
    }
    return true;
  },
};

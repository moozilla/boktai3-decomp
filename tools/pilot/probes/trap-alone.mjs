// Probe: from reachability-coffin-trap-bounce's movie up to poll 9247 (the coffin taken up
// again in 3161, player (640,1158)), pull it north onto row 3 and then east across the floor
// trap at (1152,896) at full speed, logging the coffin and the player each frame.
//   node tools/pilot/probes/probe.mjs tools/pilot/probes/trap-alone.mjs   (NORTH=z to turn at)
import fs from 'node:fs';
const movie = JSON.parse(fs.readFileSync(new URL('../../portcov/recipes/reachability-coffin-trap-bounce.json', import.meta.url)));
const coffin = p => { const a = p.u32('gTetherActor'); return a ? p.read(a, 'struct TetherActor') : null; };
export function* prefix(p, until = 9247) {
  let poll = 0;
  for (const [mask, count] of movie.keyRuns) {
    const n = Math.min(count, until - poll);
    if (n > 0) yield* p.hold(mask, n);
    poll += n;
    if (poll >= until) break;
  }
}
export default {
  save: 'build/saves/0015.sav', rawBattery: true,
  *play(p) {
    yield* prefix(p);
    const log = tag => { const c = coffin(p);
      console.log(tag, p.frame, 'scene', p.scene, 'life', p.life, 'pos', p.position && [p.position.x, p.position.y, p.position.z],
        'coffin', c && [c.state, c.position.x, c.position.y, c.position.z, c.displayOffsetY, c.stateFrame]); };
    const north = Number(process.env.NORTH ?? 900);
    for (let i = 0; i < 80 && p.position.z > north; i++) { yield* p.hold(65, 1); if (i % 8 === 0) log('n'); }
    for (let i = 0; i < Number(process.env.EAST ?? 140) && p.scene === 3161; i++) { yield* p.hold(Number(process.env.EASTMASK ?? 17), 1); log('e'); }
    for (let i = 0; i < 60; i++) { yield* p.hold(0, 1); if (i % 4 === 0) log('w'); }
    return true;
  },
};

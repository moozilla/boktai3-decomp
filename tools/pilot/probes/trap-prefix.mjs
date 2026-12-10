// Probe: replay reachability-coffin-trap-bounce's movie on the port and log each scene change
// and every coffin state change (state, position, display offset, state frame).
// node tools/pilot/probes/probe.mjs tools/pilot/probes/trap-prefix.mjs   (UNTIL=poll to stop early)
import fs from 'node:fs';
const name = process.env.RECIPE ?? 'reachability-coffin-trap-bounce';
const movie = JSON.parse(fs.readFileSync(new URL(`../../portcov/recipes/${name}.json`, import.meta.url)));
export const coffin = p => { const a = p.u32('gTetherActor'); return a ? p.read(a, 'struct TetherActor') : null; };
export default {
  save: `build/saves/${movie.save.checkpoint}.sav`, rawBattery: true,
  *play(p) {
    let scene = -1, state = -1, poll = 0;
    const until = Number(process.env.UNTIL ?? Infinity);
    for (const [mask, count] of movie.keyRuns) {
      for (let i = 0; i < count && poll < until; i++) {
        yield* p.hold(mask, 1);
        poll++;
        const c = coffin(p);
        if (poll === Number(process.env.GRID)) {
          const g = p.grid();
          console.log('grid', g.w, g.h, JSON.stringify(g.cells[0]));
          for (let z = 0; z < g.h; z++)
            console.log("z", z, g.cells.slice(z * g.w, z * g.w + g.w).map(c => (c.open ? "" : "#") + c.level + (c.slope ? "s" : "") + (c.flags & ~3 ? ":" + c.flags.toString(16) : "")).join(" "));
        }
        if (p.scene !== scene || (c?.state ?? -1) !== state || process.env.EVERY && poll % Number(process.env.EVERY) === 0) {
          scene = p.scene; state = c?.state ?? -1;
          console.log('poll', poll, 'tick', p.tick, 'scene', p.scene, 'story', p.story, 'life', p.life,
            'pos', p.position && [p.position.x, p.position.z], 'mask', mask,
            'coffin', c && [c.state, c.position.x, c.position.y, c.position.z, c.displayOffsetY, c.stateFrame],
            'tether', p.status().player?.tetherMode);
        }
      }
    }
    return true;
  },
};

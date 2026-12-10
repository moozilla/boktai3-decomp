// Probe (port only): reachability-coffin-trap-bounce's movie to poll 9148 (3161, the coffin
// just let go at the CD22 door), then pull the coffin round 3161's trap-free loop (east to
// column 3, down it, row 7 east, column 7 up, row 5 west, column 5 up) to DROP (default cell 5,4),
// let go, walk Django to PARK (default cell 7,3; cells or :x:z points) and wait: once its counter runs out the coffin
// roams back toward its door (TetherActor_UpdateRoamingState, the navmesh route). Logs coffin
// state/position and the four traps' states.
//   node tools/pilot/probes/probe.mjs tools/pilot/probes/trap-fall.mjs
import fs from 'node:fs';
import { grabCoffin } from '../tactics/carry.mjs';
const movie = JSON.parse(fs.readFileSync(new URL('../../portcov/recipes/reachability-coffin-trap-bounce.json', import.meta.url)));
const coffin = p => { const a = p.u32('gTetherActor'); return a ? p.read(a, 'struct TetherActor') : null; };
const cell = s => s.split(',').map(Number).map(v => v * 256 + 128);
export default {
  save: `build/saves/${movie.save.checkpoint}.sav`, rawBattery: true,
  *play(p) {
    const log = e => console.log(JSON.stringify({ f: p.frame, ...e }));
    let poll = 0;
    for (const [mask, count] of movie.keyRuns) {
      const n = Math.min(count, 9148 - poll);
      if (n > 0) yield* p.hold(mask, n);
      poll += n;
      if (poll >= 9148) break;
    }
    const traps = new Set(['4,3', '7,4', '4,5', '5,6']);
    const trapState = () => {
      const m = p.$.gTileTriggerManager;
      return m ? Array.from({ length: 4 }, (_, i) => m.tiles[i]?.state ?? -1).join('') : null;
    };
    yield* grabCoffin(p, { log, avoidCells: traps });
    for (const wp of (process.env.ROUTE ?? '2,3 3,3 3,7 7,7 7,5 5,5 5,4').split(' ')) {
      const [x, z] = cell(wp);
      yield* p.dragTo([x, z], { frames: 900, avoidCells: traps });
      const c = coffin(p);
      log({ wp, at: p.position && [p.position.x, p.position.z], coffin: c && [c.state, c.position.x, c.position.z] });
    }
    yield* p.wait(4);
    for (const step of (process.env.PARK ?? '7,3').split(' ')) {
      const [x, z] = step.includes(':') ? step.slice(1).split(':').map(Number) : cell(step);
      const r = step.includes(':') ? { reached: yield* p.walkTo(x, z, { frames: 120, tolerance: 4 }) }
        : yield* p.navigate([x, z], { frames: 900, tolerance: 20, avoidCells: traps });
      log({ park: step, reached: r.reached, at: [p.position.x, p.position.z] });
    }
    let last = '', stepped = false;
    for (let i = 0; i < Number(process.env.WAIT ?? 2600); i++) {
      const c = coffin(p);
      const s = { scene: p.scene, state: c?.state, pos: c && [c.position.x, c.position.z], traps: trapState(),
        player: p.position && [p.position.x, p.position.z] };
      const key = JSON.stringify([s.scene, s.state, s.traps]);
      if (key !== last || i % 120 === 0) { log({ ...s, value: c?.currentValue, roam: c?.roamFrame }); last = key; }
      if (!c) break;
      if (process.env.STEPIN && s.traps?.[0] === '2' && !stepped) {
        // the coffin armed T1 (cell 4,3): step into its box too (STEPIN=x,z)
        stepped = true;
        const [x, z] = process.env.STEPIN.split(',').map(Number);
        yield* p.walkTo(x, z, { frames: 30, tolerance: 4 });
        continue;
      }
      yield* p.wait(1);
    }
    return true;
  },
};

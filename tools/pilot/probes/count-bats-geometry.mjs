// Probe: the Count's bats (bank 0013): log Django's attack collider and the nearest bat's
// health collider frame by frame during a few swings, and whether any bat enters state 5.
import { enterCountArena, takeControl, theCount } from '../tactics/count.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { toward } from '../pilot.mjs';

const COUNT = 0x0200d9a4;
export default {
  save: 'build/saves/0013.sav',
  rawBattery: true,
  *play(p) {
    const pool = () => p.scene === 3247 ? p.u32(COUNT + 0x9d8) : 0;
    const poolState = () => pool() ? p.u32(pool() + 0x18) : 0;
    yield* p.continueSave();
    if (!(yield* takeControl(p, q => q.scene === 3238))) return 'no control';
    p.beginSegment();
    if (!(yield* enterCountArena(p))) return 'no arena';
    p.beginFight('Count');
    yield* lookaheadFight(p, { target: theCount, done: q => !theCount(q) || poolState() === 1, frames: 6000,
      gunReady: () => false, horizon: 100, unavoidable: q => /FlashWindup/.test(theCount(q)?.tell ?? '') });
    console.log('bats out', p.frame, poolState(), p.position);
    const bats = () => Array.from({ length: 16 }, (_, i) => p.read(pool() + 0x3c + i * 364, 'struct ContactActor'));
    const col = c => `f${c.flags.toString(16)} c${c.contactFlags} p(${c.x},${c.y},${c.z}) b(${c.bounds.x},${c.bounds.y},${c.bounds.z})`;
    const me = () => p.$.gPlayers[0];
    let hits = 0;
    const health = () => p.u32(COUNT + 0x3a0);
    p.onSample = () => {
      if (!pool()) return;
      bats().forEach((b, i) => { if (b.state === 5 && b.stateFrame === 0) { hits++; console.log(p.frame, 'HIT slot', i, 'hc', health()); } });
    };
    p.checkpoint('t');
    for (let t = 0; t < 12; t++) {
      // nearest enabled bat
      let best = null;
      bats().forEach((b, i) => {
        const d = Math.hypot(b.position.x - p.position.x, b.position.z - p.position.z);
        if (b.state <= 4 && (!best || d < best.d)) best = { i, d, b };
      });
      if (!best) { yield* p.wait(8); continue; }
      const key = toward(p.position, best.b.position);
      if (key) yield* p.hold(key, 1);
      yield* p.hold('b', 2);
      for (let k = 0; k < 14; k++) {
        const a = me().statModifierContext.attackCollider;
        const b = bats()[best.i];
        console.log(p.frame, 'anim', me().animationIndex, 'atk', col(a), 'bat', best.i, 'st', b.state, col(b.healthCollider), 'pos', b.position.x, b.position.y, b.position.z);
        yield* p.wait(1);
      }
      yield* p.wait(20);
    }
    console.log('hits', hits, 'healthCost', health());
    return true;
  },
};

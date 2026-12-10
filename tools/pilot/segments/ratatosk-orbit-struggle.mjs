import opening from './ratatosk-first-volley.mjs';
import { readObserver } from '../observer_read.mjs';

// Bank 0065 (5965, story 170) on its battery, one take:
// * ratatosk-first-volley: six hits during the first volley, no damage.
// * Django walks to (2050, 2800) and stands. Ratatosk's next attack is the orbit (attack phase 5,
//   Ratatosk_UpdatePlayerOrbitAttack): its shot hits him (30 life, hitTimer 120), and the orbit
//   pulls him toward the midpoint in tether mode 0x19.
// * He struggles: the D-pad turned round (up, right, down, left, one frame each) advances his
//   facing-change counter (Player +0x4f4); once it has moved more than the orbit's angleLimit (18)
//   the orbit calls Player_EndState25 and sets `ended`, so sequence 2 skips the 42-damage throw
//   (Player_ApplyInterpolatedMovement).
// * He waits out the orbit's end and the take closes when Ratatosk moves on (phase 2).
// The spot: probe tools/pilot/probes/ratatosk-orbit-struggle.mjs SURVEY=1 (from 32 standing spots,
// the ones where the first life lost is the orbit's catching shot, 30).
// Reviewed: observer ratatosk-orbit-struggle-v1 at the start of the wait, at every change of
// Ratatosk's phase, sequence or ended flag and of Django's tether mode/phase, life or
// facing-change counter (and every 30 polls) until the orbit ends, and at the close.
const OBSERVER = 'ratatosk-orbit-struggle-v1';

export default {
  id: 'ratatosk-orbit-struggle',
  title: 'Ratatosk - caught in the orbit, struggle free',
  save: opening.save,
  rawBattery: true,
  witnesses: opening.witnesses,
  *play(p) {
    if (!(yield* opening.play(p))) return false;
    const log = (...a) => process.env.PILOT_LOG && console.log(...a);
    const fields = () => readObserver(p, OBSERVER);
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      log('sample', p.tick, JSON.stringify(f));
    }
    let pending = null, watching = false;
    const key = f => [f.phase, f.sequence, f.ended, f.tetherMode, f.tetherPhase, f.life, f.facingChanges].join();
    p.onSample = () => {
      if (!watching) return;
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const f = fields(), last = p.reviews[p.reviews.length - 1];
      if (!last || key(f) !== key(last) || p.tick - last.tick >= 30) pending = { f, tick: p.tick, frame: p.frame };
    };
    const held = () => fields().tetherMode === 0x19;
    yield* sample();
    p.beginFight('Ratatosk orbit');
    p.caption('Stand where the orbit shot reaches');
    yield* p.walkTo(2050, 2800, { frames: 200, tolerance: 20 });
    watching = true;
    for (let n = 0; n < 500 && !held(); n++) yield* p.wait(1);
    if (!held() || p.life !== 342) { log('not caught', p.life); return false; }
    p.caption('Caught in the orbit: struggle free');
    const dirs = ['up', 'right', 'down', 'left'];
    for (let k = 0; k < 160 && held(); k++) yield* p.tap(dirs[k % 4], 1);
    if (held() || fields().ended !== 1) return false;
    p.caption('Free. Wait for the orbit to end');
    for (let n = 0; n < 400 && fields().phase === 5; n++) yield* p.wait(1);
    yield* p.wait(20);
    watching = false;
    p.endFight(true);
    if (fields().phase === 5 || p.life !== 342) return false;
    yield* sample();
    const score = p.summary();
    return p.scene === 5965 && score.connected === score.strikes && !score.healingItems;
  },
};

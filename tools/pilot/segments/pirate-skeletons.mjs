import { untilControl, guardedNavigate, clearRoom, foes, nearest } from '../story.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { toward } from '../pilot.mjs';
import { readObserver } from '../observer_read.mjs';

// Bank 0042 (Pirate Island 4729, story 131) on the unchanged battery, one take:
// * 4729 CD27 -> 4771 -> 4767 -> 4716 -> 4711 -> 4679 CD23 -> 4683 (four Crows, walked past)
//   CD22 -> 4695 entrance 7. Entrance 7 or 8 at story outside 136-137 places listing 4695's two
//   Skeletons: 0xaaf2 on path 4 with script category 6 (GUARD) and 0x96f2 on path 5 with
//   category 7 (ARMED) (procedure 1509 -> listings 1512 / 1515, `-k 6` / `-k 7`). An ordinary
//   Skeleton (category 5) has one close attack; the GUARD picks a forward lunge (behavior 1:
//   wind-up, burst, decaying lunge, Skeleton_UpdateAlternateAttackRecovery) or, at half health
//   and close in front, the multi-hit (behavior 2: SceneActorApproach_RunAlternateTimedAction,
//   SceneActorReaction_TickMultiHitAnimation); the ARMED one captures Django's position and
//   fires a homing burst (behavior 3: CaptureTargetAndRunAction, Begin/UpdateHomingBurst, a
//   TimedSprite from the directional projectile pool, UpdateHeavyAttackRecovery) or, below half
//   health with Django within 320 units in front, swings (behavior 0:
//   SceneActorReaction_TickQueuedContact): a swing that misses ends in
//   Skeleton_UpdateAttackRecovery, one that lands sheds its bones (Skeleton_ShedBones: category
//   5 from then on, Skeleton_InitializeCategoryProfile).
// * The fight: both to half health (clearRoom, each target only while above 209 of 418), 600
//   frames of dodging without attacking (the GUARD's lunge and multi-hit, the ARMED burst), the
//   ARMED swing baited twice (close in on clear steps only; first walk straight out of reach as
//   it starts, then stand in it: about 30 life), clearRoom to the end, out by CD22 before the
//   downed Skeletons get up.
// Probe: tools/pilot/probes/pirate-block-puzzle.mjs (OPS door:CD27 door:CD22 door:CD22
// door:CD22 door:CD22 door:CD23 go:CD22 foes:3000:half foes:600:evade foes:900:bait:7:retreat
// foes:900:bait:7:take foes:3000:fight door:CD22).
// Reviewed: observer pirate-skeletons-v1 at the start, in 4695, at every change of a registry
// actor's control kind, category or health or of the projectile pool (and every 60 polls)
// through the fight, and back in 4683.
const OBSERVER = 'pirate-skeletons-v1';
const ROUTE = ['CD27', 'CD22', 'CD22', 'CD22', 'CD22', 'CD23'];
const SWING = 'SceneActorReaction_TickQueuedContact';
const HALF = 209;

export default {
  id: 'pirate-skeletons',
  title: 'Pirate Island - the GUARD and ARMED Skeletons of 4695: lunge, multi-hit, homing burst, swing',
  save: 'build/saves/0042.sav',
  rawBattery: true,
  *play(p) {
    const log = (...a) => process.env.PILOT_LOG && console.log(...a);
    const fields = () => readObserver(p, OBSERVER);
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      log('sample', p.tick, JSON.stringify(f));
    }
    // During the fight: a review at the first poll after a change of any registry actor's
    // control kind, category or health or of the projectile pool, or 60 polls after the last
    // (onSample runs on trial frames too; the pilot rewinds reviews with them).
    let pending = null, watching = false;
    const key = f => [0, 1, 2].map(n => [f[`a${n}Category`], f[`a${n}Health`], f[`a${n}Control`]].join()).join() +
      `|${f.shotsAllocated}|${f.shot0State}`;
    p.onSample = () => {
      if (!watching) return;
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const f = fields(), last = p.reviews[p.reviews.length - 1];
      if (!last || key(f) !== key(last) || p.tick - last.tick >= 60) pending = { f, tick: p.tick, frame: p.frame };
    };
    const category = e => p.u16(e.id + 0x98) & 0xff;
    const armed = q => nearest(q, foes(q).filter(e => category(e) === 7));
    function* door(name) {
      const from = p.scene;
      for (let n = 0; n < 4 && p.scene === from; n++) {
        yield* guardedNavigate(p, name, { frames: 2400, eventWait: 40 });
        if (p.scene === from && foes(p).length) yield* clearRoom(p, { frames: 2400 });
      }
      yield* untilControl(p, { limit: 600 });
      yield* p.wait(10);
      log('door', p.tick, name, p.scene, p.life);
      return p.scene !== from;
    }
    // Close in on the ARMED Skeleton on steps the lookahead finds clear until it swings.
    function* baitSwing() {
      const r = yield* lookaheadFight(p, { target: () => null, frames: 900, horizon: 40, done: q => armed(q)?.tell === SWING,
        approach: q => { const f = armed(q); return f && q.position && Math.hypot(f.x - q.position.x, f.z - q.position.z) > 200 ? toward(q.position, f) : null; } });
      return r.done;
    }
    yield* p.continueSave();
    p.beginSegment();
    yield* p.wait(60);
    if (p.scene !== 4729 || p.story !== 131) return false;
    yield* sample();
    p.caption('4729 to 4683');
    for (const name of ROUTE) if (!(yield* door(name))) return false;
    if (p.scene !== 4683) return false;
    // 4683's four Crows: straight to CD22 (unguarded, as the probe).
    yield* p.navigate('CD22', { frames: 2400, eventWait: 40 });
    yield* untilControl(p, { limit: 600 });
    yield* p.wait(10);
    if (p.scene !== 4695) return false;
    yield* sample();
    watching = true;
    p.caption('4695: the GUARD and ARMED Skeletons');
    p.beginFight('Skeletons');
    yield* clearRoom(p, { frames: 3000, name: false, done: q => foes(q).every(e => e.life <= HALF),
      target: q => nearest(q, foes(q).filter(e => e.life > HALF)) });
    p.caption('Dodge the lunge, the multi-hit and the homing burst');
    yield* lookaheadFight(p, { target: () => null, done: () => false, frames: 600, horizon: 50 });
    p.caption('The ARMED swing: out of reach');
    if (!(yield* baitSwing())) return false;
    {
      const f = armed(p), dx = p.position.x - f.x, dz = p.position.z - f.z, d = Math.hypot(dx, dz) || 1;
      yield* p.walkTo(f.x + dx / d * 700, f.z + dz / d * 700, { frames: 40, tolerance: 24 });
      yield* p.wait(30);
    }
    p.caption('The ARMED swing: taken');
    if (!(yield* baitSwing())) return false;
    yield* p.wait(60);
    p.caption('The Skeletons down');
    const won = yield* clearRoom(p, { frames: 3000, name: false });
    p.endFight(won);
    watching = false;
    yield* untilControl(p, { limit: 600 });
    if (!(yield* door('CD22'))) return false;
    yield* sample();
    return won && p.scene === 4683;
  },
};

import first from './ratatosk-first-volley.mjs';
import { toward } from '../pilot.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { fangOptions, transformWhenSafe } from '../tactics/dark-trance.mjs';
import { readObserver } from '../observer_read.mjs';

// Bank 0065 (5965, story 170) on its battery, one take: ratatosk-dark-fang's opening (the first
// volley fills the trance gauge; transform while nothing can reach Django) and its Dark Fang
// fight, closed after the third bite that puts Ratatosk in inactive state 2. A bite's damage
// (Ratatosk_ApplyDamageReaction kind 0) starts the directional reaction (16) and inactive state 2,
// Ratatosk_UpdateTimedState16, which on entry requests reaction 16 again (restarting it the next
// frame) and counts the action timer up.
// Reviewed: observer ratatosk-reaction-v1 at the start of the fight, at every change of
// Ratatosk's mode, state, phase, reaction, finished/entry flags or health and of Django's life
// or tether (and every 30 polls), and at the close.
const OBSERVER = 'ratatosk-reaction-v1';

export default {
  id: 'ratatosk-dark-fang-reaction',
  title: 'Ratatosk - Dark Fang bites, the reaction states',
  save: first.save,
  rawBattery: true,
  // The three Dark Fang bites the take is for drain life (Player_UpdateGrabMotion): allow them.
  policy: { lifeGainEvents: { drain: 3 }, lifeGainLife: { drain: 129 } },
  witnesses: first.witnesses,
  *play(p) {
    if (!(yield* first.play(p))) return false;
    const log = (...a) => process.env.PILOT_LOG && console.log(...a);
    const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Ratatosk');
    if (p.observe().player?.tranceGauge < 1000 || boss()?.life !== 3296) return false;
    const fields = () => readObserver(p, OBSERVER);
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      log('sample', p.tick, JSON.stringify(f));
    }
    let pending = null, watching = false;
    const key = f => [f.mode, f.index, f.phase, f.animation, f.actionState, f.finished, f.enter, f.health,
      f.life, f.tetherMode, f.tetherPhase].join();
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
    // Bites that reached inactive state 2, counted from the committed samples.
    const bites = () => {
      let n = 0, was = false;
      for (const r of p.reviews) {
        if (r.kind !== 'observer') continue;
        const now = r.mode === 1 && r.phase === 2;
        if (now && !was) n++;
        was = now;
      }
      return n;
    };
    yield* sample();
    watching = true;
    p.beginFight('Ratatosk as Black Django');
    p.caption('The trance gauge is full. Transform while nothing can reach Django');
    if (!(yield* transformWhenSafe(p))) return false;
    p.caption('Dark Fang only when a trial bite lands and the reply misses');
    const fight = yield* lookaheadFight(p, { ...fangOptions, target: () => boss() ?? null,
      done: () => !boss() || bites() >= 3, frames: 3000, horizon: 60,
      approach: q => { const t = boss(); return t && Math.hypot(t.x - q.position.x, t.z - q.position.z) > 300 ? toward(q.position, t) : null; } });
    if (!fight.done || bites() < 3) { log('bites', bites()); return false; }
    p.caption('Three bites. Step back');
    for (let n = 0; n < 60 && fields().mode === 1; n++) yield* p.wait(1);
    yield* p.wait(10);
    watching = false;
    p.endFight(true);
    yield* sample();
    const score = p.summary();
    return score.strikes > 0 && score.connected === score.strikes && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

// Any Armor (`E043`, `Armor_Create`): break its plating, then play the broken phase.
//
// `Armor_InitFromScript` sets bit 0 of the flags word at +0xB32 (0x8001). The decision
// functions read that bit as "intact"; with it clear they take their second branch (kind 4
// alternates fast mode and launches its parts with behavior 8, kind 12 starts the white
// fade of behavior 41, ...). The only writer that clears it is action 17,
// `ActorController_UpdateBounceParticle`, started by behavior 14, which
// `Armor_ReceiveColliderContact` sets when a contact leaves the Armor below its guard
// threshold (+0xB24, half its maximum health by default) or breaks its guard. Dark Fang
// bites (`Armor_ReceiveTargetEvent`) lower health without it, so the break needs a sword
// or gun contact below half health.
import { toward } from '../pilot.mjs';
import { lookaheadFight } from './lookahead.mjs';

export const armors = p => p.observe().enemies.filter(e => e.kind === 'Armor');
export const intact = (p, a) => Boolean(p.u16(a.id + 0xb32) & 1);
export const armorType = kind => (0x80000000 + kind) >>> 0;
// The Armor's task outlives its health: the boss projection lists it until the death
// sequence destroys the task.
export const armorTaskAlive = (p, id) => p.tasks().some(t => !t.dead && Number(t.task) === id);

const swing = function* (q, key) { yield* q.hold(key, 1); yield* q.hold('b', 2); yield* q.wait(1); };

// Sword lookahead against one Armor until `done`: a swing only when its trial connects and
// nothing lands back over the horizon.
export function* swordArmor(p, armor, done, { frames = 6000, horizon = 40, reach = 90 } = {}) {
  return yield* lookaheadFight(p, {
    target: () => armor() ?? null, frames, horizon, shotWait: 24, tolerance: Infinity, commit: true,
    done, attack: swing,
    approach: q => { const t = armor(); return t && Math.hypot(t.x - q.position.x, t.z - q.position.z) > reach ? toward(q.position, t) : null; },
  });
}

// Break the plating, then keep clear of the broken Armor for `watch` frames so its
// second-branch behaviors run, then (optionally) finish it with the sword.
export function* breakArmor(p, armor, { frames = 6000, watch = 900, finish = true } = {}) {
  const broke = yield* swordArmor(p, armor, () => !armor() || !intact(p, armor()), { frames });
  if (!broke.done || !armor()) return { broken: false };
  p.caption('Plating broken. Keep clear while the armor changes its attacks');
  yield* lookaheadFight(p, { target: () => null, done: () => !armor(), frames: watch, horizon: 60 });
  if (!finish) return { broken: true, defeated: false };
  p.caption('Finish it: swing only when the swing lands and nothing lands back');
  const end = yield* swordArmor(p, armor, () => !armor() || armor().life <= 0, { frames });
  return { broken: true, defeated: Boolean(end.done) };
}

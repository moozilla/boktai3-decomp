import { toward } from '../pilot.mjs';
import { breakOpening, darkFight, disableLeftClaw } from '../tactics/vanargand.mjs';
import { transformWhenSafe } from '../tactics/dark-trance.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';

// Bank 0070 on the unchanged battery, as vanargand-defeat: the opening break and the left
// claw with the sword, then Dark Trance. Once Black Django's bites have taken both claws,
// Vanargand_UpdateSweepingProjectileAttack fires its sweep projectiles from
// VanargandProjectile_Create with no targetSource. A sword hit on one
// (VanargandProjectile_OnContact: the attacking collider's statRewardFlags & 1, set only
// by Django's sword colliders) puts it in state 1, VanargandProjectile_UpdateApproachLaunch,
// whose first frame aims a sourceless projectile at SceneActors_GetAvailablePosition()
// (the first unlocked scene actor's target position: Vanargand's).
// Each round of the fight, a sourceless projectile within 420 units is tried: a sword swing
// toward it after 0-28 frames; the first trial whose projectile enters state 1 with no
// damage is played. The objective is that reflection.
// Reviewed: observer vanargand-projectile-v1 at the start, at the first input poll that sees
// the reflected projectile in state 1 and 10 frames later (both from the per-frame hook,
// as in ancient-tree-count-rematch), and at the close.
const OBSERVER = 'vanargand-projectile-v1';
const POOL_DESTROY = 0x081b6ffc, TASK_LIST9 = 0x03005280 + 9 * 8;
const SLOTS = 0x24, SLOT = 0x234;
const s16 = v => (v << 16) >> 16;

function findPool(p) {
  for (let t = p.u32(TASK_LIST9), n = 0; t && n < 1024; t = p.u32(t + 4), n++)
    if (!(p.u16(t + 0x12) & 1) && ((p.u32(t + 0xc) & ~1) >>> 0) === (POOL_DESTROY & ~1) >>> 0) return t;
  return 0;
}
function projectiles(p, pool) {
  if (!pool) return [];
  const mask = p.u32(pool + 0x18), out = [];
  for (let i = 0; i < 8; i++) {
    if (!(mask & (1 << i))) continue;
    const a = pool + SLOTS + i * SLOT;
    out.push({ i, a, state: (p.u16(a) >> 8) & 0xff, x: s16(p.u16(a + 0x14)), z: s16(p.u16(a + 0x18)),
      target: p.u32(a + 0x54), source: p.u32(a + 0x58) });
  }
  return out;
}

export default {
  id: 'vanargand-reflect',
  title: 'Vanargand - the sword turns a sweep projectile back',
  save: 'build/saves/0070.sav',
  rawBattery: true,
  *play(p) {
    const log = (...a) => process.env.PILOT_LOG && console.log(p.frame, p.life, ...a);
    const fields = () => {
      const pool = findPool(p), f = { observer: OBSERVER, scene: p.scene, story: p.story,
        activeMask: pool ? p.u32(pool + 0x18) & 0xff : 0 };
      for (let i = 0; i < 8; i++) {
        const a = pool + SLOTS + i * SLOT;
        f[`state${i}`] = pool ? (p.u16(a) >> 8) & 0xff : 0;
        f[`target${i}`] = pool ? p.u32(a + 0x54) : 0;
      }
      return f;
    };
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      return f;
    }
    yield* p.continueSave();
    const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Vanargand');
    if (p.scene !== 6165 || p.story !== 187 || p.life !== 460 || boss()?.life !== 8004) return false;
    p.beginSegment();
    yield* sample();
    p.beginFight('Vanargand first break');
    const opened = yield* breakOpening(p);
    p.endFight(opened);
    if (!opened) return false;
    yield* p.wait(16);
    p.beginFight('Vanargand left claw');
    const clear = yield* disableLeftClaw(p);
    p.endFight(clear);
    if (!clear) return false;
    p.beginFight('Vanargand: a sword reflection');
    p.caption('The trance gauge is full. Transform where nothing can reach');
    if (!(yield* transformWhenSafe(p, { horizon: 90 }))) return false;

    // The per-frame hook marks the first input poll that sees a reflected sourceless
    // projectile (state 1, no targetSource) and a poll 10 frames later. Reviews are restored
    // on a rewind, so a sample from a discarded trial is taken again.
    let pool = 0, reflected = false, pending = null;
    const tried = new Set();
    const base = p.reviews.length;
    const reflecting = () => projectiles(p, pool).some(q => q.state === 1 && !q.source);
    p.onSample = () => {
      if (p.frame % 30 === 0 && (!pool || !p.u32(pool + 0x18))) pool = findPool(p);
      // A slot that was tried and has since been released may hold a new projectile.
      const live = new Set(projectiles(p, pool).map(q => q.a));
      for (const a of tried) if (!live.has(a)) tried.delete(a);
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const n = p.reviews.length - base;
      if (n === 0 ? reflecting() : n === 1 && p.frame >= p.reviews[base].frame + 10)
        pending = { f: fields(), tick: p.tick, frame: p.frame };
    };
    const damage = () => p.summary().rooms.reduce((t, r) => t + r.damage, 0);
    const candidate = () => {
      if (reflected || !pool) return null;
      const at = p.position;
      return projectiles(p, pool).find(q => !q.source && q.state === 0 && !tried.has(q.a) &&
        Math.hypot(q.x - at.x, q.z - at.z) < 420) ?? null;
    };
    function* swing(q, delay) {
      yield* p.wait(delay);
      const now = projectiles(p, pool).find(r => r.a === q.a);
      const key = now && toward(p.position, now);
      if (key) yield* p.hold(key, 1);
      yield* p.hold('b', 2);
    }
    function* each() {
      const q = candidate();
      if (!q) return false;
      tried.add(q.a);
      for (let delay = 0; delay <= 28; delay += 2) {
        p.checkpoint('reflect');
        const before = damage();
        yield* swing(q, delay);
        let hit = false;
        for (let k = 0; k < 40 && !hit; k++) { yield* p.wait(1); hit = reflecting(); }
        yield* p.wait(20);
        const ok = hit && damage() === before;
        p.rewind('reflect');
        if (ok) {
          p.caption('Both claws are down: the sword turns a sweep projectile back');
          yield* swing(q, delay);
          yield* p.until(reflecting, 40);
          reflected = reflecting();
          log('reflected', delay, reflected);
          return true;
        }
      }
      return false;
    }
    yield* darkFight(p, { frames: 30000, log, each, interrupt: () => Boolean(candidate()), until: () => reflected });
    if (!reflected) return false;
    yield* p.until(() => p.reviews.length === base + 2, 60);
    p.endFight(p.reviews.length === base + 2);
    if (p.reviews.length !== base + 2) return false;
    // Keep clear (no attack) while the reflected projectile flies, then close.
    yield* lookaheadFight(p, { target: () => null, done: () => false, frames: 60, horizon: 90 });
    p.onSample = null;
    const last = yield* sample();
    const score = p.summary();
    return last.scene === 6165 && score.strikes > 0 && !score.healingItems;
  },
};

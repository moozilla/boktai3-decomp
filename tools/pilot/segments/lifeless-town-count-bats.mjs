import { defeatCount, enterCountArena, takeControl, theCount } from '../tactics/count.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';

// Bank 0013 (story 53, scene 3238) on the unchanged battery, through the Count's fight in
// 3247 (story 55), as lifeless-town-count, but Django first keeps clear until the Count's
// bat phase.
// * The Count (step table kind 0) at 0x0200D9A4 keeps his contact pool (graphics.contactPool,
//   +0x9D8). SceneActorState_StartContactPool records his health (healthCostBaseline +0x3A4)
//   and calls ContactActorPool_Start (pool state 1): sixteen bats fly out above the floor
//   (y 772 and up; Django stands at 512). A bat that reaches Django bites through its
//   resource collider: ContactActor_ApplyResourceContact shows the cost (9 here) and
//   SceneActors_AddResourceCost adds it to resourceCostAccumulator (+0x39C), which the Count
//   drains into Django's life. The lookahead (no attack) cannot keep every bat off; one bite
//   is within the room's damage budget.
// * Striking the bats (ContactActor_ApplyHealthContact -> SceneActors_AddHealthCost) was
//   tried and never connected: 529 trials of a swing (plain or held 50 frames) at the
//   nearest bat within 260 units, 0-28 frames after each check (notes/play15_2026-12-09.md).
// * After the bite Django keeps clear until the bats are gone, then the lifeless-town Count
//   tactics (tactics/count.mjs) finish the fight.
// Reviewed: observer count-bats-v1 at the start, at the first input poll that sees the
// pool started and the first that sees a bite's cost accumulated (both from the per-frame
// hook, as in ancient-tree-count-rematch), and after the fight (story 55).
const OBSERVER = 'count-bats-v1';
const COUNT = 0x0200d9a4;
const TASK_LIST8 = 0x03005280 + 8 * 8, COUNT_DESTROY = 0x08028f48, POOL_DESTROY = 0x08043c24;

export default {
  id: 'lifeless-town-count-bats',
  title: 'Lifeless Town - the Count\'s bats, one bite',
  save: 'build/saves/0013.sav',
  rawBattery: true,
  *play(p) {
    const log = (...a) => process.env.PILOT_LOG && console.log(p.frame, p.life, ...a);
    const pool = () => p.scene === 3247 ? p.u32(COUNT + 0x9d8) : 0;
    const poolState = () => pool() ? p.u32(pool() + 0x18) : 0;
    const resourceCost = () => pool() ? p.u32(COUNT + 0x39c) | 0 : 0;
    // As the observer reads them: the first live task of list 8 with the destroy callback.
    const task = destroy => {
      for (let t = p.u32(TASK_LIST8), n = 0; t && n < 1024; t = p.u32(t + 4), n++)
        if (!(p.u16(t + 0x12) & 1) && ((p.u32(t + 0xc) & ~1) >>> 0) === destroy) return t;
      return 0;
    };
    const fields = () => {
      const c = task(COUNT_DESTROY), b = task(POOL_DESTROY);
      return { observer: OBSERVER, scene: p.scene, story: p.story,
        health: c ? p.u16(c + 0x94) : 0, poolState: b ? p.u32(b + 0x18) >>> 0 : 0,
        resourceCost: c ? p.u32(c + 0x39c) >>> 0 : 0, healthCost: c ? p.u32(c + 0x3a0) >>> 0 : 0,
        baseline: c ? p.u32(c + 0x3a4) >>> 0 : 0, clearRequested: b ? p.u16(b + 0x1e) & 0xff : 0 };
    };
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      return f;
    }
    yield* p.continueSave();
    if (!(yield* takeControl(p, q => q.scene === 3238))) return false;
    if (p.story !== 53 || p.life !== 149) return false;
    p.beginSegment();
    yield* sample();
    p.caption('North to the Count');
    if (!(yield* enterCountArena(p))) return false;
    if (!theCount(p) || theCount(p).id !== COUNT) return false;

    // The per-frame hook marks the first input poll that sees the pool started and the
    // first that sees a bat's cost accumulated. Reviews are restored on a rewind, so a
    // sample from a discarded trial is taken again.
    const base = p.reviews.length;
    let pending = null;
    p.onSample = () => {
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const n = p.reviews.length - base;
      if (n === 0 ? poolState() === 1 : n === 1 && resourceCost() > 0)
        pending = { f: fields(), tick: p.tick, frame: p.frame };
    };
    p.beginFight('Count');
    const winding = q => /FlashWindup/.test(theCount(q)?.tell ?? '');
    p.caption('Keep clear until the Count turns into bats');
    yield* lookaheadFight(p, { target: theCount, done: q => !theCount(q) || poolState() === 1, frames: 6000,
      gunReady: () => false, horizon: 100, unavoidable: winding });
    if (poolState() !== 1) return false;
    log('bats out');
    p.caption('The bats: let one reach Django');
    // Each round, trial standing still or walking 8-24 frames in each direction, then 30
    // frames still; play the first whose only damage is one bite (resource cost seen above
    // zero by the per-frame hook). Otherwise keep clear for 8 frames with the lookahead.
    const damage = () => p.summary().rooms.reduce((t, r) => t + r.damage, 0);
    const dirs = [0, 'down+right', 'down', 'down+left', 'left', 'up+left', 'up', 'up+right', 'right'];
    const batEnd = p.frame + 2000;
    while (p.frame < batEnd && theCount(p) && poolState() === 1 && p.reviews.length < base + 2) {
      let pick = null;
      for (const len of [8, 16, 24]) {
        for (const key of dirs) {
          p.checkpoint('bite');
          const before = damage();
          if (key) yield* p.hold(key, len); else yield* p.wait(len);
          yield* p.wait(30);
          const ok = p.reviews.length >= base + 2 && damage() - before > 0 && damage() - before <= 9;
          p.rewind('bite');
          if (ok) { pick = { key, len }; break; }
        }
        if (pick) break;
      }
      if (pick) {
        if (pick.key) yield* p.hold(pick.key, pick.len); else yield* p.wait(pick.len);
        yield* p.until(() => p.reviews.length >= base + 2, 30);
        log('bite taken', JSON.stringify(pick));
        break;
      }
      yield* lookaheadFight(p, { target: () => null, done: q => !theCount(q) || poolState() !== 1, frames: 8, horizon: 100 });
    }
    log('bite', resourceCost(), poolState(), p.reviews.length - base);
    if (p.reviews.length < base + 2) {
      yield* p.until(() => p.reviews.length >= base + 2, 30);
      if (p.reviews.length < base + 2) return false;
    }
    yield* lookaheadFight(p, { target: () => null, done: q => !theCount(q) || poolState() !== 1, frames: 2000, horizon: 100 });
    log('bats gone', poolState());
    p.caption('Stay out of reach when he recoils: his lunge ends in a bite');
    const done = yield* defeatCount(p);
    p.endFight(done);
    if (!done) return false;
    p.onSample = null;
    p.caption('The Count is beaten');
    if (!(yield* takeControl(p, q => q.story === 55, 900))) return false;
    yield* p.wait(40);
    const last = yield* sample();
    const score = p.summary();
    return last.story === 55 && score.strikes > 0 && !score.healingItems;
  },
};

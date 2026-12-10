import { defeatCount, enterCountArena, takeControl, theCount } from '../tactics/count.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { toward } from '../pilot.mjs';

// Bank 0013 (story 53, scene 3238) on the unchanged battery, through the Count's fight in
// 3247 (story 55), as lifeless-town-count-bats, but Django strikes the bats instead of
// letting one bite.
// * The bats' health collider (ContactActor_InitializeSlot: half extents 32x240x32, centre
//   120 above the bat) spans 120 below a bat to 360 above it; the bats settle 200 above the
//   Count (y 772 here) and a plain sword swing's box (Player_InitializeActionContact: origin
//   200 above Django's feet, half height 50, centre 25 lower) reaches y 737, so an ordinary
//   swing meets a bat that passes within reach. (play15 measured the Count's
//   healthCostAccumulator after each trial, which the Count drains the same frame, and so saw
//   no hit.)
// * A struck bat: ContactActor_ApplyHealthContact puts it in state 5 (ContactActor_UpdateReaction,
//   20 frames of recoil) and passes the cost to SceneActors_AddHealthCost, which adds it to the
//   Count's healthCostAccumulator (+0x3A0) and, once his health less the accumulated cost is
//   50 or more from the baseline he had when the bats flew out (+0x3A4), calls
//   SceneActors_RequestContactPoolClear -> ContactActorPool_RequestClear (lifetime 600: the
//   pool sets clearRequested and the bats retreat, state 6).
// * Per round Django trials a swing at the nearest flying bat and plays it when a bat enters
//   state 5 and he takes no damage; otherwise the lookahead keeps him clear for 8 frames.
//   After the clear the lookahead waits out the retreat, then the Count tactics finish him.
// Reviewed: observer count-bats-v2 at the start, at the first input poll that sees the pool
// started, the first that sees a struck bat, the first that sees the clear requested (all
// marked from the per-frame hook), and after the fight (story 55).
const OBSERVER = 'count-bats-v2';
const COUNT = 0x0200d9a4;
const TASK_LIST8 = 0x03005280 + 8 * 8, COUNT_DESTROY = 0x08028f48, POOL_DESTROY = 0x08043c24;
const SLOT = 0x3c, SLOT_SIZE = 0x16c;

export default {
  id: 'lifeless-town-count-bats-strike',
  title: 'Lifeless Town - the Count\'s bats struck with the sword',
  save: 'build/saves/0013.sav',
  rawBattery: true,
  *play(p) {
    const log = (...a) => process.env.PILOT_LOG && console.log(p.frame, p.life, ...a);
    // As the observer reads them: the first live task of list 8 with the destroy callback.
    const task = destroy => {
      for (let t = p.u32(TASK_LIST8), n = 0; t && n < 1024; t = p.u32(t + 4), n++)
        if (!(p.u16(t + 0x12) & 1) && ((p.u32(t + 0xc) & ~1) >>> 0) === destroy) return t;
      return 0;
    };
    const pool = () => task(POOL_DESTROY);
    const poolState = () => pool() ? p.u32(pool() + 0x18) >>> 0 : 0;
    const clearRequested = () => pool() ? p.u16(pool() + 0x1e) & 0xff : 0;
    const batState = (b, i) => p.u16(b + SLOT + i * SLOT_SIZE) >> 8;
    const bats = () => {
      const b = pool();
      if (!b) return [];
      return Array.from({ length: 16 }, (_, i) => {
        const s = b + SLOT + i * SLOT_SIZE;
        return { i, state: batState(b, i), x: p.u16(s + 0x14) << 16 >> 16, y: p.u16(s + 0x16) << 16 >> 16,
          z: p.u16(s + 0x18) << 16 >> 16 };
      });
    };
    const struck = () => bats().some(b => b.state === 5);
    const fields = () => {
      const c = task(COUNT_DESTROY), b = pool();
      const f = { observer: OBSERVER, scene: p.scene, story: p.story,
        health: c ? p.u16(c + 0x94) : 0, poolState: b ? p.u32(b + 0x18) >>> 0 : 0,
        healthCost: c ? p.u32(c + 0x3a0) >>> 0 : 0, baseline: c ? p.u32(c + 0x3a4) >>> 0 : 0,
        clearRequested: b ? p.u16(b + 0x1e) & 0xff : 0, lifetime: b ? p.u32(b + 0x24) >>> 0 : 0 };
      for (let i = 0; i < 16; i++) f[`bat${i}`] = b ? batState(b, i) : 0;
      return f;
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

    // The per-frame hook marks the first input poll that sees the pool started, the first
    // that sees a struck bat and the first that sees the clear requested. Reviews are
    // restored on a rewind, so a sample from a discarded trial is taken again.
    const base = p.reviews.length;
    const marks = [() => poolState() === 1, struck, () => clearRequested() === 1];
    let pending = null;
    p.onSample = () => {
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const n = p.reviews.length - base;
      if (n < marks.length && marks[n]()) pending = { f: fields(), tick: p.tick, frame: p.frame };
    };
    p.beginFight('Count');
    const winding = q => /FlashWindup/.test(theCount(q)?.tell ?? '');
    p.caption('Keep clear until the Count turns into bats');
    yield* lookaheadFight(p, { target: theCount, done: q => !theCount(q) || poolState() === 1, frames: 6000,
      gunReady: () => false, horizon: 100, unavoidable: winding });
    if (poolState() !== 1) return false;
    log('bats out');
    p.caption('Strike the bats as they pass');
    const damage = () => p.summary().rooms.reduce((t, r) => t + r.damage, 0);
    const batEnd = p.frame + 2400;
    let hits = 0;
    while (p.frame < batEnd && theCount(p) && poolState() === 1 && !clearRequested()) {
      const flying = bats().filter(b => b.state >= 1 && b.state <= 4)
        .map(b => ({ ...b, d: Math.hypot(b.x - p.position.x, b.z - p.position.z) }))
        .sort((a, b) => a.d - b.d);
      let pick = null;
      if (flying.length && flying[0].d < 400) {
        for (const delay of [0, 4, 8, 12]) {
          p.checkpoint('swing');
          const before = damage();
          let hit = false;
          yield* p.wait(delay);
          const b = bats()[flying[0].i];
          const key = toward(p.position, b);
          if (key) yield* p.hold(key, 1);
          yield* p.hold('b', 2);
          for (let k = 0; k < 24 && !hit; k++) { yield* p.wait(1); hit = struck(); }
          yield* p.wait(12);
          const ok = hit && damage() === before;
          p.rewind('swing');
          if (ok) { pick = { delay, i: flying[0].i }; break; }
        }
      }
      if (pick) {
        yield* p.wait(pick.delay);
        const key = toward(p.position, bats()[pick.i]);
        if (key) yield* p.hold(key, 1);
        yield* p.hold('b', 2);
        yield* p.wait(36);
        hits++;
        log('hit', JSON.stringify(pick), 'clear', clearRequested());
        continue;
      }
      yield* lookaheadFight(p, { target: () => null, done: q => !theCount(q) || poolState() !== 1, frames: 8, horizon: 100 });
    }
    log('strikes', hits, 'clear', clearRequested(), p.reviews.length - base);
    if (p.reviews.length < base + 3) {
      yield* p.until(() => p.reviews.length >= base + 3, 30);
      if (p.reviews.length < base + 3) return false;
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

import { lookaheadFight } from '../tactics/lookahead.mjs';
import { toward } from '../pilot.mjs';

// Bank 0046 (scene 4915, story 144) on the unchanged battery: the interior Nidhoggr duel, but
// Django lets the first grid attack raise its minions, strikes the burst they raise, cuts the
// minions down until it breaks, then turns Black Django and bites.
// * NidhoggrDuel_UpdateCollidersAndPalette: while more minions are active than
//   contactCountLimit (2) the burst (NidhoggrDuelBurst) is up, the boss's flags carry 4 (damage
//   collider closed) and lose 0x40. A sword swing into the burst's collider runs
//   NidhoggrDuelBurst_OnContact (contactTimer 18, its flicker). When the minions fall to the
//   limit the burst drops: NidhoggrDuelBurst_Update spawns eight ImpactFragment_Spawn pieces
//   (frames from NidhoggrDuelBurst_RandomParticleFrame) that ImpactFragment_Update moves and
//   ends after 10-17 frames.
// * Dark Fang takes hold of a scene actor only while its target entry is enabled, which
//   SceneActors_UpdateEffects ties to the actor's flag 0x40 (Player_FindNearestVisibleTarget,
//   Player_UpdateGrabMotion phase 1). With the burst down the boss carries 0x40 again until
//   the next grid attack's minions appear, long enough for the 60-frame trance and a bite:
//   SceneActors_ApplyDamage -> NidhoggrDuel_OnDamage kind 0 (reaction action 0, state 5
//   NidhoggrDuel_UpdateDamageHold), and at the release kind 2 (reaction action 1, state 6
//   NidhoggrDuel_UpdateDamageRecovery).
// * The lookahead keeps Django clear throughout; the burst strike and the trance and bite are
//   each a trial played only when it works with no damage.
// Reviewed: observer nidhoggr-burst-v1 at the start, at the first input poll that sees the
// burst up, the burst struck, the burst down (pieces live), the pieces gone, the boss in state
// 5 and in state 6 (all from the per-frame hook), and 40 frames after he recovers.
const OBSERVER = 'nidhoggr-burst-v1';
const BOSS = 0x0200de24;
const TASK = n => 0x03005280 + n * 8;
const DUEL_DESTROY = 0x0802bf88, BURST_DESTROY = 0x0804822c, MINIONS_DESTROY = 0x080465cc;
const SPRITES_DESTROY = 0x08019a78;

export default {
  id: 'nidhoggr-duel-burst-bite',
  title: 'Nidhoggr - interior duel: the burst broken, then a Dark Fang bite',
  save: 'build/saves/0046.sav',
  rawBattery: true,
  *play(p) {
    const log = (...a) => process.env.PILOT_LOG && console.log(p.frame, p.life, ...a);
    // As the observer reads them: the first live task of the list with the destroy callback.
    const task = (list, destroy) => {
      for (let t = p.u32(TASK(list)), n = 0; t && n < 1024; t = p.u32(t + 4), n++)
        if (!(p.u16(t + 0x12) & 1) && ((p.u32(t + 0xc) & ~1) >>> 0) === destroy) return t;
      return 0;
    };
    const u8 = (a, o) => (p.u16((a + o) & ~1) >> (((a + o) & 1) * 8)) & 0xff;
    const fields = () => {
      const d = task(8, DUEL_DESTROY), b = task(8, BURST_DESTROY), m = task(8, MINIONS_DESTROY);
      const s = task(10, SPRITES_DESTROY);
      const f = { observer: OBSERVER, scene: p.scene, story: p.story,
        health: d ? p.u16(d + 0x94) : 0, flags: d ? p.u32(d + 0x9c) >>> 0 : 0,
        requested: d ? u8(d, 0xaa) : 0, state: d ? u8(d, 0xab) : 0, active: d ? u8(d, 0xac) : 0,
        action: d ? u8(d, 0xae) : 0, burst: b ? u8(b, 0x18) : 0, contactTimer: b ? u8(b, 0x1a) : 0,
        minions: m ? p.u32(m + 0x2c) >>> 0 : 0 };
      for (let i = 0; i < 8; i++) f[`piece${i}`] = s ? u8(s, 0x18 + 0xb0 * i + 4) : 0;
      f.randomIndex = p.u16(0x03005308);
      return f;
    };
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      return f;
    }
    const me = () => p.observe().player;
    const boss = () => p.observe().enemies.find(e => e.id === BOSS && e.form === 'interior');
    const minionList = () => {
      const pool = task(8, MINIONS_DESTROY);
      if (!pool) return [];
      return Array.from({ length: 8 }, (_, i) => p.read(pool + 52 + i * 280, 'struct ContactSequenceActor'))
        .filter(a => a.active && a.state === 2).map(a => ({ x: a.position.x, z: a.position.z }));
    };
    const nearestMinion = () => minionList().map(a => ({ ...a, d: Math.hypot(a.x - p.position.x, a.z - p.position.z) }))
      .sort((a, b) => a.d - b.d)[0] ?? null;
    const damage = () => p.summary().rooms.reduce((t, r) => t + r.damage, 0);

    yield* p.continueSave();
    yield* p.wait(30);
    if (p.scene !== 4915 || p.story !== 144 || p.life !== 320 || boss()?.life !== 1198) return false;
    p.beginSegment();
    yield* sample();
    // The per-frame hook marks the first input poll that sees each step. Reviews are restored
    // on a rewind, so a sample from a discarded trial is taken again.
    const base = p.reviews.length;
    const pieces = f => [0, 1, 2, 3, 4, 5, 6, 7].some(i => f[`piece${i}`]);
    const marks = [
      f => f.burst === 1,
      f => f.contactTimer > 0,
      f => f.burst === 0 && pieces(f),
      f => f.burst === 0 && !pieces(f),
      f => f.state === 5,
      f => f.state === 6,
    ];
    let pending = null;
    p.onSample = () => {
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const n = p.reviews.length - base, f = fields();
      if (n < marks.length && marks[n](f)) pending = { f, tick: p.tick, frame: p.frame };
    };
    const reached = n => p.reviews.length - base >= n;
    p.beginFight('Nidhoggr interior duel');
    if (!(yield* p.selectAbility(2))) return false;
    p.caption('Close in, then keep clear while the first grid attack raises its minions');
    const approach = yield* p.act('walk', { x: 2944, z: 2990, frames: 90, tolerance: 16 });
    if (!approach.ok) return false;
    yield* lookaheadFight(p, { target: () => null, done: () => reached(1), frames: 400, horizon: 60 });
    if (!reached(1)) return false;
    log('burst up');
    p.caption('Strike the burst');
    const strikeEnd = p.frame + 900;
    while (!reached(2) && p.frame < strikeEnd) {
      // Trial: walk toward him 0-32 frames, then swing; play the first that meets the burst
      // with no damage.
      let pick = null;
      for (const walk of [0, 8, 16, 24, 32]) {
        p.checkpoint('burst');
        const before = damage();
        const b = boss();
        const key = b && toward(p.position, b);
        if (walk && key) yield* p.hold(key, walk);
        const face = boss() && toward(p.position, boss());
        if (face) yield* p.hold(face, 1);
        yield* p.hold('b', 2);
        yield* p.wait(40);
        const ok = reached(2) && damage() === before;
        p.rewind('burst');
        if (ok) { pick = { walk, key, face }; break; }
      }
      if (pick) {
        if (pick.walk && pick.key) yield* p.hold(pick.key, pick.walk);
        if (pick.face) yield* p.hold(pick.face, 1);
        yield* p.hold('b', 2);
        yield* p.until(() => reached(2), 40);
        break;
      }
      yield* lookaheadFight(p, { target: () => null, done: () => false, frames: 8, horizon: 60 });
    }
    if (!reached(2)) return false;
    log('burst struck');
    const burstUp = () => fields().burst === 1;
    let bit = false;
    // Each cycle: cut the minions down until the burst breaks, then trial the trance and a
    // bite after 0-12 frames; while none takes hold with no damage, keep clear 8 frames and
    // try again, until the next grid attack raises the burst (then cut again).
    for (let cycle = 0; cycle < 4 && !bit; cycle++) {
      p.caption('Cut the minions down until the burst breaks');
      yield* lookaheadFight(p, { target: nearestMinion, done: () => !burstUp(), frames: 2400, horizon: 60,
        effect: () => minionList().length, seek: { after: 8, frames: [8, 16, 24, 32, 48] } });
      if (burstUp()) return false;
      if (!reached(3)) yield* p.until(() => reached(3), 10);
      if (!reached(3)) return false;
      log('burst down', cycle);
      p.caption('Black Django, then Dark Fang while he is open');
      for (let round = 0; round < 40 && !bit && !burstUp(); round++) {
        let pick = null;
        for (const delay of [0, 4, 8, 12]) {
          p.checkpoint('bite');
          const before = damage();
          yield* p.wait(delay);
          yield* p.hold('l', 2);
          yield* p.until(() => me()?.actionMode === 1, 120);
          yield* p.until(() => me()?.mode === 0, 60);
          const b = boss();
          const key = b && toward(p.position, b);
          if (key) yield* p.hold(key, 1);
          yield* p.hold('b', 2);
          yield* p.until(() => fields().state === 6, 120);
          const ok = fields().state === 6 && damage() === before;
          p.rewind('bite');
          if (ok) { pick = { delay, key }; break; }
        }
        if (pick) {
          yield* p.wait(pick.delay);
          yield* p.hold('l', 2);
          yield* p.until(() => me()?.actionMode === 1, 120);
          yield* p.until(() => me()?.mode === 0, 60);
          if (pick.key) yield* p.hold(pick.key, 1);
          yield* p.hold('b', 2);
          yield* p.until(() => reached(6), 120);
          bit = true;
          break;
        }
        yield* lookaheadFight(p, { target: () => null, done: burstUp, frames: 8, horizon: 60 });
      }
    }
    if (!bit || !reached(6)) return false;
    log('bitten', boss()?.life);
    p.caption('He recovers from the bite');
    yield* lookaheadFight(p, { target: () => null, done: () => fields().state === 1, frames: 200, horizon: 60 });
    yield* lookaheadFight(p, { target: () => null, done: () => false, frames: 40, horizon: 60 });
    p.onSample = null;
    // The fight's objective here is the bite and the recovery (as vanargand-reflect's is its reflection).
    p.endFight(reached(6));
    const last = yield* sample();
    return last.health < 1198 && damage() === 0;
  },
};

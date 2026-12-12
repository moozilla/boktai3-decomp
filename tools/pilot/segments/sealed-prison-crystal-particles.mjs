import { waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0004 (story 23, scene 2799, before the Bronze Armor) on the unchanged battery. Proc 2801
// places a strike crystal (proc 1179: 95A8 StrikeCrystal_Create, id 0x68da at (896,896),
// health 20, count 2, amount 10). A sword hit takes its health to 0: StrikeCrystal_ReceiveHit
// refills it and spawns two life particles (EffectManager_SpawnParticlesAt, type 1, timer
// 600 + rand 100) in a slot of gEffectManager (0x02000040; slots +0x28, stride 0x148; particle
// state +8 + 0x50 i). In state 1 (EffectParticle_UpdateDriftAroundActor) a particle circles
// its origin; while the player's status bit 0x80 is set (the charge pose, held A:
// Player_UpdateUnflaggedResourceRecovery phase 3, no sunlight here) it enters state 2,
// EffectParticle_UpdateHomingWide, and flies to the player (state 4 on arrival). A particle
// whose timer runs out enters state 3, EffectParticle_UpdateDissipating, blinks for its
// lifetime and is freed (state 0; the slot is removed with its last particle).
// 1. Hit the crystal, step back and hold A: both particles home in and restore life.
// 2. Hit it again and walk away: the two particles drift until their timers run out and
//    dissipate.
// 3. A third strike: the new pair takes the freed slot 0.
// Reviewed: observer homing-effect-v1 (slots 0 and 1: active, count, states of particles 0
// and 1).
const OBSERVER = 'homing-effect-v1';
const MANAGER = 0x02000040;

export default {
  id: 'sealed-prison-crystal-particles',
  title: 'Sealed Prison - strike crystal life particles drawn in by the charge pose, then left to fade',
  save: 'build/saves/0004.sav',
  rawBattery: true,
  // The two life particles of the first strike reach Django (+2 life: a pickup, not an item).
  policy: { lifeGainEvents: { pickup: 1 }, lifeGainLife: { pickup: 10 } },
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 80)) || p.scene !== 2799) return false;
    p.beginSegment();
    const g = p.lib.session.g;
    const player = () => g.$.gPlayers[0];
    const at = off => { const m = p.u32(MANAGER); return m ? p.u16(m + (off & ~1)) >> (8 * (off & 1)) & 0xff : 0; };
    const slot = i => ({ active: at(0x28 + 0x148 * i), count: at(0x29 + 0x148 * i),
      state0: at(0x30 + 0x148 * i), state1: at(0x80 + 0x148 * i) });
    const fields = () => {
      const a = slot(0), b = slot(1);
      return { observer: OBSERVER, scene: p.scene, active0: a.active, count0: a.count, state00: a.state0,
        state01: a.state1, active1: b.active, count1: b.count, state10: b.state0, state11: b.state1 };
    };
    function* sample(keys = 0) {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.hold(keys, 1);
      p.review('observer', f);
      return f;
    }
    const states = () => [slot(0), slot(1)].flatMap(s => s.active ? [s.state0, s.state1] : []);
    yield* sample();
    p.caption('Strike the crystal');
    let r = yield* p.lib.hitAt(3, 3, { hits: 3, done: () => slot(0).active });
    if (!r.done) return false;
    yield* p.walkTo(896, 1408, { frames: 120 });
    p.caption('Hold A: the charge pose draws the particles in');
    let seen2 = false;
    for (let i = 0; i < 240; i++) {
      yield* p.hold('a', 1);
      if (states().includes(2) && !seen2) { seen2 = true; yield* sample('a'); }
      if (seen2 && !slot(0).active) break;
    }
    if (!seen2 || player().tetherMode !== 7) return false;
    yield* p.wait(30);
    yield* sample();
    p.caption('Strike the crystal again and walk away');
    r = yield* p.lib.hitAt(3, 3, { hits: 3, done: () => slot(0).active || slot(1).active });
    if (!r.done) return false;
    yield* p.walkTo(896, 1408, { frames: 120 });
    let seen3 = false;
    for (let i = 0; i < 900; i++) {
      yield* p.wait(1);
      if (states().includes(3) && !seen3) { seen3 = true; yield* sample(); }
      if (seen3 && !slot(0).active && !slot(1).active) break;
    }
    if (!seen3) return false;
    yield* p.wait(20);
    yield* sample();
    // Close on a third strike: a fresh pair takes the freed slot 0 (the closing state must
    // differ from the one at load, where no slot is active).
    p.caption('A third strike: the freed slot takes the new pair');
    r = yield* p.lib.hitAt(3, 3, { hits: 3, done: () => slot(0).active || slot(1).active });
    if (!r.done) return false;
    yield* p.wait(10);
    const last = yield* sample();
    return last.active0 === 1 && last.count0 === 2 && !last.active1;
  },
};

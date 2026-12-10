import { toward } from '../pilot.mjs';

// Bank 0034 (story 114, scene 4025, White Forest coffin checkpoint) on the unchanged battery,
// with the title's sensor calibration. West through CD23 to 4031, north through its CD23 to the
// ice room 4036 (slid across as in white-forest-carmilla-blend) and through CD24 to 4061, whose
// script (slot 4062, proc_1167 0x52cd 1536 1792 0 1) places one puddle (RepeatedEffect, key
// 1DBE) at (1664,1920) with behaviorFlags 1: sunlight cannot raise it, but darkness lowers it.
// * In the dark (sun level 0) RepeatedEffect_TickNeutral counts balance down one a frame; at
//   -301 it starts RepeatedEffect_TickLowerTransition (state 1; sprite frames 3, 4, then 5 at
//   stateFrame 16), which hands over to RepeatedEffect_TickLowerState.
// * Then the sun is raised (setSun(64), level 10): TickLowerState counts balance up while the
//   level is nonzero and at 300 starts RepeatedEffect_TickLowerRecovery (state 0; frames 4, 3,
//   then 2 and TickNeutral at stateFrame 16). In TickNeutral the level above 7 with
//   behaviorFlags 1 holds balance at 0.
// Probes: tools/pilot/probes/replay-scan.mjs (the puddle on carmilla-blend's route),
// tools/pilot/probes/puddles.mjs.
// Reviewed: observer puddle-v1 at the segment start, on arrival in 4061, during the lower
// transition (stateFrame 8), in the lower state, during the recovery (stateFrame 8), after it
// and at the close.
const OBSERVER = 'puddle-v1';
const MANAGER = 0x02000110, ENTRY = MANAGER;
const DIRS = { n: [0, -1], s: [0, 1], w: [-1, 0], e: [1, 0] };

export function* slide(p, d, tap) {
  const pos = p.position;
  yield* p.hold(toward(pos, { x: pos.x + DIRS[d][0] * 100, z: pos.z + DIRS[d][1] * 100 }), tap);
  let last = null, still = 0;
  for (let n = 0; n < 240 && still < 6 && p.position; n++) {
    yield* p.wait(1);
    const q = p.position;
    if (!q) break;
    still = last && q.x === last.x && q.z === last.z ? still + 1 : 0;
    last = { x: q.x, z: q.z };
  }
}

export default {
  id: 'white-forest-puddle-freeze-thaw',
  title: 'White Forest - a puddle freezes in the dark and thaws in the sun',
  save: 'build/saves/0034.sav',
  rawBattery: true,
  calibrateSensor: true,
  *play(p) {
    const s16 = v => (v << 16) >> 16;
    const fields = () => {
      const f = { observer: OBSERVER, scene: p.scene, story: p.story };
      const g = p.u32(0x02000710);
      f.sunLevel = g ? p.u16(g + 0x876) : 0;
      const m = p.u32(ENTRY);
      const e = m ? m + 0x1c : 0;
      f.state = e ? p.u16(e + 0xe4) & 0xff : 0;
      f.balance = e ? s16(p.u16(e + 0xf4)) : 0;
      f.stateFrame = e ? p.u16(e + 0xf6) : 0;
      f.spriteFrame = e ? p.u16(e + 0x10) : 0;
      const P = p.u32(0x02000580);
      f.playerX = P ? s16(p.u16(P + 0x30)) : 0;
      f.playerZ = P ? s16(p.u16(P + 0x34)) : 0;
      return f;
    };
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      return f;
    }
    yield* p.continueSave();
    if (p.scene !== 4025 || p.story !== 114) return false;
    p.beginSegment();
    const life = p.life;
    yield* sample();
    p.caption('West to 4031, north to the ice room');
    if (!(yield* p.navigate('CD23', { frames: 900, eventWait: 40 })).reached || p.scene !== 4031) return false;
    if (!(yield* p.navigate('CD23', { frames: 900, eventWait: 40 })).reached || p.scene !== 4036) return false;
    if (!(yield* p.until(() => p.position, 120))) return false;
    yield* p.wait(20);
    p.caption('Slide across the ice to the north door');
    if (!(yield* p.walkTo(1408, 2176, { tolerance: 8 }))) return false;
    for (const [d, tap] of [['n', 20], ['w', 4], ['n', 4], ['e', 20], ['n', 4], ['e', 4], ['n', 40]]) {
      yield* slide(p, d, tap);
      if (p.scene !== 4036) break;
    }
    if (!(yield* p.until(() => p.scene === 4061 && p.position, 300))) return false;
    yield* p.wait(20);
    const arrival = yield* sample();
    if (arrival.state !== 0 || arrival.sunLevel !== 0) return false;
    // Samples taken from the per-frame hook at the first poll that meets each mark.
    const marks = [
      f => f.state === 1 && f.stateFrame === 8,
      f => f.state === 1 && f.spriteFrame === 5 && f.stateFrame === 0 && f.balance === 0,
    ];
    const watch = list => {
      let pending = null;
      const base = p.reviews.length;
      p.onSample = () => {
        if (pending && p.frame <= pending.frame) pending = null;
        if (pending) {
          if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
          return;
        }
        const k = p.reviews.length - base, f = fields();
        if (k < list.length && list[k](f)) pending = { f, tick: p.tick, frame: p.frame };
      };
      return () => p.reviews.length - base >= list.length;
    };
    p.caption('Wait in the dark: the puddle freezes');
    let done = watch(marks);
    if (!(yield* p.until(done, 600))) return false;
    p.onSample = null;
    yield* p.wait(30);
    p.caption('The sun comes out: the ice thaws');
    p.setSun(64);
    done = watch([
      f => f.state === 1 && f.sunLevel > 0 && f.balance >= 100,
      f => f.state === 0 && f.spriteFrame !== 5 && f.stateFrame === 8,
      f => f.state === 0 && f.spriteFrame === 2 && f.stateFrame === 0 && f.balance === 0,
    ]);
    if (!(yield* p.until(done, 900))) return false;
    p.onSample = null;
    yield* p.wait(60);
    const last = yield* sample();
    return last.scene === 4061 && last.state === 0 && last.spriteFrame === 2 && p.life === life;
  },
};

import fs from 'node:fs';

// Bank 0024 (scene 3472, story 84) on the unchanged battery: the committed ordinary recipe
// pilot-ancient-tree-coffin's controller movie, replayed as recorded up to poll 3283, where
// the coffin, left alone on the west landing of 3478 while Django rests his grip, has just gone
// from recovery (state 2) into state 4. That recipe takes it up again 26 polls later; here
// Django waits instead.
// * TetherActor_SelectInteractionState picks state 4 (TetherActor_UpdateWanderingState) when
//   TetherActor_TestInteractionPath finds no route to the coffin's interaction target. In
//   state 4 the coffin glows (glowMode 1), turns at roamFrame 90 (heading + 7-9 or, after a
//   blocked step, + 2-6) and from roamFrame 91 walks 3 a frame along its heading while
//   TetherActor_TestStepDelta allows it; at roamFrame 120 it chooses again.
// Reviewed: observer coffin-wander-v1 at the segment start, at the first input poll with
// state 4 and roamFrame past 90 having moved, at the first poll after it chose again
// (roamFrame back below 30), and at the close.
const OBSERVER = 'coffin-wander-v1';
const COFFIN = 0x02000488;
const movie = JSON.parse(fs.readFileSync(new URL('../../portcov/recipes/pilot-ancient-tree-coffin.json', import.meta.url)));

export default {
  id: 'ancient-tree-coffin-wander',
  title: 'Ancient Tree - the coffin left to wander',
  save: 'build/saves/0024.sav',
  rawBattery: true,
  *play(p) {
    const u8 = a => (p.u16(a & ~1) >> ((a & 1) * 8)) & 0xff;
    const s16 = v => (v << 16) >> 16;
    const fields = () => {
      const c = p.u32(COFFIN);
      return { observer: OBSERVER, scene: p.scene, story: p.story,
        state: c ? u8(c + 0x255) : 0, heading: c ? u8(c + 0x260) : 0,
        x: c ? s16(p.u16(c + 0x50)) : 0, z: c ? s16(p.u16(c + 0x54)) : 0,
        glowMode: c ? p.u16(c + 0x38a) : 0, roamFrame: c ? p.u16(c + 0x420) : 0,
        turnAfterBlock: c ? p.u16(c + 0x422) : 0 };
    };
    const START = 3283;
    let poll = 0;
    for (const [mask, count] of movie.keyRuns) {
      const n = Math.min(count, START - poll);
      if (n > 0) yield* p.hold(mask, n);
      poll += n;
      if (poll >= START) break;
    }
    const first = fields();
    if (p.scene !== 3478 || p.story !== 84 || first.state !== 4) return false;
    p.beginSegment();
    p.caption('Leave the coffin alone and watch it wander');
    const marks = [
      () => true,
      f => f.state === 4 && f.roamFrame > 95 && (f.x !== first.x || f.z !== first.z),
      f => f.state !== 4 || f.roamFrame < 30,
    ];
    let pending = null;
    const base = p.reviews.length;
    p.onSample = () => {
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const k = p.reviews.length - base, f = fields();
      if (k < marks.length && marks[k](f)) pending = { f, tick: p.tick, frame: p.frame };
    };
    yield* p.until(() => p.reviews.length - base >= marks.length, 400);
    p.onSample = null;
    if (p.reviews.length - base < marks.length) return false;
    yield* p.wait(20);
    const f = fields(), tick = p.tick;
    for (let k = 0; k < 10 && p.tick <= tick; k++) yield* p.wait(1);
    p.review('observer', f);
    p.caption('It wandered off the landing on its own');
    return true;
  },
};

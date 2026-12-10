import { ivies, nearestIvy, takeControl } from '../tactics/ivy.mjs';
import { readObserver } from '../observer_read.mjs';

// Bank 0019 (Ancient Tree 3363, story 66) on the unchanged battery, one take:
// * 3363 -> 3373 (up the root) -> CD23 -> 3377, ancient-tree-ivy's route.
// * Django walks to the cell beside the nearest of 3377's three Ivies and stands. Its
//   SceneActorControl_WaitForTarget sees him adjacent for 30 frames and switches to
//   Ivy_UpdateGrabAttack; the vine catches him (Ivy_UpdateHold, capture flag 2): every 10
//   frames (the Ivy's interval, +0x63e) it drains 3 life and places him at the vine's frame
//   offset (Ivy_GetAnimationStatus picks his held animation each frame).
// * He struggles: the D-pad turned round (up, right, down, left, one frame each) advances his
//   facing-change counter (+0x4f4); when it has moved more than the Ivy's limit (+0x63d, 6)
//   since the hold began, the next interval check puts him down on the vine's cell and the
//   Ivy returns to Ivy_UpdateActiveState. Three drains, 9 life.
// * He walks back to where he came in and waits out of reach.
// A hold waited out instead lasts 180 frames (19 drains, 57 life, against a budget of 19 of
// 160) before Ivy_WaitThenBeginRelease / Ivy_BeginRelease / Ivy_WaitThenResumeActive: out of
// reach for an ordinary recipe at this checkpoint (notes/play26_2026-12-10.md).
// Probe: tools/pilot/probes/ivy-grab.mjs (MASH=40 TAP=1 GAP=0 ROT=1).
// Reviewed: observer ancient-tree-ivy-grab-v1 at the start, in 3377, at every change of an Ivy's
// control kind, capture flags or health, of Django's life or struggle counter (and every 30
// polls) from the approach to the end, and at the close.
const OBSERVER = 'ancient-tree-ivy-grab-v1';

export default {
  id: 'ancient-tree-ivy-grab',
  title: 'Ancient Tree - caught by an Ivy, struggle free',
  save: 'build/saves/0019.sav',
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
    let pending = null, watching = false;
    const key = f => [0, 1, 2].map(n => [f[`a${n}Control`], f[`a${n}Capture`], f[`a${n}Health`]].join()).join() +
      `|${f.life}|${f.struggle}|${f.animation}`;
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
    yield* p.continueSave();
    if (!(yield* takeControl(p, q => q.scene === 3363))) return false;
    if (p.story !== 66 || p.life !== 160) return false;
    p.beginSegment();
    yield* sample();
    p.caption('Up the root to the first hall');
    yield* p.walkTo(1664, 1400, { frames: 400 });
    if (!(yield* takeControl(p, q => q.scene === 3373))) return false;
    p.caption('Past the Golems to the Ivy room');
    const route = yield* p.navigate('CD23', { frames: 1500, eventWait: 40 });
    if (!route.reached || !(yield* takeControl(p, q => q.scene === 3377 && ivies(q).length === 3))) return false;
    yield* sample();
    const home = { x: p.position.x, z: p.position.z };
    const held = () => ivies(p).some(e => /UpdateHold/.test(e.tell ?? ''));
    watching = true;
    p.beginFight('Ivy grab');
    p.caption('Stand beside an Ivy');
    const ivy = nearestIvy(p);
    yield* p.navigate([ivy.x + 256, ivy.z], { frames: 600, tolerance: 64 });
    for (let i = 0; i < 300 && !held(); i++) yield* p.wait(1);
    if (!held()) return false;
    p.caption('Caught: struggle free');
    const dirs = ['up', 'right', 'down', 'left'];
    for (let k = 0; k < 120 && held(); k++) yield* p.tap(dirs[k % 4], 1);
    if (held()) return false;
    p.caption('Back out of reach');
    yield* p.walkTo(home.x, home.z, { frames: 300, tolerance: 64 });
    yield* p.wait(120);
    p.endFight(true);
    watching = false;
    yield* p.wait(10);
    yield* sample();
    log('life', p.life);
    return p.scene === 3377 && !held();
  },
};

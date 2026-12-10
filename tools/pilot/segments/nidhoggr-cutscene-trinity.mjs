import { readObserver } from '../observer_read.mjs';
import { guardedNavigate } from '../story.mjs';

// Bank 0044 (the ship, 4855, story 139) on the unchanged battery, one take:
// * 4855's CD23 (past the octopuses, guarded walk), 4859's CD23, then in 4868 the key trigger at
//   (1920, 2688) (proc_1158 -> KeyTrigger_Create: A within 384 while facing it) sends Django to
//   the deck, 4906.
// * Cutscene 85 (proc_4314) casts the cutscene Nidhoggr (proc_1686: chara 24E1,
//   Nidhoggr_CreateCutscene) and takes Trinity. Django presses A at each message.
// * At its end the scene resets (every task is killed, story 143): the cutscene Nidhoggr's destroy
//   (Nidhoggr_DestroyCutscene -> Nidhoggr_Destroy -> Nidhoggr_DestroyParts) unlinks its 26 part
//   rows from the sprite render list, and the deck Nidhoggr is created.
// Probes: tools/pilot/probes/nidhoggr-cutscene-route.mjs, ram-dump.mjs, ram-diff.py.
// Reviewed: observer nidhoggr-cutscene-v1 at the start, from 4906 on at every change of the
// scene, story, either Nidhoggr's task, mode or state, the sprite list heads, the target list or
// the collider manager (and every 60 polls), and at the close.
const OBSERVER = 'nidhoggr-cutscene-v1';

export default {
  id: 'nidhoggr-cutscene-trinity',
  title: 'The ship - Trinity and the cutscene Nidhoggr (cutscene 85)',
  save: 'build/saves/0044.sav',
  rawBattery: true,
  *play(p) {
    const log = (...a) => process.env.PILOT_LOG && console.log(p.frame, p.tick, p.scene, p.story, ...a);
    const fields = () => readObserver(p, OBSERVER);
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      log('sample', JSON.stringify(f));
    }
    let pending = null, watching = false;
    const key = f => [f.scene, f.story, f.cutsceneCount, f.cutsceneMode, f.cutsceneState, f.deckMode,
      f.spriteHead0, f.spriteHead1, f.linkFirst, f.colliders].join();
    p.onSample = () => {
      if (!watching) return;
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const f = fields(), last = p.reviews[p.reviews.length - 1];
      if (!last || key(f) !== key(last) || p.tick - last.tick >= 60) pending = { f, tick: p.tick, frame: p.frame };
    };
    yield* p.continueSave();
    yield* p.wait(30);
    if (p.scene !== 4855 || p.story !== 139 || p.life !== 320) return false;
    p.beginSegment();
    yield* sample();
    for (const [scene, caption] of [[4855, 'Past the octopuses to the stairs'], [4859, 'Down to the lower hold']]) {
      p.caption(caption);
      const end = p.frame + 3000;
      while (p.frame < end && p.scene === scene) {
        if (p.observe().dialogue.open) { yield* p.tap('a', 12); continue; }
        const route = yield* guardedNavigate(p, 'CD23', { frames: 600, eventWait: 40 });
        if (route.reached) break;
      }
      if (p.scene === scene) { log('stuck', scene); return false; }
      yield* p.wait(60);
    }
    if (p.scene !== 4868 || p.story !== 140) return false;
    p.caption('Up to the hatch and open it');
    if (!(yield* p.act('walk', { x: 1920, z: 2428, frames: 400, tolerance: 24 })).ok) { log('walk'); return false; }
    yield* p.hold('down+left', 2);
    yield* p.wait(10);
    watching = true;
    yield* p.tap('a', 12);
    p.caption('Trinity and the iron dragon');
    const end = p.frame + 6000;
    const deck = () => p.tasks().some(t => !t.dead && t.update === 'Nidhoggr_Update');
    while (p.frame < end && !(p.scene === 4906 && p.story === 143 && deck())) {
      if (p.observe().dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(2);
    }
    if (!deck()) { log('no deck'); return false; }
    yield* p.wait(90);
    watching = false;
    yield* sample();
    const score = p.summary();
    return p.life === 320 && !score.healingItems && score.rooms.every(room => !room.damage);
  },
};

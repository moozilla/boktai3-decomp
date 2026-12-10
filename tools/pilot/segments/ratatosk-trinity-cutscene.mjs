import { readObserver } from '../observer_read.mjs';

// Bank 0061 (Dark Castle 5994, story 167) on the unchanged battery, one take:
// * 5994's CD23 leads to 5934 entrance 57 while progress < 168 (stages.json); the entrance
//   script (5936 -> 5041 -> 5015) starts cutscene 107: Sabata, Trinity and Ratatosk.
// * The cutscene sends Ratatosk (cast proc_1687, a Ratatosk_Create actor in scripted mode 2) the
//   commands no other recipe plays: 38 (scripted state 8, SceneActor_UpdateState26Command ->
//   reaction 26), 40 (state 10, SceneActor_UpdateState28AndReturnCommand), 44 (state 18,
//   SceneActor_UpdateState32Command -> reaction 32), 45 (state 20, SceneActor_UpdateState34Command
//   -> reaction 34), 46 (state 19, SceneActor_UpdateState33Command -> reaction 33), 47
//   (Ratatosk_FireTrackingShot) and 48 (SceneActors_FireTrackingProjectileSpread), with 49 setting
//   the shot target (Ratatosk_DispatchSceneCommands).
// * Django presses A at each message; the cutscene ends back in 5994 at story 168.
// Probe: tools/pilot/probes/ratatosk-cutscene.mjs.
// Reviewed: observer ratatosk-cutscene-v1 at the start, at every change of Ratatosk's scripted
// state, reaction, completion flag or the projectile pool's used mask (and every 60 polls) from the
// door to the end of the cutscene, and at the close.
const OBSERVER = 'ratatosk-cutscene-v1';

export default {
  id: 'ratatosk-trinity-cutscene',
  title: 'Dark Castle - Ratatosk and Trinity (cutscene 107)',
  save: 'build/saves/0061.sav',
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
    const key = f => [f.scene, f.phase, f.animation, f.actionState, f.finished, f.shotsUsed, f.tetherMode, f.tetherPhase].join();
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
    if (p.scene !== 5994 || p.story !== 167) return false;
    p.beginSegment();
    yield* p.wait(30);
    yield* sample();
    p.caption('Through the north door of the hall');
    const route = yield* p.navigate('CD23', { frames: 2400, eventWait: 40 });
    if (p.scene !== 5934 && !route.reached) return false;
    watching = true;
    p.caption('Trinity and Ratatosk');
    const end = p.frame + 12000;
    while (p.frame < end && !(p.scene === 5994 && p.story === 168 && p.position)) {
      if (p.observe().dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(2);
    }
    watching = false;
    if (p.scene !== 5994 || p.story !== 168) return false;
    yield* p.wait(60);
    yield* sample();
    const score = p.summary();
    return p.life === 351 && !score.healingItems && score.rooms.every(room => !room.damage);
  },
};

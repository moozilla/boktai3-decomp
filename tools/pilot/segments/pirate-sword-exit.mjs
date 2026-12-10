import fs from 'node:fs';
import { untilControl, clearRoom } from '../story.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { toward } from '../pilot.mjs';
import { readObserver } from '../observer_read.mjs';

// Bank 0042 (Pirate Island 4729, story 131) on the unchanged battery: pilot-pirate-green-key-sword's
// pad input (the block puzzle, the green key in 4780, the way back, the key door, 4643) replayed
// until Django stands in 4649 (entrance 97), then a new fight and the way out:
// * 700 frames of dodging without attacking, closing in on the hilt on clear steps while it is
//   farther than 600: when the first spinning phase ends (ColorPulse_AlignTargetHeading) Django is
//   within 1000 units, so the Sword takes the near approach (ColorPulse_BeginNearApproach, then the
//   17-frame dash above Django, Ivy_UpdatePositionTransition) instead of resetting in place. (A
//   longer dodge, play24's 2,400 frames, costs 16-32 life here; the lunges are play24's.)
// * clearRoom on the hilt until it is beaten (defeat burst, the blades' flashing exit).
// * Out by CD22 to 4643: the scene change kills every task below persistence level 1
//   (SceneLifecycle_UpdateTask -> TaskSystem_KillBelowPersistenceLevel), so the Sword task, alive
//   at health 0 since the defeat, runs its destroy callback, Sword_DestroyTask.
// Probe: tools/pilot/probes/pirate-block-puzzle.mjs (PREFIX=pilot-pirate-green-key-sword
// PREFIX_SCENE=4649 OPS="evade:700:600 fight:6000 door:CD22").
// Reviewed: observer pirate-sword-exit-v1 on arrival, at every change of the Sword's update,
// transition, attack, phase action or a blade's update (and every 60 polls) through the fight and
// the exit, and in 4643.
const movie = JSON.parse(fs.readFileSync(new URL('../../portcov/recipes/pilot-pirate-green-key-sword.json', import.meta.url)));
const OBSERVER = 'pirate-sword-exit-v1';
const ROOM = 4649;

export default {
  id: 'pirate-sword-exit',
  title: 'Pirate Island - the Sword drawn close, beaten, and left behind',
  save: 'build/saves/0042.sav',
  rawBattery: true,
  *play(p) {
    const log = (...a) => process.env.PILOT_LOG && console.log(...a);
    for (const [mask, count] of movie.keyRuns) {
      yield* p.hold(mask, count);
      if (p.scene === ROOM && p.position) break;
    }
    if (p.scene !== ROOM) return false;
    const fields = () => readObserver(p, OBSERVER);
    function* sample() {
      const f = fields(), tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      log('sample', p.tick, JSON.stringify(f));
    }
    yield* untilControl(p, { limit: 600 });
    p.beginSegment();
    yield* sample();
    // A review at the first poll after a change of the Sword's update, transition, attack, phase
    // action, task count or a blade's update, or 60 polls after the last (onSample runs on trial
    // frames too; the pilot rewinds reviews with them).
    let pending = null, watching = true;
    const key = f => [f.scene, f.sword, f.swordUpdate, f.transition, f.attackUpdate, f.phaseUpdate,
      f.part0Update, f.part1Update, f.part2Update, f.part3Update].join();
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
    const hilt = q => q.observe().enemies.find(e => e.kind === 'Sword');
    p.caption('The Sword: dodge, staying close to the hilt');
    p.beginFight('Sword');
    yield* lookaheadFight(p, { target: () => null, done: () => false, frames: 700, horizon: 50,
      approach: q => { const h = hilt(q); return h && q.position && Math.hypot(h.x - q.position.x, h.z - q.position.z) > 600 ? toward(q.position, h) : null; } });
    p.caption('The Sword: strike the hilt');
    const won = yield* clearRoom(p, { frames: 6000, name: false });
    p.endFight(won);
    yield* p.wait(300);
    yield* untilControl(p, { limit: 1200 });
    p.caption('Out to 4643');
    for (let n = 0; n < 3 && p.scene === ROOM; n++) yield* p.navigate('CD22', { frames: 2400, eventWait: 40 });
    yield* untilControl(p, { limit: 600 });
    yield* p.wait(30);
    watching = false;
    yield* sample();
    const last = fields();
    return won && p.scene === 4643 && last.sword === 0 && Boolean(last.bossFlags & 0x10);
  },
};

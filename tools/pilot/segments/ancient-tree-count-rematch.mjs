import { untilControl } from '../story.mjs';
import { defeatCount, theCount } from '../tactics/count.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';

// Bank 0026 (story 86, scene 6211 "Before Count") on the unchanged battery, through the
// Count's two fights in 6231 to his defeat cutscene (story 92).
// * 6211: at story 86 the door boxes CD22/CD23 are traps (proc slot 6212) that start
//   cutscene 38, which sets story 87 and moves to 6231.
// * Story 87, the first half (proc slot 6226 places the Count; slot 6231 checks every 6
//   frames after 780 whether life < max / 5, then makes Django kneel): the story lets
//   Django only lose. He stands still; the Count's charge shots and his flash windup's
//   bat layer take him to the threshold. That fight is begun with `storyLoss`
//   'count-first-half' (tools/pilot/standards.mjs storyLossFights: the evidence and a
//   per-frame guard that he cannot be damaged): its damage is reported outside the budgets.
// * Cutscene 39 (story 88 -> 89, Sol Trance learned) and cutscene 40 (story 89 -> 90),
//   whose step 4 sends the Count kind-4 command 21: SceneActors_DispatchCommands maps it
//   to phase 13 of the passive mode, SceneActorState_Hold (animation 0x22).
// * Story 90, the rematch ("Count ~last stage~"): Django first only keeps clear (the
//   lookahead with no attack, EVADE frames) while the Count runs through his step table
//   (charge shots, lunges, the impact hazard and its finish and release), then the
//   lifeless-town Count tactics with the Sol Trance Django (tactics/count.mjs). His defeat (story 91) starts cutscene 41:
//   step 1 sends command 10 (phase 8, SceneActorState_AdvanceToState23, animation 0x23)
//   and step 4 command 18 (phase 20, SceneActorState_PlayAnimation37ThenResume,
//   animation 0x25); it ends with story 92.
// Reviewed: observer count-action-v1 at the start, on arrival in 6231, at the first input
// poll that sees each of the three animations and 10 frames later (taken from the per-frame
// hook, as in white-forest-carmilla-blend), and after cutscene 41.
const OBSERVER = 'count-action-v1';
// SCRIPT_LOCALS holds the pointer to the script locals (the cutscene step is at +0x119).
const TASK_LIST8 = 0x03005280 + 8 * 8, COUNT_DESTROY = 0x08028f48, SCRIPT_LOCALS = 0x02000700;
const ANIMATIONS = [0x22, 0x23, 0x25];
const EVADE = 3300;

function countTask(p) {
  for (let t = p.u32(TASK_LIST8), n = 0; t && n < 1024; t = p.u32(t + 4), n++)
    if (!(p.u16(t + 0x12) & 1) && ((p.u32(t + 0xc) & ~1) >>> 0) === COUNT_DESTROY) return t;
  return 0;
}

export default {
  id: 'ancient-tree-count-rematch',
  title: 'Ancient Tree - the Count wins, then Sol Trance Django beats him',
  save: 'build/saves/0026.sav',
  rawBattery: true,
  *play(p) {
    const fields = () => {
      const t = countTask(p);
      const at = (offset, size) => t ? (size === 4 ? p.u32(t + offset) : p.u16(t + offset)) : 0;
      return { observer: OBSERVER, scene: p.scene, story: p.story, cutsceneStep: p.u16(p.u32(SCRIPT_LOCALS) + 0x118) >> 8,
        health: at(0x94), animation: at(0xaa) & 0xff, mode: at(0xac) & 0xff, index: at(0xac) >> 8,
        phase: at(0xae) & 0xff, timer: at(0xc4, 4), sequence: at(0xb8) };
    };
    function* sample() {
      const f = fields();
      const tick = p.tick;
      for (let n = 0; n < 10 && p.tick <= tick; n++) yield* p.wait(1);
      p.review('observer', f);
      return f;
    }
    yield* p.continueSave();
    if (!(yield* untilControl(p, { quiet: 30 })) || p.scene !== 6211 || p.story !== 86) return false;
    p.beginSegment();
    yield* sample();
    p.caption('Ancient Tree: north into the Count\'s hall');
    const r = yield* p.navigate('CD22');
    if (!r.reached || !(yield* untilControl(p, { ready: q => q.scene === 6231 && theCount(q), quiet: 30 }))) return false;
    if (p.story !== 87) return false;
    yield* sample();

    // The three phase handlers run inside cutscenes: the hook marks the first input poll
    // that sees each animation with the Count in the passive mode's phase that sets it, and
    // a poll 10 frames later, when the state the animation requests (SpecialPose,
    // AnchoredReaction, BlinkReaction) has started its sprite sequence.
    // Reviews are restored on a rewind, so a sample from a discarded trial is taken again.
    const base = p.reviews.length;
    let pending = null;
    p.onSample = () => {
      if (pending && p.frame <= pending.frame) pending = null;
      if (pending) {
        if (p.tick > pending.tick) { p.review('observer', pending.f); pending = null; }
        return;
      }
      const n = p.reviews.length - base;
      const f = fields();
      if (n % 2 === 0 ? n < 2 * ANIMATIONS.length && f.animation === ANIMATIONS[n / 2] && f.mode === 2
        : p.frame >= p.reviews[base + n - 1].frame + 10)
        pending = { f, tick: p.tick, frame: p.frame };
    };

    p.beginFight('Count, first half (the story\'s loss)', { storyLoss: 'count-first-half' });
    p.caption('The first half: the story lets the Count win');
    yield* p.until(() => p.story >= 88, 3000);
    p.endFight(p.story >= 88);
    if (p.story < 88 || !p.life) return false;

    p.caption('Sol Trance');
    if (!(yield* untilControl(p, { ready: q => q.story >= 90 && theCount(q), quiet: 30, limit: 20000 }))) return false;
    if (p.reviews.length !== base + 2) return false;
    p.beginFight('Count');
    p.caption('The rematch: watch his attacks first');
    const winding = q => /FlashWindup/.test(theCount(q)?.tell ?? '');
    yield* lookaheadFight(p, { target: theCount, done: q => !theCount(q), frames: EVADE, gunReady: () => false,
      horizon: 100, unavoidable: winding });
    p.caption('The rematch: stay out of reach when he recoils');
    const won = yield* defeatCount(p, 4000);
    p.endFight(won);
    if (!won) return false;
    p.caption('The Count is beaten');
    // Through cutscene 41 (dialogue only) until it sets story 92.
    for (let n = 0; n < 2000 && p.story < 92; n++) {
      if (p.observe().dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(8);
    }
    if (p.story < 92) return false;
    p.onSample = null;
    if (p.reviews.length !== base + 6) return false;
    yield* p.wait(30);
    const last = yield* sample();
    const score = p.summary();
    return last.story === 92 && score.strikes > 0 && score.connected === score.strikes;
  },
};

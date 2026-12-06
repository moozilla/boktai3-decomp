import { untilControl, locked } from '../story.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';

// Scene 6554 entrance 47 (proc 6556): the Boy in Black faces Vanargand
// (30,000 HP, not meant to fall) and Script_ScheduleOnceFromScript runs the
// ending cutscene 1,800 frames later. The take only evades: the lookahead
// waits or steps so no attack volume touches him, then the dialogue runs to
// story 2 and the Sealed Prison (2698).
export default {
  id: 'dream-vanargand',
  title: 'Dream: evade Vanargand until the scene ends',
  *play(p) {
    if (p.scene !== 6554) return false;
    p.beginSegment();
    p.beginFight('Vanargand dream');
    p.caption('Evade Vanargand until the dream ends');
    const r = yield* lookaheadFight(p, { target: () => null, frames: 2400, horizon: 48,
      done: q => q.story >= 2 || q.scene !== 6554 || q.observe().dialogue.open || locked(q) });
    p.endFight(r.done);
    if (!r.done) return false;
    p.caption('Wake in the Sealed Prison');
    return (yield* untilControl(p, { ready: q => q.scene === 2698, limit: 20000 })) && p.story >= 2;
  },
};

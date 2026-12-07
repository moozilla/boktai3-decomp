import { advance, untilControl } from '../story.mjs';

// Walk through named doors in order, then (with GOAL) play on with advance
// until the story reaches GOAL. For a beat whose trigger is a door back into
// the same scene, which advance does not take (3363's CD23 at story 66 goes to
// 3363 entrance 58, whose arrival runs cutscene 32 and sets story 67;
// advance went CD22 <-> 6211 for 40 rooms).
//
//   DOORS=CD23 GOAL=67 node tools/pilot/continuous.mjs play tools/pilot/continuous/doors.mjs
const doors = (process.env.DOORS ?? '').split(',').filter(Boolean);
const goal = Number(process.env.GOAL);
if (!doors.length || !Number.isInteger(goal)) throw new Error('Set DOORS and GOAL');

export default {
  id: `doors-${doors.join("-").toLowerCase()}-${goal}`,
  title: `Through ${doors.join(', ')} (story ${goal})`,
  params: { doors: doors.join(','), goal },
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log }))) return false;
    p.beginSegment();
    for (const door of doors) {
      const scene = p.scene;
      p.caption(`Through ${door}`);
      const r = yield* p.navigate(door, { frames: 3000 });
      log({ door, from: scene, r: r.reason, scene: p.scene, story: p.story });
      if (!(yield* untilControl(p, { log }))) return false;
    }
    if (p.story < goal) yield* advance(p, { goal: q => q.story >= goal, log });
    return (yield* untilControl(p, { log })) && p.story >= goal;
  },
};

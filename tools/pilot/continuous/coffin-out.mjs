import { untilControl } from '../story.mjs';
import { takeControl } from '../tactics/count.mjs';

// Take a beaten Immortal's coffin out through a chain of doors.
//
// Read from the game:
// * 3254 at story 55 (proc 3255): the CD22 trap runs proc 2933 ->
//   trinity_count_gone_scene (proc 2896, cutscene 28, Trinity "Unhh...") whose
//   finish (proc 2861) raises the story to 56, but only when gs[0x85c] == 6,
//   the saved tether mode: Django is pulling the coffin
//   (observe().coffin.attached, gPlayers[0].tetherMode 6). Without the coffin
//   CD22 is a plain door to 3238 and the story stays at 55.
// * 3192 (proc 3195, arrival through CD23 from 3199): with tether mode 6 it
//   runs proc 2954 -> cutscene 187 (Otenko "Hm...", the Solar Barrier), whose
//   finish raises the story to 57. So story 57 is the coffin pulled
//   3238 -> 3232 -> 3199 -> 3192, each time through CD22.
//
//   DOORS=CD22 GOAL=56 node tools/pilot/continuous.mjs play tools/pilot/continuous/coffin-out.mjs
//   DOORS=CD22,CD22,CD22 GOAL=57 ...
const doors = (process.env.DOORS ?? process.env.DOOR ?? 'CD22').split(',');
const goal = Number(process.env.GOAL ?? 56);

function* grab(p, log) {
  for (const [dx, dz] of [[0, 110], [0, -110], [110, 0], [-110, 0]]) {
    if (p.observe().coffin?.attached) break;
    const c = p.observe().coffin;
    if (!c) break;
    const r = yield* p.navigate([c.x + dx, c.z + dz], { tolerance: 35, frames: 600 });
    log({ grabFrom: [dx, dz], reached: r.reached, reason: r.reason });
    if (!r.reached) continue;
    yield* p.face(c);
    yield* p.drag(0, 3);
  }
  const attached = Boolean(p.observe().coffin?.attached);
  log({ attached, at: p.position, scene: p.scene, coffin: p.observe().coffin });
  return attached;
}

export default {
  id: `coffin-out-${goal}`,
  title: `Take the coffin out through ${doors.join(', ')} (story ${goal})`,
  params: { doors: doors.join(','), goal },
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log }))) return false;
    p.beginSegment();
    log({ scene: p.scene, story: p.story, coffin: p.observe().coffin, at: p.position });
    if (!p.observe().coffin) return false;
    p.caption('Take hold of the coffin');
    for (const door of doors) {
      if (!(yield* grab(p, log))) return false;
      p.caption(`Pull it out through ${door}`);
      const scene = p.scene;
      const r = yield* p.dragTo(door, { frames: 2400 });
      log({ dragged: r.reason, door, from: scene, scene: p.scene, story: p.story, life: p.life, coffin: p.observe().coffin?.life });
      if (!(yield* takeControl(p, q => q.scene !== scene || q.story >= goal, 900))) return false;
      if (p.story >= goal) break;
    }
    return (yield* takeControl(p, q => q.story >= goal, 900)) && p.story >= goal;
  },
};

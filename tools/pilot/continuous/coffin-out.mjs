import { untilControl } from '../story.mjs';
import { takeControl } from '../tactics/count.mjs';

// Take a beaten Immortal's coffin out through a door.
//
// Read from the game (3254 at story 55, proc 3255): the CD22 trap runs proc
// 2933 -> trinity_count_gone_scene (proc 2896, cutscene 28, Trinity "Unhh...")
// whose finish (proc 2861) raises the story to 56, but only when
// gs[0x85c] == 6, the saved tether mode: Django is pulling the coffin
// (observe().coffin.attached, gPlayers[0].tetherMode 6). Without the coffin
// CD22 is a plain door to 3238 and the story stays at 55.
//
//   DOOR=CD22 GOAL=56 node tools/pilot/continuous.mjs play tools/pilot/continuous/coffin-out.mjs
const door = process.env.DOOR ?? 'CD22';
const goal = Number(process.env.GOAL ?? 56);

export default {
  id: `coffin-out-${goal}`,
  title: `Take the coffin out through ${door} (story ${goal})`,
  params: { door, goal },
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log }))) return false;
    p.beginSegment();
    const coffin = p.observe().coffin;
    log({ scene: p.scene, story: p.story, coffin, at: p.position });
    if (!coffin) return false;
    p.caption('Take hold of the coffin');
    for (const [dx, dz] of [[0, 110], [0, -110], [110, 0], [-110, 0]]) {
      if (p.observe().coffin?.attached) break;
      const c = p.observe().coffin;
      const r = yield* p.navigate([c.x + dx, c.z + dz], { tolerance: 35, frames: 600 });
      if (!r.reached) continue;
      yield* p.face(c);
      yield* p.drag(0, 3);
    }
    log({ attached: p.observe().coffin?.attached, at: p.position });
    if (!p.observe().coffin?.attached) return false;
    p.caption(`Pull it out through ${door}`);
    const r = yield* p.dragTo(door, { frames: 2400 });
    log({ dragged: r.reason, scene: p.scene, story: p.story, life: p.life });
    return (yield* takeControl(p, q => q.story >= goal, 900)) && p.story >= goal;
  },
};

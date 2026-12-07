import { untilControl } from '../story.mjs';
import { defeatCount, enterCountArena, takeControl, theCount } from '../tactics/count.mjs';

// Lifeless Town: the Count (3247), story 53 to 55, with the tactics of
// tools/pilot/segments/lifeless-town-count.mjs. In 3238 at story 53, CD23
// (open only from story 54 as a door) is a trap area that starts the Count's
// introduction in 3243; the fight is in 3247. The Count lunges after each
// recoil into a grab that bites; the lookahead (100-frame horizon) keeps out
// of reach and strikes when the trial lands.
const heal = Number(process.env.HEAL ?? 4);

export default {
  id: 'count',
  title: 'Lifeless Town: the Count without a bite',
  params: { heal },
  ...(heal && { policy: { healingItems: heal } }),
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log }))) return false;
    if (p.scene !== 3238 || p.story !== 53) { log({ stop: 'not at the Count', scene: p.scene, story: p.story }); return false; }
    p.beginSegment();
    p.caption('North to the Count');
    if (!(yield* enterCountArena(p))) return false;
    const boss = theCount(p);
    log({ count: boss && { id: boss.id, life: boss.life }, life: p.life });
    p.beginFight('Count');
    p.caption('Stay out of reach when he recoils: his lunge ends in a bite');
    const done = yield* defeatCount(p);
    p.endFight(done);
    log({ done, life: p.life });
    if (!done) return false;
    p.caption('The Count is beaten');
    return (yield* takeControl(p, q => q.story >= 55, 900)) && p.story >= 55;
  },
};

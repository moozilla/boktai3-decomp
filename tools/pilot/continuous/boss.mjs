import { advance, untilControl, foes } from '../story.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';

// A boss room as its own segment (the generic beat would sweep the room in
// the middle of the fight):
//   SCENE=3095 GOAL=45 NAME="Iron Armor" HEAL=4 node tools/pilot/continuous.mjs play tools/pilot/continuous/boss.mjs
// Walk to SCENE with `advance`, fight the enemy with the most life with the
// lookahead (a swing only when its trial lands with a safe HORIZON-frame
// continuation), then hand control back until the story reaches GOAL.
const scene = Number(process.env.SCENE), goal = Number(process.env.GOAL);
const name = process.env.NAME ?? `boss in ${scene}`;
const heal = Number(process.env.HEAL ?? 0);
const horizon = Number(process.env.HORIZON ?? 60);
const frames = Number(process.env.FRAMES ?? 6000);
if (!Number.isInteger(scene) || !Number.isInteger(goal)) throw new Error('Set SCENE and GOAL');
const boss = q => foes(q).sort((a, b) => (b.maxLife ?? b.life ?? 0) - (a.maxLife ?? a.life ?? 0))[0];

export default {
  id: `boss-${scene}-story-${goal}`,
  title: `${name} (scene ${scene}, story ${goal})`,
  params: { scene, goal, name, heal, horizon, frames },
  ...(heal && { policy: { healingItems: heal } }),
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log }))) return false;
    if (p.position) p.beginSegment();
    if (!(yield* advance(p, { goal: q => q.scene === scene || q.story >= goal, log, heal: heal > 0 }))) return false;
    if (p.story < goal) {
      if (!(yield* untilControl(p, { ready: q => Boolean(boss(q)), quiet: 2, log }))) return false;
      log({ boss: boss(p) });
      p.beginFight(name);
      const fight = yield* lookaheadFight(p, { target: boss, done: q => !boss(q), frames, horizon });
      p.endFight(fight.done);
      log({ fight, life: p.life });
      if (!fight.done) return false;
    }
    return (yield* untilControl(p, { ready: q => q.story >= goal, log })) && p.story >= goal;
  },
};

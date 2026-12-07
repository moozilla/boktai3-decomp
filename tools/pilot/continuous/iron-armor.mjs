import { advance, untilControl } from '../story.mjs';
import { darkTranceFinish, enterIronArmorHall, ironArmor, swordUntilLesson, takeControl } from '../tactics/iron-armor.mjs';

// Lifeless Town: the Iron Armor (3095), story 43 to 45, with the tactics of
// tools/pilot/segments/lifeless-town-iron-armor.mjs: the sword lookahead to
// half life, the game's Dark Trance lesson, then Dark Fang when the trial
// lands. The walk there (3087 to 3091, the Red Key door in 3035) is the
// generic `advance`.
const heal = Number(process.env.HEAL ?? 4);

export default {
  id: 'iron-armor',
  title: 'Lifeless Town: the Iron Armor, sword then Dark Trance',
  params: { heal },
  // One Dark Fang bite drains life back (the Dark Trance mechanic,
  // Player_UpdateGrabMotion): +43 measured, 87 -> 130 (notes/audit-fixes_2026-12-07.md).
  policy: { healingItems: heal, lifeGainEvents: { drain: 1 }, lifeGainLife: { drain: 43 } },
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log }))) return false;
    if (p.position) p.beginSegment();
    if (!(yield* advance(p, { goal: q => q.scene === 3091 || q.scene === 3095, log, heal: heal > 0, near: 320 }))) return false;
    if (p.scene === 3091 && !(yield* enterIronArmorHall(p))) return false;
    if (!(yield* takeControl(p, q => ironArmor(q), 400))) return false;
    log({ armor: ironArmor(p), life: p.life });
    p.beginFight('Iron Armor');
    p.caption('Swing only when the trial lands; hold still through the swing');
    if (!(yield* swordUntilLesson(p))) return false;
    p.caption('At half life a voice teaches Dark Trance');
    if (!(yield* takeControl(p, q => ironArmor(q), 600))) return false;
    p.caption('As Black Django, bite with Dark Fang when the trial lands');
    const done = yield* darkTranceFinish(p);
    p.endFight(done);
    log({ done, life: p.life });
    if (!done) return false;
    p.caption('The Iron Armor falls');
    return (yield* takeControl(p, q => q.story >= 45, 600)) && p.story >= 45;
  },
};

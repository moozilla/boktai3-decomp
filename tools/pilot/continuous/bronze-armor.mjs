import { untilControl } from '../story.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';

// Sealed Prison 2799 -> 2803: the Bronze Armor (kind 0), with the
// lookahead used by tools/pilot/segments/sealed-prison-bronze-armor.mjs (a
// swing only when its trial lands with a safe 60-frame continuation).
const bronzeArmor = p => p.observe().enemies.find(e => e.kind === 'Armor');

export default {
  id: 'bronze-armor',
  title: 'Sealed Prison: the Bronze Armor',
  *play(p) {
    const log = e => process.stderr.write(JSON.stringify({ f: p.frame, ...e }) + '\n');
    if (!(yield* untilControl(p, { log })) || p.scene !== 2799) return false;
    p.beginSegment();
    if (p.lib.statPoints()) log({ stats: yield* p.lib.spendStatPoints() });
    p.caption('Climb to the Bronze Armor hall');
    const route = yield* p.navigate('CD23', { frames: 900, eventWait: 40 });
    if (!route.reached || p.scene !== 2803) return false;
    if (!(yield* untilControl(p, { ready: q => Boolean(bronzeArmor(q)), quiet: 2 }))) return false;
    p.beginFight('Bronze Armor');
    p.caption('Swing only when the blade lands and the reply misses');
    const fight = yield* lookaheadFight(p, { target: bronzeArmor, done: q => !bronzeArmor(q), frames: 3600, horizon: 60 });
    p.endFight(fight.done);
    log({ fight, life: p.life });
    if (!fight.done) return false;
    p.caption('The Bronze Armor falls');
    return (yield* untilControl(p, { ready: q => q.story >= 24, log })) && p.story >= 24;
  },
};

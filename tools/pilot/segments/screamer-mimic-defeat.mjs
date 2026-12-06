import fs from 'node:fs';
import { toward } from '../pilot.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';

// Bank 0042 (Screamer's dungeon), as screamer-mimic: the reachability-screamer-defeat movie
// until scene 4776, then the treasure-box Mimic (570 HP) is fought to defeat. The opening
// combo wakes it; afterwards it leaps at Django (SceneActor_LeapTowardTarget) and lands, so
// each sword swing is taken only when a short lookahead shows it connecting with no reply.
const recipe = JSON.parse(fs.readFileSync(new URL('../../portcov/recipes/reachability-screamer-defeat.json', import.meta.url)));
const room = 4776;

export default {
  id: 'screamer-mimic-defeat',
  title: 'Screamer dungeon - defeat the Mimic',
  save: 'build/saves/0042.sav',
  rawBattery: true,
  *play(p) {
    for (const [mask, frames] of recipe.keyRuns) {
      yield* p.hold(mask, frames);
      if (p.scene === room && p.position) break;
    }
    yield* p.wait(30);
    const mimic = () => p.observe().enemies.find(enemy => enemy.kind === 'Mimic') ?? null;
    if (p.scene !== room || mimic()?.life !== 570) return false;
    const actor = hp => ({ scene: room, playerLife: p.life, roomActor: { type: 10, id: 26411, ...(hp === null ? { absent: true } : { hp }) } });
    p.review('actor', actor(570));
    p.beginSegment();
    p.beginFight('Mimic in 4776');
    p.caption('A treasure box at the south wall. Walk down to it');
    for (const [x, z] of [[896, 1200], [896, 1800], [800, 2400], [700, 2750]])
      yield* p.walkTo(x, z, { frames: 240, tolerance: 30 });
    const box = mimic();
    yield* p.walkTo(box.x, box.z - 60, { frames: 60, tolerance: 40 });
    p.caption('One combo into the box wakes it');
    yield* p.strike(box, { combo: 3 });
    p.caption('Swing only when the swing lands and the leap misses');
    const fight = yield* lookaheadFight(p, {
      target: () => mimic(), done: () => !mimic() || mimic().life <= 0, frames: 4000, horizon: 40, shotWait: 24,
      tolerance: Infinity, commit: true,
      attack: function* (q, key) { yield* q.hold(key, 1); yield* q.hold('b', 2); yield* q.wait(1); },
      approach: q => { const t = mimic(); return t && Math.hypot(t.x - q.position.x, t.z - q.position.z) > 90 ? toward(q.position, t) : null; },
    });
    yield* p.wait(120);
    p.endFight(fight.done);
    if (!fight.done) return false;
    p.review('actor', actor(mimic() ? mimic().life : null));
    return p.life > 0;
  },
};

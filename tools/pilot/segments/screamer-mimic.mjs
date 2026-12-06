import fs from 'node:fs';

// Bank 0042 (Screamer's dungeon): the reachability-screamer-defeat controller movie as
// recorded, on the unchanged bank battery, until Django stands in scene 4776, the room of the
// treasure-box Mimic (570 HP, created by the room script with -H 1). One three-hit combo from
// the north while it is still a box wakes it: the hits run its damage reaction
// (SceneActor_EnterFlaggedEntryPhase), and it leaps at Django. Django then backs off north.
const recipe = JSON.parse(fs.readFileSync(new URL('../../portcov/recipes/reachability-screamer-defeat.json', import.meta.url)));
const room = 4776;

export default {
  id: 'screamer-mimic',
  title: 'Screamer dungeon - wake the Mimic',
  save: 'build/saves/0042.sav',
  rawBattery: true,
  *play(p) {
    for (const [mask, frames] of recipe.keyRuns) {
      yield* p.hold(mask, frames);
      if (p.scene === room && p.position) break;
    }
    yield* p.wait(30);
    const mimic = () => p.observe().enemies.find(enemy => enemy.kind === 'Mimic');
    const box = mimic();
    if (p.scene !== room || box?.life !== 570) return false;
    // The room registry's Mimic: monster category 10, actor ID 26411 (staged-registry-mimic).
    const actor = hp => ({ scene: room, playerLife: p.life, roomActor: { type: 10, id: 26411, hp } });
    p.review('actor', actor(570));
    p.beginSegment();
    p.beginFight('Mimic in 4776');
    p.caption('A treasure box at the south wall. Walk down to it');
    for (const [x, z] of [[896, 1200], [896, 1800], [800, 2400], [700, 2750]])
      yield* p.walkTo(x, z, { frames: 240, tolerance: 30 });
    const target = mimic();
    yield* p.walkTo(target.x, target.z - 60, { frames: 60, tolerance: 40 });
    p.caption('One combo into the box');
    yield* p.strike(target, { combo: 3 });
    const hit = mimic();
    if (!hit || hit.life >= 570) return false;
    p.caption('It wakes and leaps. Back off north');
    yield* p.walkTo(896, 1200, { frames: 200, tolerance: 40 });
    yield* p.wait(30);
    const after = mimic();
    p.endFight(true);
    p.review('actor', actor(after?.life));
    return Boolean(after) && after.life === hit.life && p.life > 0;
  },
};

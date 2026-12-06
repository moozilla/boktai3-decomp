import { crossGauntlet } from '../tactics/gauntlet.mjs';
import { takeControl } from '../tactics/ivy.mjs';

// Lost Paradise, bank 0069: back from the Vanargand gate (6138) through the
// first Ooze hall (6156; ten Oozes, scene procedure 6156 calls Ooze_Create
// through 1620) to the second (6152). An Ooze sits in the floor and attacks
// on its own timer (Ooze_UpdateAttackDelay, then the three phases of
// Ooze_BeginAttack); it cannot be hurt. A plain walk along the route lost
// 120 life here. Each leg is checked by lookahead and taken only when
// Django can stay clear of every attack collider afterwards.
// The second hall (6152) is not crossed: its west corridor has three Oozes
// in a row (z 3456, 3712, 3968) whose attacks (142 of every 248 frames,
// staggered 30 frames) leave no gap a walk can cover (notes/pilot_2026-12-06.md).
export default {
  id: 'lost-paradise-ooze',
  title: 'Lost Paradise - through the first Ooze hall untouched',
  save: 'build/saves/0069.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* takeControl(p, q => q.scene === 6138))) return false;
    if (p.story !== 184 || p.life !== 460) return false;
    p.beginSegment();
    p.review('expected', { scene: 6138, story: 184, playerLife: 460 });
    p.caption('Back west from the Vanargand gate');
    const first = yield* p.navigate('CD22', { frames: 600, eventWait: 40 });
    if (!first.reached || !(yield* takeControl(p, q => q.scene === 6156))) return false;
    p.caption('Ooze hall: move only while every puddle ahead stays quiet');
    const r = yield* crossGauntlet(p, 'CD22', { frames: 3000 });
    if (!r.reached || !(yield* takeControl(p, q => q.scene === 6152))) return false;
    p.caption('Through the first hall untouched');
    yield* p.wait(40);
    p.review('expected', { scene: 6152, story: 184, playerLife: p.life });
    const score = p.summary();
    return !score.healingItems;
  },
};

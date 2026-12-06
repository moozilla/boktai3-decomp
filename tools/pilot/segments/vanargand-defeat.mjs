import first from './vanargand-first-break.mjs';
import left from './vanargand-left-claw.mjs';
import { disableLeftClaw, darkFight } from '../tactics/vanargand.mjs';
import { transformWhenSafe } from '../tactics/dark-trance.mjs';

const type = 135978396;

// Bank 0070: the opening break and the left claw with the sword, then Dark
// Trance. Dark Fang bites reach Vanargand's scene-actor damage callback
// (Vanargand_OnDamage), and each bite sequence takes about a thousand HP
// where a sword hit takes 86 (172 at the center).
export default {
  id: 'vanargand-defeat',
  title: 'Vanargand - Black Django ends it',
  save: first.save,
  rawBattery: true,
  clipRanges: [[1700, 2700], [7000, 7700], [13500, 14400], [17200, 17800], [19500, 20559]],
  witnesses: left.witnesses,
  *play(p) {
    const log = (...a) => process.env.PILOT_LOG && console.log(p.frame, p.life, ...a);
    if (!(yield* first.play(p))) return false;
    p.review('expected', { scene: 6165, story: 187, playerLife: 460 });
    p.review('actor', { scene: 6165, playerLife: 460, boss: { type, hp: 7316 } });
    p.beginFight('Vanargand left claw');
    const clear = yield* disableLeftClaw(p);
    p.endFight(clear);
    if (!clear) return false;
    p.beginFight('Vanargand as Black Django');
    p.caption('The trance gauge is full. Transform where nothing can reach');
    if (!(yield* transformWhenSafe(p, { horizon: 90 }))) return false;
    log('transformed');
    const won = yield* darkFight(p, { frames: 30000, log });
    p.endFight(won);
    if (!won) return false;
    p.caption('Vanargand falls');
    // The defeated body (HP -94) stays in the arena until the room changes;
    // the next room, 6160, opens with the head, a boss of the same type at
    // 1,000 HP. Both engines' projections agree on this order.
    const deadline = p.frame + 3000;
    let reviewedBody = false;
    while (p.frame < deadline && p.scene === 6165 && p.story === 187) {
      if (!reviewedBody && p.frame >= 20500) {
        p.review('actor', { scene: 6165, playerLife: p.life, boss: { type, hp: -94 } });
        reviewedBody = true;
      }
      if (p.observe().dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(15);
    }
    yield* p.wait(30);
    log('after', p.scene, p.story);
    const life = p.life;
    if (!life) return false;
    p.review('actor', { scene: p.scene, playerLife: life, boss: { type, hp: 1000 } });
    p.review('expected', { scene: p.scene, story: p.story, playerLife: life });
    const score = p.summary();
    return score.strikes > 0 && score.connected === score.strikes && !score.healingItems;
  },
};

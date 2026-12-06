import first from './ratatosk-first-volley.mjs';
import { toward } from '../pilot.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { fangOptions, transformWhenSafe } from '../tactics/dark-trance.mjs';

const type = 136293748;

// The first volley's combos fill the trance gauge. As Black Django, Dark Fang
// bites run Ratatosk's scene-actor damage callback (Ratatosk_ApplyDamageReaction):
// the directional reaction (state 16) on a bite, the recovery (state 17) on
// the grab, and the defeat sequence once his health is gone.
export default {
  id: 'ratatosk-dark-fang',
  title: 'Ratatosk - Black Django bites back',
  save: first.save,
  rawBattery: true,
  witnesses: first.witnesses,
  *play(p) {
    if (!(yield* first.play(p))) return false;
    const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Ratatosk');
    if (p.observe().player?.tranceGauge < 1000 || boss()?.life !== 3296) return false;
    p.review('expected', { scene: 5965, story: 170, playerLife: 372 });
    p.review('actor', { scene: 5965, playerLife: 372, boss: { type, hp: 3296 } });
    p.beginFight('Ratatosk as Black Django');
    p.caption('The trance gauge is full. Transform while nothing can reach Django');
    if (!(yield* transformWhenSafe(p))) return false;
    p.caption('Dark Fang only when a trial bite lands and the reply misses');
    const fight = yield* lookaheadFight(p, { ...fangOptions, target: () => boss() ?? null, done: () => !boss(),
      frames: 3000, horizon: 60,
      approach: q => { const t = boss(); return t && Math.hypot(t.x - q.position.x, t.z - q.position.z) > 300 ? toward(q.position, t) : null; } });
    p.endFight(fight.done);
    if (!fight.done) return false;
    p.caption('Ratatosk falls');
    const deadline = p.frame + 1600;
    while (p.frame < deadline && p.story < 172) {
      if (p.observe().dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(15);
    }
    if (p.story !== 172) return false;
    yield* p.wait(30);
    const life = p.life;
    p.review('actor', { scene: p.scene, playerLife: life, boss: { type, absent: true } });
    p.review('expected', { scene: p.scene, story: 172, playerLife: life });
    const score = p.summary();
    return score.strikes > 0 && score.connected === score.strikes && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

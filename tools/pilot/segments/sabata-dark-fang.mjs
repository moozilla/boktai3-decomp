import { toward } from '../pilot.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { fangOptions, transformWhenSafe } from '../tactics/dark-trance.mjs';

const type = 135789984;

// Bank 0033 opens with a full trance gauge. As Black Django, Dark Fang bites
// reach Sabata's scene-actor damage callback (SabataPosition_BeginReaction):
// the hit jitter, the flagged recovery and its flag wait. Sabata then keeps
// out of reach (Sabata_UpdateTurnToAlternateDirection) until the sunlight phases, so the take closes
// after the two bite sequences with Django clear of his reply.
export default {
  id: 'sabata-dark-fang',
  title: 'Sabata - Black Django opens the fight',
  save: 'build/saves/0033.sav',
  rawBattery: true,
  witnesses: [{ name: 'Sabata health', address: 0x0200d824 + 0x94, size: 2 }],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(20);
    const boss = () => p.observe().enemies.find(e => e.kind === 'Sabata');
    if (p.scene !== 4233 || p.story !== 113 || p.life !== 280 || boss()?.life !== 1612 ||
        p.observe().player?.tranceGauge < 1000) return false;
    p.beginSegment();
    p.review('expected', { scene: 4233, story: 113, playerLife: 280 });
    p.review('actor', { scene: 4233, playerLife: 280, boss: { type, hp: 1612 } });
    p.beginFight('Sabata, Dark Fang opening');
    p.caption('Transform before Sabata closes in');
    if (!(yield* transformWhenSafe(p))) return false;
    p.caption('Bite only when a trial lands and his reply misses');
    const fight = yield* lookaheadFight(p, { ...fangOptions, target: () => boss() ?? null,
      done: () => boss()?.life <= 805, effect: () => boss()?.life ?? 0, frames: 1200, horizon: 60,
      approach: q => { const t = boss(); return t && Math.hypot(t.x - q.position.x, t.z - q.position.z) > 300 ? toward(q.position, t) : null; } });
    if (!fight.done) { p.endFight(false); return false; }
    p.caption('Two bite sequences halve him. Keep clear while he recovers');
    yield* lookaheadFight(p, { target: () => null, done: () => false, frames: 180, horizon: 60 });
    const done = boss()?.life === 805 && p.life === 280;
    p.endFight(done);
    if (!done) return false;
    p.review('actor', { scene: 4233, playerLife: 280, boss: { type, hp: 805 } });
    p.review('expected', { scene: 4233, story: 113, playerLife: 280,
      position: [p.position.x, p.position.y, p.position.z] });
    const score = p.summary();
    return score.strikes > 0 && score.connected === score.strikes && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

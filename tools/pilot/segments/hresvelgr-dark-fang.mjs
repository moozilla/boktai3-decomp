import { toward } from '../pilot.mjs';
import { lookaheadFight } from '../tactics/lookahead.mjs';
import { fangOptions, transformWhenSafe } from '../tactics/dark-trance.mjs';

const type = 0x081a2c3c;

// Bank 0023 opens in Hresvelgr's arena (scene 3588, story 82) with a full trance gauge.
// Hresvelgr registers `Hresvelgr_BeginDamageReaction` as its scene-actor damage callback,
// which only Dark Fang reaches (`SceneActors_ApplyDamage` from `PlayerGrab_Hit`); sword and
// gun contacts take the collider path. Transform when a trial of it is safe, then bite under
// the lookahead whenever a trial lands and nothing lands back.
export default {
  id: 'hresvelgr-dark-fang',
  title: 'Hresvelgr - defeated by Black Django',
  save: 'build/saves/0023.sav',
  rawBattery: true,
  witnesses: [{ name: 'Hresvelgr life', address: 0x020005ac, offset: 0x94, size: 2 }],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(20);
    const boss = () => p.observe().enemies.find(e => e.kind === 'Hresvelgr');
    const start = boss()?.life;
    if (p.scene !== 3588 || p.story !== 82 || p.life !== 145 || !start ||
        p.observe().player?.tranceGauge < 1000) return false;
    p.beginSegment();
    p.review('expected', { scene: 3588, story: 82, playerLife: 145 });
    p.review('actor', { scene: 3588, playerLife: 145, boss: { type, hp: start } });
    p.beginFight('Hresvelgr, Dark Fang');
    p.caption('Transform when nothing can land during it');
    if (!(yield* transformWhenSafe(p))) { p.endFight(false); return false; }
    p.caption('Bite only when a trial lands and nothing lands back');
    const fight = yield* lookaheadFight(p, { ...fangOptions, target: () => boss() ?? null,
      done: () => !boss() || boss().life <= 0 || p.scene !== 3588,
      effect: () => boss()?.life ?? 0, frames: 2000, horizon: 60,
      approach: q => { const t = boss(); return t && Math.hypot(t.x - q.position.x, t.z - q.position.z) > 300 ? toward(q.position, t) : null; } });
    p.endFight(Boolean(fight.done));
    if (!fight.done) return false;
    // Three bite sequences defeat it: the defeat sequence runs and the story returns
    // Django to the trunk below (scene 3583, story 83).
    p.caption('Hresvelgr falls');
    if (!(yield* p.until(() => p.scene === 3583 && p.position, 1500))) return false;
    yield* p.wait(30);
    if (p.story !== 83) return false;
    p.review('actor', { scene: 3583, playerLife: p.life, boss: { type, absent: true } });
    p.review('expected', { scene: 3583, story: 83, playerLife: p.life,
      position: [p.position.x, p.position.y, p.position.z] });
    const score = p.summary();
    return score.strikes > 0 && score.connected === score.strikes && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

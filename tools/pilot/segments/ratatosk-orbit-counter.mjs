import opening from './ratatosk-first-volley.mjs';
import { counterOrbit } from '../tactics/ratatosk.mjs';

export default {
  id: 'ratatosk-orbit-counter',
  title: 'Ratatosk - step outside the orbit',
  save: opening.save,
  witnesses: opening.witnesses.concat([
    { name: 'Ratatosk health phase', address: 0x020000c8, offset: 0xe96, size: 2 },
  ]),
  *play(p) {
    if (!(yield* opening.play(p))) return false;
    p.beginSegment();
    p.beginFight('Ratatosk orbit counter');
    const cleared = yield* counterOrbit(p);
    p.endFight(cleared);
    if (!cleared) return false;
    yield* p.wait(20);
    const score = p.summary();
    const boss = p.observe().enemies.find(enemy => enemy.kind === 'Ratatosk');
    return p.scene === 5965 && p.story === 170 && p.life === 372 && p.frame - score.start <= 480 &&
      boss?.life === 2681 && boss.healthPhase === 1 && score.strikes === 5 && score.connected === 5 &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames) && !score.healingItems;
  },
};

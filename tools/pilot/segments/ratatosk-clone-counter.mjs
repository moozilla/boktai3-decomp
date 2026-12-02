import opening from './ratatosk-orbit-counter.mjs';
import { counterClones } from '../tactics/ratatosk.mjs';

export default {
  id: 'ratatosk-clone-counter',
  title: 'Ratatosk - wait out the clone windup',
  save: opening.save,
  witnesses: opening.witnesses,
  *play(p, { continuous = false } = {}) {
    if (!(yield* opening.play(p, { continuous }))) return false;
    if (!continuous) p.beginSegment();
    const before = p.summary();
    const start = p.frame;
    p.beginFight('Ratatosk clone counter');
    const cleared = yield* counterClones(p);
    p.endFight(cleared);
    if (!cleared) return false;
    yield* p.wait(12);
    const score = p.summary();
    const boss = p.observe().enemies.find(enemy => enemy.kind === 'Ratatosk');
    return p.scene === 5965 && p.story === 170 && p.life === 372 && p.frame - start <= 490 &&
      boss?.life === 1937 && boss.healthPhase === 1 &&
      score.strikes - before.strikes === 6 && score.connected - before.connected === 6 &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames) && !score.healingItems;
  },
};

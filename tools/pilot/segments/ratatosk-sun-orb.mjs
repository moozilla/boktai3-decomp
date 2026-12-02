import opening from './ratatosk-clone-counter.mjs';
import { counterSunOrb } from '../tactics/ratatosk.mjs';

export default {
  id: 'ratatosk-sun-orb',
  title: 'Ratatosk - close after the sun orb',
  save: opening.save,
  witnesses: opening.witnesses,
  *play(p, { continuous = false } = {}) {
    if (!(yield* opening.play(p, { continuous }))) return false;
    if (!continuous) p.beginSegment();
    const before = p.summary();
    const start = p.frame;
    p.beginFight('Ratatosk sun orb');
    const cleared = yield* counterSunOrb(p);
    p.endFight(cleared);
    if (!cleared) return false;
    const score = p.summary();
    return p.scene === 5965 && p.story === 170 && p.life === 372 && p.frame - start <= 465 &&
      score.strikes - before.strikes === 4 && score.connected - before.connected === 4 &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames) && !score.healingItems;
  },
};

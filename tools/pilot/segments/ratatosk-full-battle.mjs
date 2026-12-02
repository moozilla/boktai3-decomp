import opening from './ratatosk-sun-orb.mjs';
import { finishOrbPhase } from '../tactics/ratatosk.mjs';

export default {
  id: 'ratatosk-full-battle',
  title: 'Ratatosk - a patient counter',
  save: opening.save,
  witnesses: opening.witnesses,
  clipRanges: [
    [1940, 2305], [2398, 2747], [2970, 3210], [3310, 3420], [3500, 3651],
    [3690, 3915], [4410, 4690], [5000, 5140], [5990],
  ],
  *play(p) {
    if (!(yield* opening.play(p, { continuous: true }))) return false;
    p.beginFight('Ratatosk final orb phase');
    const defeated = yield* finishOrbPhase(p);
    p.endFight(defeated);
    if (!defeated) return false;
    p.caption('Ratatosk falls. Django has taken no damage');
    const deadline = p.frame + 1600;
    while (p.frame < deadline && p.story < 172) {
      if (p.life !== undefined && p.life !== 372) return false;
      if (p.observe().dialogue.open) yield* p.tap('a', 12);
      else yield* p.wait(15);
    }
    if (p.story !== 172) return false;
    yield* p.wait(30);
    const score = p.summary();
    return p.scene === 6195 && p.story === 172 && p.life === 372 && p.frame - score.start <= 4420 &&
      score.strikes === 32 && score.connected === 32 &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames) && !score.healingItems;
  },
};

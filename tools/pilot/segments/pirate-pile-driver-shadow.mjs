import generators from './pirate-pile-driver-generators.mjs';
import { enterPiratePurification, returnPirateShadow } from '../tactics/pile-driver.mjs';

export default {
  id: 'pirate-pile-driver-shadow',
  title: 'Pirate Island - return the purification shadow',
  save: generators.save,
  clipRanges: [[2861, 3015], [3450, 3580], [3890]],
  witnesses: [
    ...generators.witnesses,
    { name: 'shadow position', address: 0x020004a4, offset: 0x1284, size: 6 },
    { name: 'shadow state', address: 0x020004a4, offset: 0x12e8, size: 2 },
    { name: 'remaining darkness', address: 0x02000710, offset: 0x618, size: 4 },
  ],
  *play(p) {
    if (!(yield* generators.play(p)) || !(yield* enterPiratePurification(p)) || p.life !== 340) return false;
    p.beginSegment();
    p.beginFight('Pile Driver opening and one shadow return');
    p.caption('Four generators feed sunlight while the shadow is centered');
    const clear = yield* returnPirateShadow(p);
    p.endFight(clear);
    const room = p.observe(), score = p.summary();
    return clear && p.scene === 6195 && p.story === 147 && p.life === 340 && room.coffin?.life === 1200 &&
      room.pileDriver?.active === 4 && room.pileDriver.darkness <= 1580 && score.strikes === 1 &&
      score.connected === 1 && !score.healingItems && score.rooms.every(r => !r.damage && !r.attackAreaFrames);
  },
};

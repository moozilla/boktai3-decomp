import wall from './white-forest-trinity-wall.mjs';
import { crossWestRamp } from '../tactics/centipede.mjs';
import { holdIcePlate } from '../tactics/ice-blocks.mjs';
import { waitForControl } from '../tactics/muspell-lun.mjs';

export default {
  id: 'white-forest-ice-plate',
  title: 'White Forest - ice plate',
  save: wall.save,
  witnesses: [
    { name: 'White Forest floor switch', address: 0x02000708, offset: 0x133, size: 1 },
    { name: 'room 3955 fireball life', address: 0x0200e3a4 + 0xfc, size: 2 },
  ],
  *play(p) {
    if (!(yield* wall.play(p)) || !(yield* waitForControl(p))) return false;
    p.beginSegment();
    if (!(yield* crossWestRamp(p))) return false;
    yield* p.wait(22);
    if (!(yield* waitForControl(p)) || !(yield* holdIcePlate(p))) return false;
    yield* p.navigate('CD23', { frames: 700, eventWait: 55 });
    if (p.scene !== 3955) return false;
    yield* p.wait(30);
    p.caption('The plate holds. The fireball is in the next room');
    yield* p.wait(20);
    return p.observe().boulders.some(b => b.variant === 1 && b.life === 20 && b.x === 896 && b.z === 896);
  },
};

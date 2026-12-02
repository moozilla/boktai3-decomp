import { armPirateGenerators, dockPirateCoffin } from '../tactics/pile-driver.mjs';

export default {
  id: 'pirate-pile-driver-generators',
  title: 'Pirate Island - prime the Pile Driver',
  save: 'build/saves/0048.sav',
  witnesses: [
    { name: 'Pile Driver phase', address: 0x020004a4, offset: 0x4fc, size: 2 },
    { name: 'Pile Driver active generators', address: 0x020004a4, offset: 0x1f, size: 1 },
    { name: 'coffin life', address: 0x02000488, offset: 0x40c, size: 2 },
  ],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(24);
    if (p.scene !== 6248 || p.story !== 146 || p.life !== 340 || p.observe().pileDriver) return false;
    p.beginSegment();
    p.caption('Bring Trinity to the Pirate Island Pile Driver');
    if (!(yield* dockPirateCoffin(p)) || p.observe().coffin?.life !== 1200) return false;
    if (!(yield* armPirateGenerators(p))) return false;
    p.caption('Four shots, four generators online');
    yield* p.wait(36);
    const room = p.observe(), score = p.summary();
    return p.scene === 6248 && p.story === 147 && p.life === 340 && room.coffin?.life === 1200 &&
      room.pileDriver?.active === 4 && score.strikes === 4 && score.connected === 4 &&
      score.rooms.every(r => !r.damage && !r.attackAreaFrames) && !score.healingItems;
  },
};

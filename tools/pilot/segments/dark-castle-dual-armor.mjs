import { counterDualArmor, enterDualArmorRoom } from '../tactics/dual-armor.mjs';

const actor = 0x0200e134;

export default {
  id: 'dark-castle-dual-armor',
  title: 'Dark Castle - Dual Armor opening',
  save: 'build/saves/0062.sav',
  clipRanges: [[1776, 2016], [2750]],
  witnesses: [
    { name: 'Dual Armor life', address: actor + 0xb1c, size: 2 },
    { name: 'Dual Armor behavior and action', address: actor + 0xb3c, size: 7 },
    { name: 'Dual Armor damage collider position', address: actor + 0x244, size: 6 },
    { name: 'Dual Armor flags', address: actor + 0xb32, size: 2 },
  ],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(16);
    if (p.scene !== 5931 || p.story !== 168 || p.life !== 351 || p.status().player?.weapon.sword !== 26) return false;
    p.beginSegment();
    p.caption('Take the lower passage to Dual Armor');
    if (!(yield* enterDualArmorRoom(p)) || p.life !== 351) return false;
    p.beginFight('Dual Armor opening and position changes');
    const clear = yield* counterDualArmor(p);
    p.endFight(clear);
    const score = p.summary();
    return clear && p.scene === 5846 && p.story === 168 && p.life === 351 &&
      score.strikes === 3 && score.connected === 3 && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

import { counterFlameArmor, enterFlameArmorRoom } from '../tactics/flame-armor.mjs';

const actor = 0x0200dfe4;

export default {
  id: 'pirate-flame-armor',
  title: 'Pirate Island - Flame Armor counters',
  save: 'build/saves/0039.sav',
  clipRanges: [[1776, 1976], [2485]],
  witnesses: [
    { name: 'Flame Armor life', address: actor + 0xb1c, size: 2 },
    { name: 'Flame Armor behavior and action', address: actor + 0xb3c, size: 7 },
    { name: 'Flame Armor damage collider position', address: actor + 0x244, size: 6 },
  ],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(16);
    if (p.scene !== 4572 || p.story !== 127 || p.life !== 280 || p.status().player?.weapon.sword !== 19) return false;
    p.beginSegment();
    p.caption('Cross under the Lun to the Flame Armor door');
    if (!(yield* enterFlameArmorRoom(p)) || p.life !== 280) return false;
    p.beginFight('Flame Armor opening and burst retreats');
    const clear = yield* counterFlameArmor(p);
    p.endFight(clear);
    const score = p.summary();
    return clear && p.scene === 4579 && p.story === 127 && p.life === 280 &&
      score.strikes === 3 && score.connected === 3 && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

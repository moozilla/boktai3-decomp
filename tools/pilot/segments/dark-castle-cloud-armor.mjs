import { counterCloudArmor, enterCloudArmorRoom } from '../tactics/cloud-armor.mjs';

const actor = 0x0200f444;

export default {
  id: 'dark-castle-cloud-armor',
  title: 'Dark Castle - Cloud Armor wind lanes',
  save: 'build/saves/0059.sav',
  clipRanges: [[1790, 2047], [2530, 2630], [2690]],
  witnesses: [
    { name: 'Cloud Armor life', address: actor + 0xb1c, size: 2 },
    { name: 'Cloud Armor behavior and action', address: actor + 0xb3c, size: 7 },
    { name: 'Cloud Armor damage collider position', address: actor + 0x244, size: 6 },
  ],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(30);
    if (p.scene !== 5378 || p.story !== 164 || p.life !== 410 || p.status().player?.weapon.sword !== 26) return false;
    p.beginSegment();
    p.caption('Climb the ramps to the Cloud Armor door');
    if (!(yield* enterCloudArmorRoom(p)) || p.life !== 410) return false;
    p.beginFight('Cloud Armor opening and five counters');
    const clear = yield* counterCloudArmor(p);
    p.endFight(clear);
    const score = p.summary();
    return clear && p.scene === 5524 && p.story === 164 && p.life === 410 &&
      score.strikes === 5 && score.connected === 5 && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

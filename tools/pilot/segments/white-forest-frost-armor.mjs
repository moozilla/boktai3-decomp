import { defeatFrostArmor, enterFrostArmorRoom, frostArmor } from '../tactics/frost-armor.mjs';

const actor = 0x0200e4c4;
const armorType = 0x80000000 + 8;

// Advance any message, then wait for control once `ready` holds.
function* takeControl(p, ready, limit = 120) {
  for (let i = 0; i < limit; i++) {
    const room = p.observe();
    if (room.dialogue.open) { yield* p.tap('a', 16); continue; }
    if (ready(p) && room.player?.x && !(room.player.flags & 0x40000)) return true;
    yield* p.wait(8);
  }
  return false;
}

export default {
  id: 'white-forest-frost-armor',
  title: 'White Forest - Frost Armor with the Bomber',
  save: 'build/saves/0030.sav',
  clipRanges: [[1776, 1896], [2787, 2907], [3538]],
  witnesses: [
    { name: 'Frost Armor life', address: actor + 0xb1c, size: 2 },
    { name: 'Frost Armor behavior and phase', address: actor + 0xb3c, size: 2 },
    { name: 'Frost Armor decision and cooldown', address: actor + 0x1120, size: 4 },
  ],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(16);
    if (p.scene !== 4006 || p.story !== 101 || p.life !== 240) return false;
    p.beginSegment();
    p.review('expected', { scene: 4006, story: 101, playerLife: 240 });
    p.caption('Fit the Flame lens and the Bomber before the arena');
    if (!(yield* p.equipLens(2)).done || !(yield* p.equipFrame(9)).done) return false;
    if (!(yield* enterFrostArmorRoom(p)) || p.life !== 240) return false;
    p.caption('Step in from the south corridor');
    yield* p.walkTo(1664, 2600, { frames: 80 });
    const boss = frostArmor(p);
    if (!boss || boss.life !== 1230) return false;
    p.review('actor', { scene: 4017, playerLife: 240, boss: { type: armorType, hp: 1230 } });
    p.beginFight('Frost Armor');
    p.caption('Lob a grenade only when it will land, stay off the charge axis');
    const fight = yield* defeatFrostArmor(p);
    p.endFight(fight.done);
    if (!fight.done) return false;
    p.caption('The Frost Armor falls');
    if (!(yield* takeControl(p, q => q.story === 103))) return false;
    p.caption('Collect the Pile Parts it leaves');
    yield* p.walkTo(1664, 1530, { frames: 300, tolerance: 6 });
    yield* p.hold('up+right', 2);
    yield* p.tap('a', 20);
    if (!(yield* takeControl(p, q => q.observe().bags.valuables.includes(48), 60))) return false;
    yield* p.wait(40);
    p.review('actor', { scene: 4017, playerLife: 240, boss: { type: armorType, absent: true } });
    p.review('expected', { scene: 4017, story: 103, playerLife: 240 });
    const score = p.summary();
    return p.life === 240 && score.strikes > 0 && score.connected === score.strikes && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

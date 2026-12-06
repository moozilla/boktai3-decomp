import { darkTranceFinish, enterIronArmorHall, ironArmor, swordUntilLesson, takeControl } from '../tactics/iron-armor.mjs';

const actor = 0x0200e0d4;
const armorType = 0x80000000 + 1;

export default {
  id: 'lifeless-town-iron-armor',
  title: 'Lifeless Town - Iron Armor, sword then Dark Trance',
  save: 'build/saves/0010.sav',
  clipRanges: [[2480, 3700], [5690]],
  witnesses: [
    { name: 'Iron Armor life', address: actor + 0xb1c, size: 2 },
    { name: 'Iron Armor behavior and phase', address: actor + 0xb3c, size: 2 },
    { name: 'Iron Armor decision and cooldown', address: actor + 0x1120, size: 4 },
  ],
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(16);
    if (p.scene !== 3091 || p.story !== 43 || p.life !== 140) return false;
    p.beginSegment();
    p.review('expected', { scene: 3091, story: 43, playerLife: 140 });
    p.caption('Walk the corridor north to the Iron Armor hall');
    if (!(yield* enterIronArmorHall(p))) return false;
    const boss = ironArmor(p);
    if (!boss || boss.life !== 544 || p.life !== 140) return false;
    p.review('actor', { scene: 3095, playerLife: 140, boss: { type: armorType, hp: 544 } });
    p.beginFight('Iron Armor');
    p.caption('Swing only when the trial lands; hold still through the swing');
    if (!(yield* swordUntilLesson(p))) return false;
    p.caption('At half life a voice teaches Dark Trance');
    if (!(yield* takeControl(p, q => ironArmor(q), 600))) return false;
    p.caption('As Black Django, bite with Dark Fang when the trial lands');
    const done = yield* darkTranceFinish(p);
    p.endFight(done);
    if (!done) return false;
    p.caption('The Iron Armor falls');
    if (!(yield* takeControl(p, q => q.story === 45, 600))) return false;
    yield* p.wait(40);
    const life = p.life;
    p.review('actor', { scene: 3095, playerLife: life, boss: { type: armorType, absent: true } });
    p.review('expected', { scene: 3095, story: 45, playerLife: life });
    const score = p.summary();
    return score.strikes > 0 && score.connected === score.strikes && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

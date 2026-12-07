import { armorTaskAlive, armorType, armors, breakArmor } from '../tactics/armor-break.mjs';
import { enterDualArmorRoom } from '../tactics/dual-armor.mjs';

const type = armorType(12);

// Bank 0062: the Dual Armor (kind 12, 2,256 HP, guard threshold 1,128). Sword contacts
// under the lookahead take it below half, which breaks the plating (behavior 14, action 17
// clears bit 0 of +0xB32); the broken kind 12 runs the white fade (behavior 41,
// `Armor_UpdateWhiteFadeSequence`) and its second attack set, then falls to the sword.
export default {
  id: 'dark-castle-dual-armor-break',
  title: 'Dark Castle - Dual Armor broken and defeated',
  save: 'build/saves/0062.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(16);
    if (p.scene !== 5931 || p.story !== 168 || p.life !== 351) return false;
    p.beginSegment();
    p.review('expected', { scene: 5931, story: 168, playerLife: 351 });
    p.caption('Take the lower passage to the Dual Armor');
    if (!(yield* enterDualArmorRoom(p)) || p.life !== 351) return false;
    const id = armors(p).find(a => a.type === 12)?.id;
    const armor = () => armors(p).find(a => a.id === id);
    if (armor()?.life !== 2256) return false;
    p.review('actor', { scene: 5846, playerLife: 351, boss: { type, hp: 2256 } });
    p.beginFight('Dual Armor: break the plating, then defeat');
    p.caption('Swing only when the swing lands and nothing lands back');
    const result = yield* breakArmor(p, armor, { watch: 900 });
    p.endFight(Boolean(result.defeated));
    if (!result.defeated || armor()) return false;
    p.caption('The armor falls apart');
    if (!(yield* p.until(() => !armorTaskAlive(p, id), 900))) return false;
    yield* p.wait(10);
    p.review('actor', { scene: 5846, playerLife: p.life, boss: { type, absent: true } });
    p.review('expected', { scene: 5846, story: p.story, playerLife: p.life,
      position: [p.position.x, p.position.y, p.position.z] });
    const score = p.summary();
    return score.strikes > 0 && score.connected === score.strikes && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

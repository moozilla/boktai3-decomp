import { armorTaskAlive, armorType, armors, breakArmor } from '../tactics/armor-break.mjs';
import { enterCloudArmorRoom } from '../tactics/cloud-armor.mjs';

const type = armorType(4);

// Bank 0059: the Dark Castle Cloud Armor (kind 4, 1,920 HP, guard threshold 960). Below
// half health the plating breaks (bit 0 of +0xB32 clears); the broken kind 4 alternates
// fast mode every 300 frames and, while its part group is incomplete, launches the parts
// (behavior 8, `Armor_UpdateDelayedAction12`, then the part stretch, orbit and lunge).
export default {
  id: 'dark-castle-cloud-armor-break',
  title: 'Dark Castle - Cloud Armor broken and defeated',
  save: 'build/saves/0059.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    yield* p.wait(30);
    if (p.scene !== 5378 || p.story !== 164 || p.life !== 410) return false;
    p.beginSegment();
    p.review('expected', { scene: 5378, story: 164, playerLife: 410 });
    p.caption('Climb the ramps to the Cloud Armor door');
    if (!(yield* enterCloudArmorRoom(p)) || p.life !== 410) return false;
    const id = armors(p).find(a => a.type === 4)?.id;
    const armor = () => armors(p).find(a => a.id === id);
    if (armor()?.life !== 1920) return false;
    p.review('actor', { scene: 5524, playerLife: 410, boss: { type, hp: 1920 } });
    p.beginFight('Cloud Armor: break the plating, then defeat');
    p.caption('Swing only when the swing lands and nothing lands back');
    const result = yield* breakArmor(p, armor, { watch: 900 });
    p.endFight(Boolean(result.defeated));
    if (!result.defeated || armor()) return false;
    p.caption('The armor falls apart');
    if (!(yield* p.until(() => !armorTaskAlive(p, id), 900))) return false;
    yield* p.wait(10);
    p.review('actor', { scene: 5524, playerLife: p.life, boss: { type, absent: true } });
    p.review('expected', { scene: 5524, story: p.story, playerLife: p.life,
      position: [p.position.x, p.position.y, p.position.z] });
    const score = p.summary();
    return score.strikes > 0 && score.connected === score.strikes && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

import { lookaheadFight } from '../tactics/lookahead.mjs';

const armorType = 0x80000000 + 2;
const earthArmor = p => p.observe().enemies.find(e => e.kind === 'Armor' && e.type === 2);

// Advance any message until `ready` holds and Django has control.
function* takeControl(p, ready, limit = 400) {
  for (let i = 0; i < limit; i++) {
    const room = p.observe();
    if (room.dialogue.open) { yield* p.tap('a', 12); continue; }
    if (ready(p) && room.player?.x && !(room.player.flags & 0x40000)) return true;
    yield* p.wait(8);
  }
  return false;
}

// Bank 0021 continues in 3466 facing the Earth Armor (kind 2, decision
// Armor_UpdateAxisAttackDecision, 836 HP). Played on the unchanged bank
// battery (`rawBattery`), so the recipe needs no sensor-baseline edit.
// In its grid mode the Armor drops its parts (behavior 10, then 11/12) when
// it ends a walk lined up with Django two or three cells away; stepping
// up+right as it starts the first walk sets that up.
export default {
  id: 'ancient-tree-earth-armor',
  title: 'Ancient Tree - Earth Armor drops its parts, then falls to the sword',
  save: 'build/saves/0021.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* takeControl(p, q => q.scene === 3466 && earthArmor(q)))) return false;
    const boss = earthArmor(p);
    if (p.story !== 75 || !boss || boss.life !== 836) return false;
    p.beginSegment();
    const life = p.life;
    p.review('expected', { scene: 3466, story: 75, playerLife: life });
    p.review('actor', { scene: 3466, playerLife: life, boss: { type: armorType, hp: 836 } });
    p.beginFight('Earth Armor');
    p.caption('Step off the axis so the Armor stops two cells short');
    yield* p.hold('up+right', 40);
    let dropped = false;
    for (let f = 0; f < 300 && !dropped; f++) {
      yield* p.wait(1);
      dropped = earthArmor(p)?.mode === 10;
    }
    if (!dropped) return false;
    p.caption('Its parts fall; wait them out, then fight');
    const fight = yield* lookaheadFight(p, { target: earthArmor, done: q => !earthArmor(q), frames: 6000, horizon: 60 });
    p.endFight(fight.done);
    if (!fight.done) return false;
    p.caption('The Earth Armor falls');
    if (!(yield* takeControl(p, () => true))) return false;
    yield* p.wait(40);
    p.review('actor', { scene: p.scene, playerLife: p.life, boss: { type: armorType, absent: true } });
    p.review('expected', { scene: p.scene, story: p.story, playerLife: p.life });
    return true;
  },
};

import { lookaheadFight } from '../tactics/lookahead.mjs';
import { toward } from '../pilot.mjs';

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
// up+right as it starts the first walk sets that up. Below about half its
// life it comes apart (flags 0xB32 bit 0 clears) and changes tactics.
export default {
  id: 'ancient-tree-earth-armor',
  title: 'Ancient Tree - Earth Armor rains its parts, then falls to the sword',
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
    p.caption('Fight until the Armor comes apart');
    const grid = q => { const a = earthArmor(q); return a && (q.u16(a.id + 0xb32) & 1); };
    const split = yield* lookaheadFight(p, { target: earthArmor, done: q => !grid(q), frames: 3000, horizon: 60 });
    if (!split.done || !earthArmor(p)) return false;
    // Apart, it counts frames spent away from Django and, past 300, rains its
    // parts down (behavior 31, Armor_UpdateAction10Sequence). Only evade.
    p.caption('Keep away until its parts rain down');
    // Walk away from it, bending toward the room's middle, whenever it is
    // within about 2.7 cells; the lookahead fight would stay too close.
    let rained = false;
    for (let i = 0; i < 300 && !rained; i++) {
      const a = earthArmor(p), q = p.status().player;
      if (!a || !q) return false;
      const away = { x: q.x + (q.x - a.x) + (2176 - q.x) * 0.6, z: q.z + (q.z - a.z) + (3200 - q.z) * 0.6 };
      if (Math.hypot(q.x - a.x, q.z - a.z) < 700) yield* p.hold(toward(q, away), 10);
      else yield* p.wait(10);
      rained = earthArmor(p)?.mode === 31;
    }
    const rain = { done: rained };
    if (!rain.done) return false;
    p.caption('Wait out the falling parts, then finish it');
    const fight = yield* lookaheadFight(p, { target: earthArmor, done: q => !earthArmor(q), frames: 6000, horizon: 60 });
    p.endFight(fight.done);
    if (!fight.done) return false;
    p.caption('The Earth Armor falls');
    if (!(yield* takeControl(p, () => true))) return false;
    // The ledger's boss observer follows the Armor task until it is removed.
    const task = () => p.tasks().some(t => !t.dead && t.update === 'sub_0818A820');
    if (!(yield* p.until(() => !task(), 1200))) return false;
    yield* p.wait(40);
    p.review('actor', { scene: p.scene, playerLife: p.life, boss: { type: armorType, absent: true } });
    p.review('expected', { scene: p.scene, story: p.story, playerLife: p.life });
    return true;
  },
};

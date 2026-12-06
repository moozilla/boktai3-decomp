import { lookaheadFight } from '../tactics/lookahead.mjs';

const actor = 0x0200e3a4;
const armorType = 0x80000000 + 0;
const bronzeArmor = p => p.observe().enemies.find(e => e.kind === 'Armor');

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

export default {
  id: 'sealed-prison-bronze-armor',
  title: 'Sealed Prison - Bronze Armor with the sword',
  save: 'build/saves/0004.sav',
  witnesses: [
    { name: 'Bronze Armor life', address: actor + 0xb1c, size: 2 },
    { name: 'Bronze Armor behavior and phase', address: actor + 0xb3c, size: 2 },
    { name: 'Bronze Armor decision and cooldown', address: actor + 0x1120, size: 4 },
  ],
  *play(p) {
    yield* p.continueSave();
    // Django lands in 2799 and talks about the door ahead before control returns.
    if (!(yield* takeControl(p, q => q.scene === 2799))) return false;
    if (p.story !== 23 || p.life !== 98) return false;
    p.beginSegment();
    p.review('expected', { scene: 2799, story: 23, playerLife: 98 });
    p.caption('Climb to the Bronze Armor hall');
    const route = yield* p.navigate('CD23', { frames: 900, eventWait: 40 });
    if (!route.reached || p.scene !== 2803) return false;
    if (!(yield* takeControl(p, q => bronzeArmor(q), 600))) return false;
    const boss = bronzeArmor(p);
    if (!boss || boss.life !== 360 || p.life !== 98) return false;
    p.review('actor', { scene: 2803, playerLife: 98, boss: { type: armorType, hp: 360 } });
    p.beginFight('Bronze Armor');
    // Kind 0 (Armor_SelectAlignedAttack) lines up on an axis before it
    // swings. Each swing is taken only when a trial shows it connecting with
    // a safe 60-frame continuation; otherwise wait or step out of line.
    p.caption('Swing only when the blade lands and the reply misses');
    const fight = yield* lookaheadFight(p, { target: bronzeArmor, done: q => !bronzeArmor(q), frames: 2400, horizon: 60 });
    p.endFight(fight.done);
    if (!fight.done) return false;
    p.caption('The Bronze Armor falls');
    if (!(yield* takeControl(p, q => q.story === 24))) return false;
    yield* p.wait(40);
    p.review('actor', { scene: 2803, playerLife: 98, boss: { type: armorType, absent: true } });
    p.review('expected', { scene: 2803, story: 24, playerLife: 98 });
    const score = p.summary();
    return p.life === 98 && score.strikes > 0 && score.connected === score.strikes && !score.healingItems &&
      score.rooms.every(room => !room.damage && !room.attackAreaFrames);
  },
};

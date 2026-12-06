import { lookaheadFight } from './lookahead.mjs';

export const frostArmor = p => p.observe().enemies.find(e => e.kind === 'Armor' && e.type === 8);

function* clearDialogue(p, until, limit = 80) {
  for (let i = 0; i < limit; i++) {
    const room = p.observe();
    if (room.dialogue.open) { yield* p.tap('a', 16); continue; }
    if (until(room)) return true;
    yield* p.wait(8);
  }
  return false;
}

// Bank 0030 waits in 4006. CD23 leads to 4010, where two Slimes idle on
// either side of the center lane; the straight lane north passes both
// without contact. Its CD23 opens the Frost Armor arena, 4017.
export function* enterFrostArmorRoom(p) {
  const route = yield* p.navigate('CD23', { frames: 450, eventWait: 40 });
  if (!route.reached || p.scene !== 4010) return false;
  // Django remarks on the cold after the entrance walk; take control after it.
  if (!(yield* p.until(q => q.observe().dialogue.open, 900))) return false;
  if (!(yield* clearDialogue(p, room => room.player?.x && !(room.player.flags & 0x40000)))) return false;
  p.caption('Take the center lane between the Slimes');
  for (const z of [2200, 1900, 1500, 1100, 700, 420]) {
    yield* p.walkTo(1664, z, { frames: 200 });
    if (p.scene !== 4010) break;
  }
  if (!(yield* p.until(q => q.scene === 4017, 240))) return false;
  return yield* clearDialogue(p, room => room.player?.x && !(room.player.flags & 0x40000) && frostArmor(p));
}

// The kind-8 decision (Armor_UpdateTimedAttackMode) walks in, strafes within
// four cells and charges along a world axis once its 360-frame cooldown has
// run out. A Bomber grenade lands about two cells ahead, so the take shoots
// only when a trial shows the grenade connecting and Django staying out of
// the charge, then keeps the safest of standing still or one of eight steps.
export function* defeatFrostArmor(p, frames = 3600) {
  return yield* lookaheadFight(p, {
    target: frostArmor,
    done: q => !frostArmor(q),
    frames,
    shotWait: 60,
  });
}

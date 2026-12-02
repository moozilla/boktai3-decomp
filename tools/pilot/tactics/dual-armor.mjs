const dualArmor = p => p.observe().enemies.find(e => e.kind === 'Armor' && e.type === 12);

export function* enterDualArmorRoom(p) {
  const route = yield* p.navigate('CD23', { frames: 450, eventWait: 40 });
  if (!route.reached || p.scene !== 5846) return false;
  for (let i = 0; i < 70; i++) {
    const room = p.observe();
    if (dualArmor(p) && room.player?.x && !(room.player.flags & 0x40000) && !room.dialogue.open) return true;
    if (room.dialogue.open || !room.player?.x) yield* p.tap('a', 16);
    else yield* p.wait(16);
  }
  return false;
}

// The first kind-12 form dispatches to sub_081885BC. Its long recovery
// after action 7 gives time to change sides. The third clean hit fills
// the accumulated-contact threshold in Armor_UpdateContactBoost.
export function* counterDualArmor(p) {
  const life = p.life;
  const counter = function* (expected) {
    const target = dualArmor(p);
    if (!target?.vulnerable || target.mode !== 2) return false;
    yield* p.strike(target);
    return p.life === life && dualArmor(p)?.life === expected;
  };

  p.caption('Watch the approach from the east edge');
  const start = p.frame;
  if (!(yield* p.walkTo(1761, 3206, { frames: 20, tolerance: 8 }))) return false;
  yield* p.wait(43 - (p.frame - start));
  yield* p.hold('up+right', 64);
  if (!(yield* counter(2137))) return false;
  p.caption('Off the charge line. Retreat west after the hit');
  yield* p.hold('up+left', 54);
  yield* p.wait(160);
  if (!(yield* counter(2018))) return false;
  p.caption('Lead the next burst south and let it burn out');
  yield* p.hold('down+left', 58);
  const opened = yield* p.until(() => {
    const boss = dualArmor(p), pos = p.position;
    return boss?.vulnerable && boss.mode === 2 && Math.hypot(boss.x - pos.x, boss.z - pos.z) < 430;
  }, 300);
  if (!opened || !(yield* counter(1899))) return false;
  p.caption('Three hits. Wait outside the new guard stance');
  yield* p.wait(82);
  return dualArmor(p)?.mode === 11;
}

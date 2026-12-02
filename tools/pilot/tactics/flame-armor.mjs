const flameArmor = p => p.observe().enemies.find(e => e.kind === 'Armor' && e.type === 6);

export function* enterFlameArmorRoom(p) {
  const route = yield* p.navigate('CD23', { frames: 450, eventWait: 40 });
  if (!route.reached || p.scene !== 4579) return false;
  for (let i = 0; i < 70; i++) {
    const room = p.observe();
    if (flameArmor(p) && room.player?.x && !(room.player.flags & 0x40000) && !room.dialogue.open) return true;
    if (room.dialogue.open || !room.player?.x) yield* p.tap('a', 16);
    else yield* p.wait(16);
  }
  return false;
}

// The kind-6 branch in sub_081885BC follows alignment during the charge.
// After taking a hit it can queue behavior 5 and action 7, whose burst
// reached Django after a short cardinal retreat. Leave diagonally early.
export function* counterFlameArmor(p) {
  const life = p.life;
  const counter = function* (expected) {
    const target = flameArmor(p);
    if (!target?.vulnerable) return false;
    yield* p.strike(target);
    return p.life === life && flameArmor(p)?.life === expected;
  };
  const opened = () => {
    const target = flameArmor(p), pos = p.position;
    return target?.vulnerable && [2, 24].includes(target.mode) &&
      Math.hypot(target.x - pos.x, target.z - pos.z) <= 480;
  };

  p.caption('Move past the path of the first charge');
  yield* p.hold('up+right', 110);
  if (flameArmor(p)?.action !== 25 || !(yield* counter(1363))) return false;
  p.caption('One hit, then retreat from the fire burst');
  yield* p.hold('right', 52);
  if (!(yield* p.until(opened, 320)) || !(yield* counter(1244))) return false;
  p.caption('Take the next opening and move north of the burst');
  yield* p.hold('up', 52);
  if (!(yield* p.until(opened, 480)) || !(yield* counter(1125))) return false;
  p.caption('Third hit. Clear the counter on the west side');
  yield* p.hold('up+left', 52);
  return yield* p.until(() => flameArmor(p)?.mode === 27, 170);
}

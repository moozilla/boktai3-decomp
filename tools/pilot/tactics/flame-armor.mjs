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

// While the Flame Armor winds up its fire burst (behavior 3) within `reach`, step straight away
// from it; otherwise stand. For `frames` frames.
export function* evadeFlameArmorBurst(p, frames, { reach = 700 } = {}) {
  for (let i = 0; i < frames; i++) {
    const armor = flameArmor(p), pos = p.position;
    const dx = pos.x - (armor?.x ?? pos.x), dz = pos.z - (armor?.z ?? pos.z);
    if (!armor || armor.mode !== 3 || Math.hypot(dx, dz) > reach) {
      yield* p.wait(1);
      continue;
    }
    const dir = [dz < -60 ? 'up' : dz > 60 ? 'down' : '', dx < -60 ? 'left' : dx > 60 ? 'right' : '']
      .filter(Boolean).join('+');
    yield* p.hold(dir || 'up', 1);
  }
  return Boolean(flameArmor(p));
}

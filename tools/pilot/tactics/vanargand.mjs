export function* breakOpening(p) {
  const boss = () => p.observe().enemies.find(enemy => enemy.kind === 'Vanargand');
  const life = p.life;
  p.caption('Close to the edge of sword range while the claws are high');
  if (!(yield* p.walkTo(1180, 1180, { frames: 110, tolerance: 20 }))) return false;
  for (const remaining of [7660, 7316]) {
    if (!(yield* p.until(() => boss()?.vulnerable, 120)) || p.life !== life) return false;
    p.caption(remaining === 7660 ? 'Two hits while the central target is open' :
      'Wait for it to reopen. Two hits break the guard');
    yield* p.strike(boss(), { combo: 2 });
    if (boss()?.life !== remaining || p.life !== life) return false;
  }
  if (boss()?.tell !== 'Vanargand_UpdatePaletteLeap' || boss().breaks !== 1) return false;
  p.caption('Leave the center before Vanargand descends');
  if (!(yield* p.walkTo(1600, 1330, { frames: 110, tolerance: 20 })) ||
      !(yield* p.until(() => boss()?.mode === 1, 150)) || p.life !== life) return false;
  p.caption('The descent misses. Both claws are still active');
  return boss()?.life === 7316;
}

export function* disableLeftClaw(p) {
  const targets = () => p.observe().enemies.find(enemy => enemy.kind === 'Vanargand')?.targets;
  const claw = side => targets()?.find(part => part.side === side);
  const life = p.life;
  const walk = function* (x, z) {
    return (yield* p.walkTo(x, z, { frames: 90, tolerance: 20 })) && p.life === life;
  };
  const leftInReach = (range, height = Infinity) => {
    const left = claw(0), player = p.position;
    return left?.vulnerable && left.y < height &&
      Math.hypot(left.x - player.x, left.z - player.z) < range;
  };
  p.caption('The center is closed. Approach the left claw');
  if (!(yield* walk(1140, 1510))) return false;
  for (const remaining of [426, 254]) {
    if (!(yield* p.until(() => leftInReach(430), 120))) return false;
    p.caption(remaining === 426 ? 'Strike twice while it finishes the swipe' : 'Take the second opening');
    yield* p.strike(claw(0), { combo: 2 });
    if (p.life !== life || claw(0)?.life !== remaining) return false;
  }
  p.caption('Follow the left claw as its collider reopens');
  if (!(yield* walk(1000, 1500)) || !(yield* p.until(() => leftInReach(455), 80))) return false;
  yield* p.strike(claw(0), { combo: 2 });
  if (p.life !== life || claw(0)?.life !== 82 ||
      !(yield* p.until(() => claw(1)?.state === 13 && claw(1).phase === 1, 55))) return false;
  yield* p.wait(2);
  p.caption('The right claw commits to the grab. Step south');
  if (!(yield* walk(940, 1890)) || !(yield* walk(770, 1810)) ||
      !(yield* p.until(() => leftInReach(455, 550), 90))) return false;
  p.caption('Finish the left claw as it lowers again');
  yield* p.strike(claw(0));
  return p.life === life && !claw(0) && claw(1)?.life === 598;
}

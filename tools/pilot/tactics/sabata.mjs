// Sabata_UpdateLungeApproach commits an approach along the requested
// direction. Leave that line sideways while he is in the sunlight.
// Sabata_ApplyPendingDamage deals sun level times five when exposure
// is active and the 60-frame hitstun timer is clear.
export function* lureSabataThroughSun(p) {
  const sabata = () => p.observe().enemies.find(e => e.kind === 'Sabata');
  if (!sabata()) return false;
  p.setSun(64);
  p.caption('Circle east to keep the sunlit lane open');
  for (const point of [[3200, 3230], [3200, 2680], [3200, 1920], [2690, 1920], [2500, 1770], [2500, 1535]]) {
    const path = yield* p.navigate(point, { frames: 220, tolerance: 30, avoidEnemies: false });
    if (!path.reached) return false;
  }
  const life = sabata()?.life;
  p.caption('Wait for the lunge to commit');
  const ready = yield* p.until(() => {
    const boss = sabata(), django = p.position;
    return boss?.tell === 'Sabata_UpdateLungeApproach' && boss.phaseFrame >= 18 &&
      Math.hypot(boss.x - django.x, boss.z - django.z) < 420;
  }, 400);
  if (!ready) return false;
  p.caption('Step across his path. Let sunlight catch the lunge');
  if (!(yield* p.walkTo(2220, 1544, { frames: 36, tolerance: 28 }))) return false;
  if (!(yield* p.until(() => sabata()?.life < life, 160))) return false;
  p.caption('Sabata leaves the patch. Django stays clear');
  yield* p.wait(46);
  return true;
}

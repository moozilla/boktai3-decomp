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
